use std::fs::{self, File};
use std::io;
use std::path::{Component, Path};

fn unsafe_path() -> io::Error {
    io::Error::new(
        io::ErrorKind::PermissionDenied,
        "Cannot open a private regular log file at the requested path.",
    )
}

pub(super) fn open(path: &Path) -> io::Result<File> {
    if path.file_name().is_none() || path.components().any(|p| p == Component::ParentDir) {
        return Err(unsafe_path());
    }
    platform::open(&std::path::absolute(path)?)
}

#[cfg(target_os = "linux")]
mod platform {
    use super::*;
    use std::os::fd::AsRawFd;
    use std::os::unix::fs::{DirBuilderExt, MetadataExt, OpenOptionsExt};

    unsafe extern "C" {
        fn geteuid() -> u32;
    }

    pub(super) fn open(path: &Path) -> io::Result<File> {
        // procfs resolves each next name relative to the already opened directory.
        // The parent cannot be replaced between validation and the final append.
        let mut dir = File::open("/")?;
        let uid = unsafe { geteuid() };
        let check_dir = |dir: &File, final_dir: bool| -> io::Result<()> {
            let st = dir.metadata()?;
            if (st.uid() != 0 && st.uid() != uid)
                || (st.mode() & 0o022 != 0 && (final_dir || st.mode() & 0o1000 == 0))
            {
                return Err(unsafe_path());
            }
            Ok(())
        };
        for component in path.parent().ok_or_else(unsafe_path)?.components() {
            let Component::Normal(name) = component else {
                continue;
            };
            check_dir(&dir, false)?;
            let entry = Path::new("/proc/self/fd")
                .join(dir.as_raw_fd().to_string())
                .join(name);
            let metadata = match fs::symlink_metadata(&entry) {
                Err(err) if err.kind() == io::ErrorKind::NotFound => {
                    if let Err(err) = fs::DirBuilder::new().mode(0o700).create(&entry)
                        && err.kind() != io::ErrorKind::AlreadyExists
                    {
                        return Err(err);
                    }
                    fs::symlink_metadata(&entry)?
                }
                result => result?,
            };
            // The trailing slash requires a directory even if the name changes.
            if !metadata.is_dir() {
                return Err(unsafe_path());
            }
            let next = File::open(entry.join("."))?;
            let opened = next.metadata()?;
            if opened.dev() != metadata.dev() || opened.ino() != metadata.ino() {
                return Err(unsafe_path());
            }
            dir = next;
        }
        check_dir(&dir, true)?;
        let entry = Path::new("/proc/self/fd")
            .join(dir.as_raw_fd().to_string())
            .join(path.file_name().ok_or_else(unsafe_path)?);
        let private = |st: &fs::Metadata| {
            st.is_file() && st.uid() == uid && st.nlink() == 1 && st.mode() & 0o077 == 0
        };
        let file = match fs::OpenOptions::new()
            .append(true)
            .create_new(true)
            .mode(0o600)
            .open(&entry)
        {
            Err(err) if err.kind() == io::ErrorKind::AlreadyExists => {
                // Only the caller or root can replace entries in the pinned parent.
                let before = fs::symlink_metadata(&entry)?;
                if !private(&before) {
                    return Err(unsafe_path());
                }
                fs::OpenOptions::new().append(true).open(entry)?
            }
            result => result?,
        };
        if !private(&file.metadata()?) {
            return Err(unsafe_path());
        }
        Ok(file)
    }
}

#[cfg(windows)]
mod platform {
    use super::*;
    use std::ffi::{OsStr, c_void};
    use std::mem::{size_of, zeroed};
    use std::os::windows::ffi::OsStrExt;
    use std::os::windows::fs::{MetadataExt, OpenOptionsExt};
    use std::os::windows::io::{AsRawHandle, FromRawHandle, OwnedHandle, RawHandle};
    use std::path::{PathBuf, Prefix};
    use std::ptr::null_mut;

    type Ptr = *mut c_void;
    const REPARSE: u32 = 0x400;
    const OPEN_REPARSE: u32 = 0x0020_0000;
    const DACL: u32 = 4;
    const PRIVATE_ACL: &str = "D:P(A;;FA;;;OW)";

