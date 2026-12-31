// For each small size: does free() write a mark into the block, does malloc() return with
// that mark still in a register, and does free() refuse a live block that holds it?
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#if defined(__x86_64__)
#define NR 8
static const char *rn[NR] = {"rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11"};
static void *grab(size_t n, uint64_t *r) {
  void *p;
  __asm__ volatile("movq %1, %%rdi\n\tmovq %2, %%rbx\n\tcallq _malloc\n\t"
                   "movq %%rcx,(%%rbx)\n\tmovq %%rdx,8(%%rbx)\n\tmovq %%rsi,16(%%rbx)\n\tmovq %%rdi,24(%%rbx)\n\t"
                   "movq %%r8,32(%%rbx)\n\tmovq %%r9,40(%%rbx)\n\tmovq %%r10,48(%%rbx)\n\tmovq %%r11,56(%%rbx)"
                   : "=a"(p) : "r"(n), "r"(r)
                   : "rbx", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "memory", "cc");
  return p;
}
#elif defined(__arm64__)
#define NR 17
static const char *rn[NR] = {"x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17"};
static void *grab(size_t n, uint64_t *r) {
  register void *x0 __asm__("x0") = (void *)n;
  register uint64_t *x19 __asm__("x19") = r;
  __asm__ volatile("bl _malloc\n\tstp x1, x2, [x19]\n\tstp x3, x4, [x19, #16]\n\tstp x5, x6, [x19, #32]\n\t"
                   "stp x7, x8, [x19, #48]\n\tstp x9, x10, [x19, #64]\n\tstp x11, x12, [x19, #80]\n\t"
                   "stp x13, x14, [x19, #96]\n\tstp x15, x16, [x19, #112]\n\tstr x17, [x19, #128]"
                   : "+r"(x0) : "r"(x19)
                   : "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", "x30",
                     "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25",
                     "v26", "v27", "v28", "v29", "v30", "v31", "memory", "cc");
  return x0;
}
#endif
int main(int c, char **v) {
  size_t only = c > 1 ? (size_t)atoi(v[1]) : 0;
  static void *w[20000];
  for (size_t n = 16; n <= 256; n += 16) {
    if (only && n != only) continue;
    for (int i = 0; i < 20000; i++) w[i] = malloc(n);  // the small-block zone takes over after many of one size
    for (int i = 0; i < 20000; i += 2) free(w[i]);
    int hits[NR] = {0}, reused = 0, cleared = 0, marked = 0;
    for (int t = 0; t < 200; t++) {
      void *k[8]; uint64_t m[8], r[NR];
      for (int j = 0; j < 8; j++) { k[j] = malloc(n); memset(k[j], 0x11, n); }
      for (int j = 0; j < 8; j++) free(k[j]);
      for (int j = 0; j < 8; j++) m[j] = *(volatile uint64_t *)k[j];  // read after free, on purpose
      void *p = grab(n, r);
      uint64_t mark = 0;
      for (int j = 0; j < 8; j++) {
        if (k[j] != p) continue;
        reused++;
        cleared += *(volatile uint64_t *)p == 0;
        if (!m[j] || m[j] == 0x1111111111111111ull) continue;
        marked++; mark = m[j];
        for (int q = 0; q < NR; q++) hits[q] += r[q] == mark;
      }
      if (only && mark) {
        *(volatile uint64_t *)p = mark;
        printf("size %zu: freeing live block %p whose first word is its mark %llx:", n, p, (unsigned long long)mark);
        fflush(stdout); free(p); puts(" accepted"); return 0;
      }
      free(p);
    }
    if (only) { printf("size %zu: no mark seen,", n); return 0; }
    printf("size %3zu (%s): reused %d of 200, marked when freed %d, first word 0 on reuse %d, mark left in:", n,
           ((uint64_t)w[1] >> 44) == 6 ? "nano zone" : "other zone", reused, marked, cleared);
    int any = 0;
    for (int q = 0; q < NR; q++) if (hits[q]) { printf(" %s %d", rn[q], hits[q]); any = 1; }
    puts(any ? "" : " no register");
  }
  return 0;
}
