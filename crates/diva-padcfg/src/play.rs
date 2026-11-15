//! FUN_140274230 (play, input, b) replaced: the original with the pad ids masked out of the
//! input object's down set (+0x30), then the configured slots of the held pad inputs, with
//! FUN_14027c1e0 for the new slide slots; docs/RE/keyconfig.md#mikupadconfig.

use std::ffi::c_void;
use std::sync::atomic::{AtomicUsize, Ordering};

use diva_formats::bindings::PHYS;

use crate::model::{PAD_IDS, held_inputs, slots_held};

const TARGET: usize = 0x140274230;
const PROLOGUE: [u8; 14] = [
    0x48, 0x89, 0x5c, 0x24, 0x10, 0x48, 0x89, 0x6c, 0x24, 0x20, 0x56, 0x57, 0x41, 0x56,
];
/// FUN_14027c1e0 (slide repeat map, slot).
const SLIDE_HELD: usize = 0x14027c1e0;
/// Pad manager (FUN_1402b3ca0): +8 Steam Input list (FUN_1402b3d70), +0x18 XInput
/// (FUN_1402b4060), +0x28 DirectInput (FUN_1402b45b0). `docs/RE/keyconfig.md`.
const PADS: usize = 0x1411481f0;

static TRAMPOLINE: AtomicUsize = AtomicUsize::new(0);
/// Hook calls (`log_input`).
pub static CALLS: AtomicUsize = AtomicUsize::new(0);
/// Last pad slots per button (`log_input`).
static LAST: [std::sync::atomic::AtomicU64; 8] =
    [const { std::sync::atomic::AtomicU64::new(0) }; 8];

unsafe extern "system" {
    fn GetCurrentProcess() -> isize;
    fn ReadProcessMemory(
        process: isize,
        base: *const c_void,
        buffer: *mut c_void,
        size: usize,
        read: *mut usize,
    ) -> i32;
}

fn rd<const N: usize>(addr: usize) -> Option<[u8; N]> {
    let mut b = [0u8; N];
    let mut got = 0usize;
    let ok = unsafe {
        ReadProcessMemory(
            GetCurrentProcess(),
            addr as *const c_void,
            b.as_mut_ptr() as *mut c_void,
            N,
            &mut got,
        )
    };
    (ok != 0 && got == N).then_some(b)
}

fn rd_u64(addr: usize) -> Option<u64> {
    rd::<8>(addr).map(u64::from_le_bytes)
}

/// The devices (node + 0x10) of the list whose head pointer is at `head_at`.
fn devices(head_at: usize) -> Vec<usize> {
    let mut out = Vec::new();
    let Some(head) = rd_u64(head_at) else {
        return out;
    };
    let mut node = rd_u64(head as usize).unwrap_or(head);
    while node != head && out.len() < 16 {
        out.push(node as usize + 0x10);
        node = match rd_u64(node as usize) {
            Some(n) => n,
            None => break,
        };
    }
    out
}

/// Right stick down: id 157 unless a Steam Input pad is present (its 157 is RX, FUN_1402b3d70 at
/// 0x1402b3e67); then per device: XInput / DirectInput bit 157, Steam Input RY (+0xc8) above
/// deadzone (+0x27c) x 1000.
fn rstick_down(down: &[u64; 3]) -> bool {
    let merged = down[2] >> (157 - 128) & 1 != 0;
    let Some(mgr) = rd_u64(PADS).filter(|&m| m != 0) else {
        return merged;
    };
    let mgr = mgr as usize;
    let steam = devices(mgr + 8);
    if steam.is_empty() {
        return merged;
    }
    let bit = |dev: usize, at: usize| rd_u64(dev + at).is_some_and(|w| w >> 29 & 1 != 0);
    devices(mgr + 0x18).into_iter().any(|d| bit(d, 0x48))
        || devices(mgr + 0x28).into_iter().any(|d| bit(d, 0x60))
        || steam.into_iter().any(|d| {
            let ry = rd::<4>(d + 0xc8).map(i32::from_le_bytes);
            let dz = rd::<4>(d + 0x27c).map(f32::from_le_bytes);
            matches!((ry, dz), (Some(ry), Some(dz)) if ry > (dz * 1000.0) as i32)
        })
}

extern "win64" fn hook(play: usize, input: usize, b: u32) -> u64 {
    let original: extern "win64" fn(usize, usize, u32) -> u64 =
        unsafe { std::mem::transmute(TRAMPOLINE.load(Ordering::SeqCst)) };
    CALLS.fetch_add(1, Ordering::Relaxed);
    if input == 0 {
        return original(play, input, b);
    }
    let set = (input + 0x30) as *mut [u64; 3];
    let saved = unsafe { set.read_volatile() };
    let masked = [0, 1, 2].map(|i| saved[i] & !PAD_IDS[i]);
    unsafe { set.write_volatile(masked) };
    let keys = original(play, input, b);
    unsafe { set.write_volatile(saved) };

    let mut slots = [None; PHYS];
    for (s, a) in slots.iter_mut().zip(&crate::config::SLOTS) {
        let v = a.load(Ordering::Relaxed);
        *s = (v != 0xff).then_some(v);
    }
    let held = held_inputs(&saved, rstick_down(&saved));
    let pad = slots_held(&slots, held) & crate::model::button_mask(b);
    let new = pad & !keys;
    if crate::config::LOG_INPUT.load(Ordering::Relaxed)
        && let Some(last) = LAST.get(b as usize)
        && last.swap(pad, Ordering::Relaxed) != pad
    {
        crate::log!("b {b} pad slots {pad:#x} keys {keys:#x} held {held:#x}");
    }
    let slide_held: extern "win64" fn(usize, i32) = unsafe { std::mem::transmute(SLIDE_HELD) };
    for s in 8..16 {
        if new >> s & 1 != 0 {
            slide_held(play + if s < 12 { 0x8e8 } else { 0x8f8 }, s as i32);
        }
    }
    keys | pad
}

pub fn install() -> bool {
    if TRAMPOLINE.load(Ordering::SeqCst) != 0 {
        return true;
    }
    crate::hook::install(TARGET, &PROLOGUE, hook as *const () as usize, &TRAMPOLINE)
}
