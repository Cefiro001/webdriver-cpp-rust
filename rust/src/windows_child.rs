use std::ffi::{OsStr, c_void};
use std::fs::File;
use std::io;
use std::mem::{size_of, zeroed};
use std::os::windows::ffi::OsStrExt;
use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle, RawHandle};
use std::path::Path;
use std::ptr::{null, null_mut};

#[repr(C)]
struct StartupInfo {
    size: u32,
    reserved: *mut u16,
    desktop: *mut u16,
    title: *mut u16,
    dimensions_and_fill: [u32; 7],
    flags: u32,
    show_window: u16,
    reserved_size: u16,
    reserved_bytes: *mut u8,
    stdin: RawHandle,
    stdout: RawHandle,
    stderr: RawHandle,
}

#[repr(C)]
struct StartupInfoEx {
    basic: StartupInfo,
    attributes: *mut c_void,
}

#[repr(C)]
struct ProcessInfo {
    process: RawHandle,
    thread: RawHandle,
    process_id: u32,
    thread_id: u32,
}

#[link(name = "kernel32")]
unsafe extern "system" {
    fn InitializeProcThreadAttributeList(
        list: *mut c_void,
        count: u32,
        flags: u32,
        size: *mut usize,
    ) -> i32;
    fn UpdateProcThreadAttribute(
        list: *mut c_void,
        flags: u32,
        attribute: usize,
        value: *mut c_void,
        size: usize,
        previous: *mut c_void,
        previous_size: *mut usize,
    ) -> i32;
    fn DeleteProcThreadAttributeList(list: *mut c_void);
    fn GetStdHandle(kind: u32) -> RawHandle;
    fn GetCurrentProcess() -> RawHandle;
    fn DuplicateHandle(
        source: RawHandle,
        handle: RawHandle,
        target: RawHandle,
        copy: *mut RawHandle,
        access: u32,
        inherit: i32,
        options: u32,
    ) -> i32;
    fn SetHandleInformation(handle: RawHandle, mask: u32, value: u32) -> i32;
    fn CreateProcessW(
        app: *const u16,
        command: *mut u16,
        process_security: *const c_void,
        thread_security: *const c_void,
        inherit: i32,
        flags: u32,
        env: *const c_void,
        directory: *const u16,
        startup: *mut StartupInfo,
        info: *mut ProcessInfo,
    ) -> i32;
    fn WaitForSingleObject(handle: RawHandle, timeout: u32) -> u32;
    fn TerminateProcess(handle: RawHandle, code: u32) -> i32;
}

struct Attributes(Vec<usize>);

impl Drop for Attributes {
    fn drop(&mut self) {
        unsafe { DeleteProcThreadAttributeList(self.0.as_mut_ptr().cast()) };
    }
}

fn quoted_arg(command: &mut Vec<u16>, argument: &OsStr) -> io::Result<()> {
    command.push(b'"' as u16);
    let mut slashes = 0;
    for unit in argument.encode_wide() {
        if unit == 0 {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "NUL in driver argument",
            ));
        }
        if unit == b'\\' as u16 {
            slashes += 1;
        } else {
            let n = if unit == b'"' as u16 {
                2 * slashes + 1
            } else {
                slashes
            };
            command.extend(std::iter::repeat_n(b'\\' as u16, n));
            command.push(unit);
            slashes = 0;
        }
    }
    command.extend(std::iter::repeat_n(b'\\' as u16, 2 * slashes));
    command.push(b'"' as u16);
    Ok(())
}

fn driver_input() -> io::Result<File> {
    unsafe {
        let input = GetStdHandle(-10i32 as u32); // STD_INPUT_HANDLE
        if input.is_null() || input == -1isize as RawHandle {
            return File::open(r"\\.\NUL");
        }
        let current = GetCurrentProcess();
        let mut copy = null_mut();
        if DuplicateHandle(current, input, current, &mut copy, 0, 0, 2) == 0 {
            return Err(io::Error::last_os_error());
        }
        Ok(File::from_raw_handle(copy))
    }
}

