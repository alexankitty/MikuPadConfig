//! config.toml next to the DLL (also read by DivaModLoader), reloaded when it changes, and
//! `MikuPadConfig.log`; docs/RE/keyconfig.md#mikupadconfig.

use std::io::Write;
use std::path::PathBuf;
use std::sync::atomic::{AtomicBool, AtomicU8, Ordering};
use std::sync::{Mutex, OnceLock};
use std::time::SystemTime;

use diva_formats::bindings::PHYS;

/// Slot per physical input (0xff: none), read by the play hook.
pub static SLOTS: [AtomicU8; PHYS] = [const { AtomicU8::new(0xff) }; PHYS];

pub static LOG_INPUT: AtomicBool = AtomicBool::new(false);

static DIR: OnceLock<PathBuf> = OnceLock::new();
static STAMP: Mutex<Option<SystemTime>> = Mutex::new(None);
static LOG: Mutex<Option<std::fs::File>> = Mutex::new(None);

unsafe extern "system" {
    fn GetModuleHandleExW(flags: u32, name: *const u16, module: *mut usize) -> i32;
    fn GetModuleFileNameW(module: usize, name: *mut u16, size: u32) -> u32;
}

fn dir() -> &'static PathBuf {
    DIR.get_or_init(|| module_dir().unwrap_or_else(|| PathBuf::from("mods/MikuPadConfig")))
}

fn module_dir() -> Option<PathBuf> {
    use std::os::windows::ffi::OsStringExt;
    const FROM_ADDRESS: u32 = 0x4;
    const UNCHANGED_REFCOUNT: u32 = 0x2;
    let mut module = 0usize;
    let here = module_dir as *const () as *const u16;
    if unsafe { GetModuleHandleExW(FROM_ADDRESS | UNCHANGED_REFCOUNT, here, &mut module) } == 0 {
        return None;
    }
    let mut buf = vec![0u16; 4096];
    let n = unsafe { GetModuleFileNameW(module, buf.as_mut_ptr(), buf.len() as u32) } as usize;
    if n == 0 || n >= buf.len() {
        return None;
    }
    let path = PathBuf::from(std::ffi::OsString::from_wide(&buf[..n]));
    path.parent().map(PathBuf::from)
}

/// Read config.toml when its time stamp changed (or `force`); a broken file keeps the last map.
pub fn reload(force: bool) {
    let path = dir().join("config.toml");
    let stamp = std::fs::metadata(&path).and_then(|m| m.modified()).ok();
    {
        let mut last = STAMP.lock().unwrap();
        if !force && *last == stamp {
            return;
        }
        *last = stamp;
    }
    let text = std::fs::read_to_string(&path).unwrap_or_default();
    match crate::model::parse_config(&text) {
        Ok(c) => {
            for b in c.rejected {
                crate::log!("ignoring {b}");
            }
            for (a, s) in SLOTS.iter().zip(crate::model::assign_slots(&c.pad)) {
                a.store(s.unwrap_or(0xff), Ordering::SeqCst);
            }
            LOG_INPUT.store(c.log_input, Ordering::SeqCst);
            crate::log!("pad map: {}", crate::model::describe(&c.pad));
        }
        Err(e) => crate::log!("config.toml not read ({e}); keeping the last map"),
    }
}

pub fn open_log() {
    *LOG.lock().unwrap() = std::fs::File::create(dir().join("MikuPadConfig.log")).ok();
}

pub fn write_log(msg: std::fmt::Arguments) {
    if let Some(f) = LOG.lock().unwrap().as_mut() {
        let _ = writeln!(f, "{msg}");
    }
}

#[macro_export]
macro_rules! log {
    ($($a:tt)*) => { $crate::config::write_log(format_args!($($a)*)) };
}
