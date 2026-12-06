use std::io;
use std::net::{SocketAddr, SocketAddrV4, TcpStream};
use std::thread;
use std::time::{Duration, Instant};

fn check_deadline(deadline: Instant) -> io::Result<()> {
    if Instant::now() >= deadline {
        return Err(io::Error::new(
            io::ErrorKind::TimedOut,
            "timed out verifying the WebDriver connection owner",
        ));
    }
    Ok(())
}

#[derive(Debug)]
pub(crate) struct DriverPeer {
    #[cfg(target_os = "linux")]
    process: std::fs::File,
    #[cfg(windows)]
    pid: u32,
}

impl DriverPeer {
    pub(crate) fn new(pid: u32) -> io::Result<Self> {
        if pid == 0 {
            return Err(io::Error::other("expected a WebDriver child PID"));
        }
        #[cfg(target_os = "linux")]
        {
            let process = std::fs::File::open(format!("/proc/{pid}"))?;
            let peer = Self { process };
            platform::check_parent(&peer.directory())?;
            Ok(peer)
        }
        #[cfg(windows)]
        {
            // DriverService keeps the Windows process handle alive while this peer is used.
            Ok(Self { pid })
        }
        #[cfg(not(any(target_os = "linux", windows)))]
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "WebDriver connection ownership is unsupported on this platform",
        ))
    }

    #[cfg(target_os = "linux")]
    fn directory(&self) -> std::path::PathBuf {
        use std::os::fd::AsRawFd;
        // The open procfs directory refers to this process even if the numeric PID is later reused.
        std::path::PathBuf::from(format!("/proc/self/fd/{}", self.process.as_raw_fd()))
    }
}

pub(crate) fn verify(stream: &TcpStream, peer: &DriverPeer, deadline: Instant) -> io::Result<()> {
    let (SocketAddr::V4(client), SocketAddr::V4(server)) =
        (stream.local_addr()?, stream.peer_addr()?)
    else {
        return Err(io::Error::other("expected an IPv4 WebDriver connection"));
    };
    if !client.ip().is_loopback() || !server.ip().is_loopback() {
        return Err(io::Error::other(
            "expected a loopback connection and a child PID",
        ));
    }
    let mut delay = Duration::from_millis(5);
    loop {
        check_deadline(deadline)?;
        // Match the accepted end of this exact connection, including the client's ephemeral port.
        if platform::owns_connection(server, client, peer, deadline)? {
            return check_deadline(deadline);
        }
        thread::sleep(delay.min(deadline.saturating_duration_since(Instant::now())));
        delay = (delay * 2).min(Duration::from_millis(50));
    }
}

#[cfg(target_os = "linux")]
mod platform {
    use super::*;
    use std::fs::{self, File};
    use std::io::{BufRead, BufReader};
    use std::path::Path;

    pub(super) fn check_parent(process: &Path) -> io::Result<()> {
        let parent = std::process::id().to_string();
        if fs::read_link("/proc/self")? != Path::new(&parent) {
            return Err(io::Error::other(
                "the procfs mount uses a different PID namespace",
            ));
        }
        let status = fs::read(process.join("status"))?;
        let reported_parent = status
            .split(|&byte| byte == b'\n')
            .find_map(|line| line.strip_prefix(b"PPid:"))
            .map(<[u8]>::trim_ascii);
        if reported_parent != Some(parent.as_bytes()) {
            return Err(io::Error::new(
                io::ErrorKind::PermissionDenied,
                "WebDriver connection owner is not a verifiable child process",
            ));
        }
        Ok(())
    }

    fn proc_endpoint(address: SocketAddrV4, mapped: bool) -> String {
        // procfs prints network address bytes as native-endian 32-bit words.
        let ip = u32::from_ne_bytes(address.ip().octets());
        let endpoint = format!("{ip:08X}:{:04X}", address.port());
        if mapped {
            let prefix = u32::from_ne_bytes([0, 0, 0xff, 0xff]);
            format!("0000000000000000{prefix:08X}{endpoint}")
        } else {
            endpoint
        }
    }

    pub(super) fn owns_connection(
        server: SocketAddrV4,
        client: SocketAddrV4,
        peer: &DriverPeer,
        deadline: Instant,
    ) -> io::Result<bool> {
        for (table, mapped) in [("/proc/net/tcp", false), ("/proc/net/tcp6", true)] {
            let file = match File::open(table) {
                Err(e) if mapped && e.kind() == io::ErrorKind::NotFound => continue,
                other => other?,
            };
            let server_key = proc_endpoint(server, mapped);
            let client_key = proc_endpoint(client, mapped);
            let mut reader = BufReader::new(file);
            let mut line = String::new();
            loop {
                check_deadline(deadline)?;
                line.clear();
                if reader.read_line(&mut line)? == 0 {
                    break;
                }
                let mut fields = line.split_ascii_whitespace().skip(1);
                if fields.next() != Some(server_key.as_str())
                    || fields.next() != Some(client_key.as_str())
                    || fields.next() != Some("01")
                {
                    continue;
                }
                // tx/rx queues, timer, retransmissions, UID and timeout precede the inode.
                let Some(inode) = fields.nth(5).filter(|v| *v != "0") else {
                    continue;
                };
                let target = format!("socket:[{inode}]");
                let process = peer.directory();
                for entry in fs::read_dir(process.join("fd"))? {
                    check_deadline(deadline)?;
                    match fs::read_link(entry?.path()) {
                        Ok(link) if link == Path::new(&target) => {
                            check_parent(&process)?;
                            return Ok(true);
                        }
                        Err(e) if e.kind() != io::ErrorKind::NotFound => return Err(e),
                        _ => {}
                    }
                }
                return Ok(false);
            }
        }
        Ok(false)
    }
}

