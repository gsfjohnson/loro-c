/* loro-c and another Rust static library in one program (macOS). The link is most of the test:
 * it failed with "duplicate symbol ___rust_alloc" before cmake/PrelinkMacos.cmake. */
#include <loro/loro.h>
#include <stdio.h>

size_t second_rust_digits(size_t n);

int main(void) {
    /* First, so that the linker meets the other library's symbols before loro-c's. */
    if (second_rust_digits(12) != 14) {
        fprintf(stderr, "FAIL: the other Rust library returned a wrong count\n");
        return 1;
    }
    LoroDoc *doc = loro_doc_new();
    if (!doc) {
        fprintf(stderr, "FAIL: loro_doc_new returned null\n");
        return 1;
    }
    loro_doc_free(doc);
    /* Not a hex string: loro panics, and loro-c has to catch it with its own unwind tables. */
    if (loro_fractional_index_from_string("zz", 2)) {
        fprintf(stderr, "FAIL: a bad fractional index was accepted\n");
        return 1;
    }
    return 0;
}
