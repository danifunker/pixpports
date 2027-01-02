#!/usr/bin/env python3
"""crates.py OUT: copies of two crates of legcon's for Windows XP, and cargo's arguments that put them in the build:
  - dirs-sys: SHGetFolderPathW in place of SHGetKnownFolderPath (Windows Vista). XP has no folder for downloads
  - windows-core: three functions of COM from ole32.dll, where every Windows has them, not combase.dll (Windows 8)"""
import glob, os, re, shutil, sys
out = os.path.abspath(sys.argv[1])
reg = os.path.expanduser(os.environ.get("CARGO_HOME", "~/.cargo")) + "/registry/src/*/"
def copy(name):
    d = os.path.join(out, name)
    shutil.rmtree(d, ignore_errors=True)
    found = glob.glob(reg + name)
    if not found: sys.exit(f"crates.py: {name} is not in cargo's registry (cargo fetch)")
    shutil.copytree(found[0], d)
    print(f"--config\npatch.crates-io.{name.rsplit('-', 1)[0]}.path='{d}'")
    return d
p = copy("dirs-sys-0.5.0") + "/src/lib.rs"
s = open(p).read()
a = s.index("pub fn known_folder(folder_id"); b = s.index("pub fn known_folder_profile()")
s = s[:a] + '''#[link(name = "shell32")]
extern "system" {
    fn SHGetFolderPathW(owner: *mut c_void, folder: i32, token: *mut c_void, flags: u32, path: *mut u16) -> i32;
}

pub fn known_folder(folder: i32) -> Option<PathBuf> {
    let mut path = [0u16; 260];
    if folder < 0 || unsafe { SHGetFolderPathW(std::ptr::null_mut(), folder, std::ptr::null_mut(), 0, path.as_mut_ptr()) } != 0 {
        return None;
    }
    let len = path.iter().position(|&c| c == 0).unwrap_or(path.len());
    Some(PathBuf::from(<OsString as OsStringExt>::from_wide(&path[..len])))
}

''' + s[b:]
csidl = dict(Profile=0x28, RoamingAppData=0x1a, LocalAppData=0x1c, Music=0x0d, Desktop=0x10, Documents=0x05,
             Downloads=-1, Pictures=0x27, Public=-1, Templates=0x15, Videos=0x0e)
s = re.sub(r"Shell::FOLDERID_(\w+)", lambda m: str(csidl[m[1]]), s)
s = s.replace("use std::slice;\n", "", 1).replace("use super::windows::Win32::UI::Shell;\n", "", 1)
open(p, "w").write(s)
d = copy("windows-core-0.62.2")
for p in ("bindings.rs", "marshaler.rs"):
    p = f"{d}/src/imp/{p}"; s = open(p).read(); open(p, "w").write(s.replace('"combase.dll"', '"ole32.dll"'))
