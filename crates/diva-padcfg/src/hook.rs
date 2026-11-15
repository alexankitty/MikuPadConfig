//! Prologue trampoline: the target's first bytes (position independent, checked) move to a
//! trampoline that jumps back; the target starts with `mov rax, hook; jmp rax`.

use std::ffi::c_void;

unsafe extern "system" {
    fn VirtualAlloc(addr: *mut c_void, size: usize, kind: u32, protect: u32) -> *mut c_void;
    fn VirtualProtect(addr: *mut c_void, size: usize, new: u32, old: *mut u32) -> i32;
    fn VirtualQuery(addr: *const c_void, buf: *mut [usize; 6], len: usize) -> usize;
    fn GetModuleHandleA(name: *const u8) -> usize;
    fn GetCurrentProcess() -> isize;
    fn FlushInstructionCache(process: isize, addr: *const c_void, size: usize) -> i32;
}

const MEM_COMMIT: u32 = 0x1000;
const PAGE_EXECUTE_READWRITE: u32 = 0x40;

fn committed(addr: usize) -> bool {
    let mut info = [0usize; 6];
    let got = unsafe { VirtualQuery(addr as *const c_void, &mut info, size_of::<[usize; 6]>()) };
    // MEMORY_BASIC_INFORMATION: state is the u32 at +0x20.
    got != 0 && info[4] as u32 == MEM_COMMIT
}

/// Hook `target` (whose first bytes must equal `prologue`, at least 12) with `hook`; the
/// trampoline that runs the original goes to `trampoline` before the patch.
pub fn install(
    target: usize,
    prologue: &[u8],
    hook: usize,
    trampoline: &std::sync::atomic::AtomicUsize,
) -> bool {
    let n = prologue.len();
    if n < 12 || unsafe { GetModuleHandleA(std::ptr::null()) } != 0x140000000 || !committed(target)
    {
        return false;
    }
    unsafe {
        let code = target as *mut u8;
        if std::slice::from_raw_parts(code, n) != prologue {
            return false;
        }
        let page = VirtualAlloc(std::ptr::null_mut(), 0x1000, 0x3000, PAGE_EXECUTE_READWRITE);
        if page.is_null() {
            return false;
        }
        let t = page as *mut u8;
        std::ptr::copy_nonoverlapping(prologue.as_ptr(), t, n);
        // jmp [rip+0]; target + n
        std::ptr::copy_nonoverlapping([0xFFu8, 0x25, 0, 0, 0, 0].as_ptr(), t.add(n), 6);
        (t.add(n + 6) as *mut u64).write_unaligned(target as u64 + n as u64);
        trampoline.store(t as usize, std::sync::atomic::Ordering::SeqCst);
        let mut patch = vec![0x90u8; n];
        patch[..2].copy_from_slice(&[0x48, 0xB8]);
        patch[2..10].copy_from_slice(&(hook as u64).to_le_bytes());
        patch[10..12].copy_from_slice(&[0xFF, 0xE0]);
        let mut old = 0u32;
        if VirtualProtect(code as *mut c_void, n, PAGE_EXECUTE_READWRITE, &mut old) == 0 {
            trampoline.store(0, std::sync::atomic::Ordering::SeqCst);
            return false;
        }
        std::ptr::copy_nonoverlapping(patch.as_ptr(), code, n);
        VirtualProtect(code as *mut c_void, n, old, &mut old);
        FlushInstructionCache(GetCurrentProcess(), code as *const c_void, n);
        true
    }
}
