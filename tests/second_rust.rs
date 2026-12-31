//! Another Rust static library, for linking next to loro-c on macOS. `own_allocator` gives it
//! a #[global_allocator], as a library using mimalloc or jemalloc has.

#[cfg(own_allocator)]
#[global_allocator]
static ALLOCATOR: std::alloc::System = std::alloc::System;

/// The number of digits in 0, 1, … n-1, counted by way of the heap.
#[no_mangle]
pub extern "C" fn second_rust_digits(n: usize) -> usize {
    let numbers: Vec<String> = (0..n).map(|i| i.to_string()).collect();
    numbers.concat().len()
}
