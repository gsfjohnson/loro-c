//! The system allocator, with a block's first word cleared before the block is
//! given back. Without it, undo aborts on macOS 12 (x86_64) since loro 1.21:
//! "pointer being freed was not allocated".
//!
//! macOS marks a freed block of up to 256 bytes in its first word (the block's
//! address XOR a per-process cookie), and `free` and `realloc` take a block that
//! holds its own mark for one already freed. macOS 12's `malloc` returns a reused
//! block with that mark still in a register, and Rust may store an undefined
//! register in the unused bytes of a value, such as the `None`s that loro's undo
//! fills a `Vec` with. The mark is then back in a block that is in use.
//!
//! cmake/PrelinkMacos.cmake keeps this allocator local to the archive. An archive straight
//! from cargo does not link next to another Rust library.

use std::alloc::{GlobalAlloc, Layout, System};

/// The largest block that macOS marks.
const MARKED_MAX: usize = 256;

struct ClearMark;

#[global_allocator]
static ALLOCATOR: ClearMark = ClearMark;

// SAFETY: every block comes from `System` and goes back to it with its own layout.
unsafe impl GlobalAlloc for ClearMark {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        System.alloc(layout)
    }

    unsafe fn alloc_zeroed(&self, layout: Layout) -> *mut u8 {
        System.alloc_zeroed(layout)
    }

    unsafe fn dealloc(&self, ptr: *mut u8, layout: Layout) {
        // A block of less than a word keeps the zeros `malloc` put past its end.
        if (size_of::<u64>()..=MARKED_MAX).contains(&layout.size()) {
            // Volatile: a plain store just before a free is optimized away.
            // macOS aligns every block to 16 bytes, whatever the layout asks.
            ptr.cast::<u64>().write_volatile(0);
        }
        System.dealloc(ptr, layout);
    }

    unsafe fn realloc(&self, ptr: *mut u8, layout: Layout, new_size: usize) -> *mut u8 {
        if layout.size() > MARKED_MAX {
            return System.realloc(ptr, layout, new_size);
        }
        // `System.realloc` would check the first word, which has to be kept.
        let new = System.alloc(Layout::from_size_align_unchecked(new_size, layout.align()));
        if !new.is_null() {
            ptr.copy_to_nonoverlapping(new, layout.size().min(new_size));
            self.dealloc(ptr, layout);
        }
        new
    }
}