#[cfg(windows)]
mod platform {
    use super::*;
    use std::ffi::c_void;

    const AF_INET: u32 = 2;
    const AF_INET6: u32 = 23;
    const TCP_TABLE_OWNER_PID_CONNECTIONS: i32 = 4;
    const MIB_TCP_STATE_ESTAB: u32 = 5;
    const ERROR_INSUFFICIENT_BUFFER: u32 = 122;
    const ERROR_NOT_SUPPORTED: u32 = 50;

    #[link(name = "iphlpapi")]
    unsafe extern "system" {
        fn GetExtendedTcpTable(
            table: *mut c_void,
            bytes: *mut u32,
            ordered: i32,
            family: u32,
            class: i32,
            reserved: u32,
        ) -> u32;
    }

    fn table_owner(
        family: u32,
        row_words: usize,
        deadline: Instant,
        owner: impl Fn(&[u32]) -> Option<u32>,
    ) -> io::Result<Option<u32>> {
        // The OWNER_PID tables and rows contain only DWORD-aligned fields.
        let mut buffer = vec![0u32; 1024];
        loop {
            check_deadline(deadline)?;
            let mut bytes = u32::try_from(std::mem::size_of_val(buffer.as_slice()))
                .map_err(|_| io::Error::other("TCP owner table is too large"))?;
            // SAFETY: buffer is DWORD-aligned, writable for bytes bytes and remains live during the call.
            let result = unsafe {
                GetExtendedTcpTable(
                    buffer.as_mut_ptr().cast(),
                    &mut bytes,
                    0,
                    family,
                    TCP_TABLE_OWNER_PID_CONNECTIONS,
                    0,
                )
            };
            match result {
                ERROR_INSUFFICIENT_BUFFER => {
                    buffer.resize((bytes as usize).div_ceil(4), 0);
                    continue;
                }
                ERROR_NOT_SUPPORTED if family == AF_INET6 => return Ok(None),
                0 => {}
                error => return Err(io::Error::from_raw_os_error(error as i32)),
            }
            let used = buffer
                .get(..bytes as usize / 4)
                .ok_or_else(|| io::Error::other("invalid TCP owner table size"))?;
            let Some((&count, rows)) = used.split_first() else {
                return Err(io::Error::other("invalid TCP owner table header"));
            };
            if count as usize > rows.len() / row_words {
                return Err(io::Error::other("invalid TCP owner table row count"));
            }
            return Ok(rows
                .chunks_exact(row_words)
                .take(count as usize)
                .find_map(owner));
        }
    }

    pub(super) fn owns_connection(
        server: SocketAddrV4,
        client: SocketAddrV4,
        peer: &DriverPeer,
        deadline: Instant,
    ) -> io::Result<bool> {
        let local = u32::from_ne_bytes(server.ip().octets());
        let remote = u32::from_ne_bytes(client.ip().octets());
        let ports_match = |local: u32, remote: u32| {
            u16::from_be(local as u16) == server.port()
                && u16::from_be(remote as u16) == client.port()
        };
        // MIB_TCPROW_OWNER_PID (tcpmib.h).
        let mut owner = table_owner(AF_INET, 6, deadline, |row| {
            let &[state, address, port, peer, peer_port, owner] = row else {
                return None;
            };
            (state == MIB_TCP_STATE_ESTAB
                && address == local
                && peer == remote
                && ports_match(port, peer_port))
            .then_some(owner)
        })?;
        if owner.is_none() {
            let mapped_prefix = u32::from_ne_bytes([0, 0, 0xff, 0xff]);
            // MIB_TCP6ROW_OWNER_PID starts with (address[4], scope, port) for each endpoint.
            owner = table_owner(AF_INET6, 14, deadline, |row| {
                (row[12] == MIB_TCP_STATE_ESTAB
                    && row[..4] == [0, 0, mapped_prefix, local]
                    && row[6..10] == [0, 0, mapped_prefix, remote]
                    && ports_match(row[5], row[11]))
                .then_some(row[13])
            })?;
        }
        match owner {
            None | Some(0) => Ok(false),
            Some(owner) if owner == peer.pid => Ok(true),
            Some(_) => Err(io::Error::new(
                io::ErrorKind::PermissionDenied,
                "WebDriver connection belongs to a different process",
            )),
        }
    }
}

#[cfg(not(any(target_os = "linux", windows)))]
mod platform {
    use super::*;
    pub(super) fn owns_connection(
        _: SocketAddrV4,
        _: SocketAddrV4,
        _: &DriverPeer,
        _: Instant,
    ) -> io::Result<bool> {
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "WebDriver connection ownership is unsupported on this platform",
        ))
    }
}
