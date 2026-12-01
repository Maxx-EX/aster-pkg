// Aster Rust 模板：no_std 最小窗口应用
// 编译：./build.sh rust main.rs demo
#![no_std]
#![no_main]

use core::panic::PanicInfo;

const SYS_WIN_CREATE: u64 = 1070;
const SYS_WIN_MAP: u64 = 1071;
const SYS_WIN_PRESENT: u64 = 1072;
const SYS_WIN_POLL: u64 = 1073;
const SYS_WIN_CLOSE: u64 = 1074;
const SYS_WIN_TEXT: u64 = 1075;
const SYS_WIN_TEXT_CLEAR: u64 = 1076;
const SYS_SLEEP: u64 = 64;

#[inline(always)]
unsafe fn sys3(n: u64, a: u64, b: u64, c: u64) -> i64 {
    let ret: i64;
    core::arch::asm!("svc 0", in("x8") n, inout("x0") a => ret, in("x1") b, in("x2") c, lateout("x8") _);
    ret
}

#[inline(always)]
unsafe fn sys1(n: u64, a: u64) -> i64 {
    sys3(n, a, 0, 0)
}

#[panic_handler]
fn panic(_: &PanicInfo) -> ! {
    loop {}
}

#[no_mangle]
pub extern "C" fn main() -> i32 {
    const W: u64 = 240;
    const H: u64 = 150;
    unsafe {
        let win = sys3(SYS_WIN_CREATE, b"Aster Rust\0".as_ptr() as u64, W, H);
        if win < 0 { return 1 }
        let addr = sys3(SYS_WIN_MAP, 0, 0, 0);
        if addr <= 0 { sys1(SYS_WIN_CLOSE, 0); return 1 }
        let fb = addr as *mut u32;
        for y in 0..H as usize {
            for x in 0..W as usize {
                let g = (x * 20 / W as usize) as u32;
                *fb.add(y * W as usize + x) = 0x0019_2233 | (g << 8);
            }
        }
        sys1(SYS_WIN_TEXT_CLEAR, 0);
        sys3(SYS_WIN_TEXT, 16, 20, b"Aster Rust \xE6\xA8\xA1\xE6\x9D\xBF\0".as_ptr() as u64);
        sys3(SYS_WIN_TEXT, 16, 44, b"no_std svc0 q \xE9\x80\x9B\xE7\xA8\x8B\xEF\xBC\x9Aq\0".as_ptr() as u64);
        sys3(SYS_WIN_PRESENT, 0, 0, 0);
        let mut ev = [0i64; 3];
        loop {
            let r = sys3(SYS_WIN_POLL, ev.as_mut_ptr() as u64, 0, 0);
            if r == 3 { break }
            if r == 1 && ev[0] == 1 && (ev[1] == b'q' as i64 || ev[1] == 27) { break }
            let _ = sys1(SYS_SLEEP, 10);
        }
        sys1(SYS_WIN_CLOSE, 0);
    }
    0
}
