// complex_dot_swW_test.c -- software baseline for Version 3 packed-16 inputs
//
// sum = z1[0]*z2[0] + z1[1]*z2[1] + ... with two int64 running totals (real and imaginary),
// so the software answer is exact too. No accelerator.
// SCALE multiplies every input. Leave it at 1 for the normal run (matches the earlier tests).
// Set it to 1000 to make the true sum bigger than 32 bits.
#include <stdio.h>

#if defined(__riscv)
   #include <riscv-pk/encoding.h>
   #include "../../metrics.h"
#endif

#include <stdint.h>
#include "complex_accw.h"
#include "matched_complex_vectors16.h"

#ifndef MAX_VECT
#define MAX_VECT 5000
#endif

int main(void) {
  static complex16w_t z1[MAX_VECT];
  static complex16w_t z2[MAX_VECT];

  for (int i = 0; i < MAX_VECT; i++)
    matchedComplexPair16((size_t)i, &z1[i], &z2[i]);
#if defined(__riscv)
  hpm_setup();
#endif

  printf("########################################################################\n");
  printf("Software: exact dot product with 64-bit totals (version 3 baseline)     \n");
  printf("########################################################################\n");

  int64_t sumRe = 0;
  int64_t sumIm = 0;

#if defined(__riscv)
  BENCH_BEGIN();
  for (int i = 0; i < MAX_VECT; i++) {
    int64_t a = getReal16W(z1[i]);
    int64_t b = getImag16W(z1[i]);
    int64_t c = getReal16W(z2[i]);
    int64_t d = getImag16W(z2[i]);
    sumRe += a * c - b * d;
    sumIm += a * d + b * c;
  }
  BENCH_END("sw_dotW");
#else
  for (int i = 0; i < MAX_VECT; i++) {
    int64_t a = getReal16W(z1[i]);
    int64_t b = getImag16W(z1[i]);
    int64_t c = getReal16W(z2[i]);
    int64_t d = getImag16W(z2[i]);
    sumRe += a * c - b * d;
    sumIm += a * d + b * c;
  }
#endif

  printf("dot re=%ld im=%ld\n", (long)sumRe, (long)sumIm);
  return 0;
}