pub(super) fn spawn(executable: &Path, args: &[String], log: Option<File>) -> io::Result<Child> {
    let mut command = Vec::new();
    quoted_arg(&mut command, executable.as_os_str())?;
    for arg in args {
        command.push(b' ' as u16);
        quoted_arg(&mut command, OsStr::new(arg))?;
    }
    command.push(0);
    let app: Vec<_> = executable
        .as_os_str()
        .encode_wide()
        .chain(Some(0))
        .collect();
    let input = driver_input()?;
    let output = match log {
        Some(file) => file,
        None => File::options().write(true).open(r"\\.\NUL")?,
    };
    let mut handles = [input.as_raw_handle(), output.as_raw_handle()];
    unsafe {
        let mut bytes = 0;
        InitializeProcThreadAttributeList(null_mut(), 1, 0, &mut bytes);
        if bytes == 0 {
            return Err(io::Error::last_os_error());
        }
        let mut storage = vec![0usize; bytes.div_ceil(size_of::<usize>())];
        let list = storage.as_mut_ptr().cast();
        if InitializeProcThreadAttributeList(list, 1, 0, &mut bytes) == 0 {
            return Err(io::Error::last_os_error());
        }
        let _attributes = Attributes(storage);
        let mut startup: StartupInfoEx = zeroed();
        startup.basic.size = size_of::<StartupInfoEx>() as u32;
        startup.basic.flags = 0x100; // STARTF_USESTDHANDLES
        startup.basic.stdin = handles[0];
        startup.basic.stdout = handles[1];
        startup.basic.stderr = handles[1];
        startup.attributes = list;
        let mut info: ProcessInfo = zeroed();
        // Only these local handles are eligible, and both close after spawning.
        for &handle in &handles {
            if SetHandleInformation(handle, 1, 1) == 0 {
                return Err(io::Error::last_os_error());
            }
        }
        const HANDLE_LIST: usize = 0x0002_0002;
        if UpdateProcThreadAttribute(
            list,
            0,
            HANDLE_LIST,
            handles.as_mut_ptr().cast(),
            size_of_val(&handles),
            null_mut(),
            null_mut(),
        ) == 0
        {
            return Err(io::Error::last_os_error());
        }
        const EXTENDED_STARTUPINFO_PRESENT: u32 = 0x0008_0000;
        if CreateProcessW(
            app.as_ptr(),
            command.as_mut_ptr(),
            null(),
            null(),
            1,
            EXTENDED_STARTUPINFO_PRESENT,
            null(),
            null(),
            (&raw mut startup).cast::<StartupInfo>(),
            &mut info,
        ) == 0
        {
            return Err(io::Error::last_os_error());
        }
        drop(OwnedHandle::from_raw_handle(info.thread));
        Ok(Child {
            process: OwnedHandle::from_raw_handle(info.process),
            id: info.process_id,
        })
    }
}

#[derive(Debug)]
pub(super) struct Child {
    process: OwnedHandle,
    id: u32,
}

impl Child {
    pub(super) fn id(&self) -> u32 {
        self.id
    }

    pub(super) fn try_wait(&mut self) -> io::Result<Option<()>> {
        match unsafe { WaitForSingleObject(self.process.as_raw_handle(), 0) } {
            0 => Ok(Some(())),
            258 => Ok(None),
            _ => Err(io::Error::last_os_error()),
        }
    }

    pub(super) fn kill(&mut self) -> io::Result<()> {
        if unsafe { TerminateProcess(self.process.as_raw_handle(), 1) } != 0 {
            Ok(())
        } else {
            Err(io::Error::last_os_error())
        }
    }

    pub(super) fn wait(&mut self) -> io::Result<()> {
        if unsafe { WaitForSingleObject(self.process.as_raw_handle(), u32::MAX) } == 0 {
            Ok(())
        } else {
            Err(io::Error::last_os_error())
        }
    }
}
