//! `diva_padcfg.dll`, the MikuPadConfig DivaModLoader mod for the PC Mega Mix+ client: in play,
//! controllers follow a per-button map (1.0.6 key config +0x18) from the mod's config.toml, the
//! keyboard keeps the game's Key Config. One hook on FUN_140274230; docs/RE/keyconfig.md#mikupadconfig,
//! mods/MikuPadConfig/README.md. Build: `--target x86_64-pc-windows-gnu -p diva-padcfg`.

pub mod model;

#[cfg(windows)]
mod config;
#[cfg(windows)]
mod hook;
#[cfg(windows)]
mod play;

#[cfg(windows)]
pub mod entry {
    use std::sync::atomic::{AtomicBool, AtomicU32, Ordering};

    static FRAME: AtomicU32 = AtomicU32::new(0);
    static HOOKED: AtomicBool = AtomicBool::new(false);

    #[unsafe(no_mangle)]
    pub extern "C" fn Init() {
        crate::config::open_log();
        crate::config::reload(true);
    }

    #[unsafe(no_mangle)]
    pub extern "C" fn PostInit() {}

    /// Install from the game's thread once it runs (as MikuProbe), retried every second for a minute.
    fn install(frame: u32) {
        if HOOKED.load(Ordering::Relaxed) || frame < 30 || !frame.is_multiple_of(60) {
            return;
        }
        if crate::play::install() {
            HOOKED.store(true, Ordering::Relaxed);
            crate::log!("play input hook installed");
        } else if frame >= 30 + 60 * 60 {
            HOOKED.store(true, Ordering::Relaxed);
            crate::log!("play input hook NOT installed: unexpected code (other exe version?)");
        }
    }

    #[unsafe(no_mangle)]
    pub extern "C" fn OnFrame(_swap_chain: usize) {
        let frame = FRAME.fetch_add(1, Ordering::Relaxed);
        install(frame);
        if frame.is_multiple_of(60) {
            crate::config::reload(false);
        }
        if frame.is_multiple_of(600) && crate::config::LOG_INPUT.load(Ordering::Relaxed) {
            crate::log!(
                "frame {frame}: {} play input calls",
                crate::play::CALLS.load(Ordering::Relaxed)
            );
        }
    }
}
