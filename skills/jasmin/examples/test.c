/* Host test for the examples. Build (Thumb Linux user mode):
 *   for f in sum cmov add256; do jasminc -arch arm-m4 -o $f.s $f.jazz; done
 *   arm-linux-gnueabihf-gcc -mthumb -static test.c sum.s cmov.s add256.s -o test
 *   qemu-arm ./test
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
uint32_t sum_words(const uint32_t *p, uint32_t n);
void cmov8(uint32_t r[8], const uint32_t a[8], uint32_t b);
uint32_t add256(uint32_t r[8], const uint32_t a[8], const uint32_t b[8]);

int main(void) {
    int bad = 0;
    srand(1);
    for (int t = 0; t < 1000; t++) {
        uint32_t v[32], a[8], b[8], r[8], s = 0;
        for (int i = 0; i < 32; i++) { v[i] = rand() ^ (rand() << 16); s += v[i]; }
        if (sum_words(v, 32) != s) bad++;
        for (int i = 0; i < 8; i++) { a[i] = rand() ^ (rand() << 16); b[i] = rand() ^ (rand() << 16); r[i] = b[i]; }
        cmov8(r, a, 0); for (int i = 0; i < 8; i++) if (r[i] != b[i]) bad++;
        cmov8(r, a, 1); for (int i = 0; i < 8; i++) if (r[i] != a[i]) bad++;
        if (t == 0) for (int i = 0; i < 8; i++) a[i] = b[i] = 0xffffffff;  /* carry edge case */
        uint64_t c = 0; uint32_t e[8];
        for (int i = 0; i < 8; i++) { c += (uint64_t)a[i] + b[i]; e[i] = (uint32_t)c; c >>= 32; }
        if (add256(r, a, b) != (uint32_t)c) bad++;
        for (int i = 0; i < 8; i++) if (r[i] != e[i]) bad++;
    }
    printf(bad ? "FAIL (%d)\n" : "PASS\n", bad);
    return bad != 0;
}