    #[repr(C)]
    struct UnicodeString {
        length: u16,
        capacity: u16,
        buffer: *mut u16,
    }
    #[repr(C)]
    struct ObjectAttributes {
        length: u32,
        root: RawHandle,
        name: *mut UnicodeString,
        flags: u32,
        descriptor: Ptr,
        security_qos: Ptr,
    }
    #[repr(C)]
    struct IoStatusBlock {
        status_or_pointer: usize,
        information: usize,
    }
    #[repr(C)]
    struct FileInfo {
        attributes: u32,
        times: [u32; 6],
        volume: u32,
        size: [u32; 2],
        links: u32,
        index: [u32; 2],
    }
    #[link(name = "kernel32")]
    unsafe extern "system" {
        fn GetDriveTypeW(root: *const u16) -> u32;
        fn GetFinalPathNameByHandleW(file: RawHandle, path: *mut u16, size: u32, flags: u32)
        -> u32;
        fn GetFileInformationByHandle(file: RawHandle, info: *mut FileInfo) -> i32;
        fn GetFileType(file: RawHandle) -> u32;
        fn LocalFree(allocation: Ptr) -> Ptr;
        fn GetCurrentProcess() -> RawHandle;
    }
    #[link(name = "ntdll")]
    unsafe extern "system" {
        fn RtlNtStatusToDosError(status: i32) -> u32;
        fn NtCreateFile(
            handle: *mut RawHandle,
            access: u32,
            attributes: *mut ObjectAttributes,
            status: *mut IoStatusBlock,
            allocation_size: *const i64,
            file_attributes: u32,
            share: u32,
            disposition: u32,
            options: u32,
            extended_attributes: Ptr,
            extended_length: u32,
        ) -> i32;
    }
    #[link(name = "advapi32")]
    unsafe extern "system" {
        fn ConvertStringSecurityDescriptorToSecurityDescriptorW(
            sddl: *const u16,
            revision: u32,
            descriptor: *mut Ptr,
            size: *mut u32,
        ) -> i32;
        fn ConvertSecurityDescriptorToStringSecurityDescriptorW(
            descriptor: Ptr,
            revision: u32,
            info: u32,
            sddl: *mut *mut u16,
            size: *mut u32,
        ) -> i32;
        fn GetSecurityInfo(
            file: RawHandle,
            kind: u32,
            info: u32,
            owner: *mut Ptr,
            group: *mut Ptr,
            dacl: *mut Ptr,
            sacl: *mut Ptr,
            descriptor: *mut Ptr,
        ) -> u32;
        fn OpenProcessToken(process: RawHandle, access: u32, token: *mut RawHandle) -> i32;
        fn GetTokenInformation(
            token: RawHandle,
            class: u32,
            buf: Ptr,
            size: u32,
            needed: *mut u32,
        ) -> i32;
        fn EqualSid(left: Ptr, right: Ptr) -> i32;
    }
    struct Local(Ptr);
    impl Drop for Local {
        fn drop(&mut self) {
            unsafe {
                LocalFree(self.0);
            }
        }
    }
    fn check_security(file: &File) -> io::Result<()> {
        unsafe {
            let mut token = null_mut();
            if OpenProcessToken(GetCurrentProcess(), 8, &mut token) == 0 {
                return Err(io::Error::last_os_error());
            }
            let token = OwnedHandle::from_raw_handle(token);
            let mut length = 0;
            // TOKEN_OWNER starts with one pointer to a SID in the returned buffer.
            GetTokenInformation(token.as_raw_handle(), 4, null_mut(), 0, &mut length);
            let mut data = vec![0usize; (length as usize).div_ceil(size_of::<usize>())];
            if data.is_empty()
                || GetTokenInformation(
                    token.as_raw_handle(),
                    4,
                    data.as_mut_ptr().cast(),
                    length,
                    &mut length,
                ) == 0
            {
                return Err(io::Error::last_os_error());
            }
            let (mut owner, mut descriptor) = (null_mut(), null_mut());
            let result = GetSecurityInfo(
                file.as_raw_handle(),
                1,
                1 | DACL,
                &mut owner,
                null_mut(),
                null_mut(),
                null_mut(),
                &mut descriptor,
            );
            if result != 0 {
                return Err(io::Error::from_raw_os_error(result as i32));
            }
            let descriptor = Local(descriptor);
            if EqualSid(owner, data[0] as Ptr) == 0 {
                return Err(unsafe_path());
            }
            let mut encoded = null_mut();
            if ConvertSecurityDescriptorToStringSecurityDescriptorW(
                descriptor.0,
                1,
                DACL,
                &mut encoded,
                &mut length,
            ) == 0
            {
                return Err(io::Error::last_os_error());
            }
            let _encoded = Local(encoded.cast());
            let words = std::slice::from_raw_parts(encoded, length as usize);
            let acl = String::from_utf16_lossy(words.strip_suffix(&[0]).unwrap_or(words));
            if acl != PRIVATE_ACL && acl != "D:PAI(A;;FA;;;OW)" {
                return Err(unsafe_path());
            }
        }
        Ok(())
    }
    // Open one name relative to the verified directory, including on creation.
    fn open_component(
        parent: &File,
        name: &OsStr,
        directory: bool,
        descriptor: Ptr,
    ) -> io::Result<File> {
        const SYNCHRONIZE: u32 = 0x0010_0000;
        const READ_ATTRIBUTES: u32 = 0x80;
        const TRAVERSE: u32 = 0x20;
        const APPEND_DATA: u32 = 4;
        const READ_CONTROL: u32 = 0x0002_0000;
        const FILE_OPEN_IF: u32 = 3;
        const SYNCHRONOUS_IO_NONALERT: u32 = 0x20;
        const DIRECTORY_FILE: u32 = 1;
        const NON_DIRECTORY_FILE: u32 = 0x40;
        let (rights, sharing, kind) = if directory {
            (TRAVERSE, 1, DIRECTORY_FILE)
        } else {
            (APPEND_DATA | READ_CONTROL, 3, NON_DIRECTORY_FILE)
        };
        let mut wide: Vec<_> = name.encode_wide().collect();
        let length = u16::try_from(size_of_val(wide.as_slice())).map_err(|_| unsafe_path())?;
        let mut name = UnicodeString {
            length,
            capacity: length,
            buffer: wide.as_mut_ptr(),
        };
        let mut attributes = ObjectAttributes {
            length: size_of::<ObjectAttributes>() as u32,
            root: parent.as_raw_handle(),
            name: &mut name,
            flags: 0x40, // OBJ_CASE_INSENSITIVE
            descriptor,
            security_qos: null_mut(),
        };
        unsafe {
            let mut handle = null_mut();
            let mut status = zeroed();
            let result = NtCreateFile(
                &mut handle,
                SYNCHRONIZE | READ_ATTRIBUTES | rights,
                &mut attributes,
                &mut status,
                std::ptr::null(),
                0x80,
                sharing,
                FILE_OPEN_IF,
                OPEN_REPARSE | SYNCHRONOUS_IO_NONALERT | kind,
                null_mut(),
                0,
            );
            if result < 0 {
                return Err(io::Error::from_raw_os_error(
                    RtlNtStatusToDosError(result) as i32
                ));
            }
            Ok(File::from_raw_handle(handle))
        }
    }
    pub(super) fn local_drive_type(kind: u32) -> bool {
        matches!(kind, 2 | 3 | 6) // removable, fixed, RAM disk
    }
    fn check_local_volume(root: &File) -> io::Result<()> {
        // A local volume GUID must be available for this specific open root.
        const FLAGS: u32 = 1 | 8; // VOLUME_NAME_GUID | FILE_NAME_OPENED
        let handle = root.as_raw_handle();
        let size = unsafe { GetFinalPathNameByHandleW(handle, null_mut(), 0, FLAGS) };
        if size == 0 || size > 32768 {
            return Err(unsafe_path());
        }
        let mut name = vec![0u16; size as usize];
        let len = unsafe { GetFinalPathNameByHandleW(handle, name.as_mut_ptr(), size, FLAGS) };
        let prefix: Vec<_> = r"\\?\Volume{".encode_utf16().collect();
        if len == 0 || len >= size || !name[..len as usize].starts_with(&prefix) {
            return Err(unsafe_path());
        }
        Ok(())
    }
    fn pin_directory(file: File) -> io::Result<File> {
        let metadata = file.metadata()?;
        if !metadata.is_dir() || metadata.file_attributes() & REPARSE != 0 {
            return Err(unsafe_path());
        }
        Ok(file)
    }
    pub(super) fn open(path: &Path) -> io::Result<File> {
        let mut components = path.parent().ok_or_else(unsafe_path)?.components();
        let Some(Component::Prefix(prefix)) = components.next() else {
            return Err(unsafe_path());
        };
        if !matches!(prefix.kind(), Prefix::Disk(_))
            || components.next() != Some(Component::RootDir)
        {
            return Err(unsafe_path());
        }
        let mut directory = PathBuf::from(prefix.as_os_str());
        directory.push(r"\");
        let drive: Vec<_> = directory.as_os_str().encode_wide().chain(Some(0)).collect();
        if !local_drive_type(unsafe { GetDriveTypeW(drive.as_ptr()) }) {
            return Err(unsafe_path());
        }
        let root = fs::OpenOptions::new()
            .access_mode(0x20 | 0x80)
            .share_mode(7)
            .custom_flags(0x0200_0000 | OPEN_REPARSE)
            .open(directory)?;
        check_local_volume(&root)?;
        let mut pins = vec![pin_directory(root)?];
        for part in path.components() {
            if let Component::Normal(name) = part {
                let wide = name.encode_wide().collect::<Vec<_>>();
                if wide.contains(&0) || wide.contains(&58) || matches!(wide.last(), Some(32 | 46)) {
                    return Err(unsafe_path());
                }
            }
        }
        for part in components {
            if let Component::Normal(name) = part {
                let child = open_component(pins.last().unwrap(), name, true, null_mut())?;
                pins.push(pin_directory(child)?);
            }
        }
        let name = path.file_name().ok_or_else(unsafe_path)?;
        let sddl: Vec<_> = PRIVATE_ACL.encode_utf16().chain(Some(0)).collect();
        let file = unsafe {
            let mut descriptor = null_mut();
            if ConvertStringSecurityDescriptorToSecurityDescriptorW(
                sddl.as_ptr(),
                1,
                &mut descriptor,
                null_mut(),
            ) == 0
            {
                return Err(io::Error::last_os_error());
            }
            let descriptor = Local(descriptor);
            let file = open_component(pins.last().unwrap(), name, false, descriptor.0)?;
            let handle = file.as_raw_handle();
            let mut info: FileInfo = zeroed();
            if GetFileType(handle) != 1
                || GetFileInformationByHandle(handle, &mut info) == 0
                || info.links != 1
                || info.attributes & (REPARSE | 0x10) != 0
            {
                return Err(unsafe_path());
            }
            file
        };
        check_security(&file)?;
        Ok(file)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Write;
    use std::time::{SystemTime, UNIX_EPOCH};

    #[cfg(windows)]
    #[test]
    fn log_drive_must_be_local() {
        for kind in 0..=6 {
            assert_eq!(platform::local_drive_type(kind), matches!(kind, 2 | 3 | 6));
        }
    }

    #[test]
    fn private_logs_append_and_reject_another_link() {
        let nonce = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .unwrap()
            .as_nanos();
        let root =
            std::env::temp_dir().join(format!("webdriver-log-{}-{nonce}", std::process::id()));
        fs::create_dir(&root).unwrap();
        let path = root.join("logs").join("driver.log");
        open(&path).unwrap().write_all(b"first\n").unwrap();
        open(&path).unwrap().write_all(b"second\n").unwrap();
        let expected = b"first\nsecond\n";
        assert_eq!(fs::read(&path).unwrap(), expected);

        let alias = root.join("alias.log");
        fs::hard_link(&path, &alias).unwrap();
        assert!(open(&alias).is_err());
        assert!(open(&path).is_err());
        assert_eq!(fs::read(&path).unwrap(), expected);
        fs::remove_file(alias).unwrap();

        #[cfg(windows)]
        {
            use std::os::windows::fs::OpenOptionsExt;
            // Hold DELETE access to an ordinary directory while attempting to create a log.
            let _held = fs::OpenOptions::new()
                .access_mode(0x0001_0000)
                .share_mode(7)
                .custom_flags(0x0200_0000)
                .open(path.parent().unwrap())
                .unwrap();
            let pending = path.with_file_name("pending.log");
            assert!(open(&pending).is_err());
            assert!(!pending.exists());
        }

        #[cfg(target_os = "linux")]
        {
            use std::os::unix::fs::{PermissionsExt, symlink};
            let alias = root.join("directory-link");
            symlink(path.parent().unwrap(), &alias).unwrap();
            assert!(open(&alias.join("other.log")).is_err());
            assert!(!path.with_file_name("other.log").exists());
            let leaf = root.join("leaf-link");
            symlink(&path, &leaf).unwrap();
            assert!(open(&leaf).is_err());
            fs::set_permissions(path.parent().unwrap(), fs::Permissions::from_mode(0o777)).unwrap();
            assert!(open(&path).is_err());
        }
        assert_eq!(fs::read(&path).unwrap(), expected);
        fs::remove_dir_all(root).unwrap();
    }
}

#[cfg(not(any(target_os = "linux", windows)))]
mod platform {
    use super::*;
    pub(super) fn open(_: &Path) -> io::Result<File> {
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "Private file logs require Windows or Linux.",
        ))
    }
}
