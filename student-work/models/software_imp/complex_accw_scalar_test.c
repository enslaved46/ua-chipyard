// Quick correctness test for the Version 3 packed-16 interface.
#include <stdint.h>
#include <stdio.h>

#include "complex_accw.h"

static int check16(const char *name, complex16w_t got, int16_t re, int16_t im) {
  int ok = getReal16W(got) == re && getImag16W(got) == im;
  printf("%-42s got=(%d,%d) expected=(%d,%d) %s\n", name,
         getReal16W(got), getImag16W(got), re, im,
         ok ? "OK" : "MISMATCH");
  return !ok;
}

static int check32(const char *name, complex32w_result_t got,
                   int32_t re, int32_t im) {
  int ok = getReal32W(got) == re && getImag32W(got) == im;
  printf("%-42s got=(%ld,%ld) expected=(%ld,%ld) %s\n", name,
         (long)getReal32W(got), (long)getImag32W(got),
         (long)re, (long)im, ok ? "OK" : "MISMATCH");
  return !ok;
}

static int check64(const char *name, int64_t got, int64_t expected) {
  int ok = got == expected;
  printf("%-42s got=%ld expected=%ld %s\n", name,
         (long)got, (long)expected, ok ? "OK" : "MISMATCH");
  return !ok;
}

int main(void) {
  int bad = 0;

  complex16w_t neg = makeComplex16W(-32768, -1);
  bad += check16("pack/sign extension", neg, -32768, -1);

  bad += check16("AADD ordinary", cAddAccW(makeComplex16W(50, -500),
                                            makeComplex16W(50, -500)),
                 100, -1000);
  bad += check16("AADD positive wrap", cAddAccW(makeComplex16W(32767, 32767),
                                                 makeComplex16W(1, 1)),
                 -32768, -32768);
  bad += check16("AADD negative wrap", cAddAccW(makeComplex16W(-32768, -32768),
                                                 makeComplex16W(-1, -1)),
                 32767, 32767);

  bad += check32("ACMUL ordinary", cMulAccW(makeComplex16W(50, 50),
                                             makeComplex16W(50, 50)),
                 0, 5000);
  bad += check32("ACMUL signed quadrants", cMulAccW(makeComplex16W(-100, -500),
                                                     makeComplex16W(-100, -500)),
                 -240000, 100000);
  bad += check32("ACMUL 33-to-32 wrap", cMulAccW(makeComplex16W(-32768, -32768),
                                                  makeComplex16W(-32768, -32768)),
                 0, (int32_t)0x80000000u);

  cAccWriteW(0, 0);
  cAccWriteW(1, 0);
  cMacAccW(makeComplex16W(1, 2), makeComplex16W(5, 6));
  cMacAccW(makeComplex16W(3, 4), makeComplex16W(7, 8));
  bad += check64("ACMAC small real", cAccReadW(0), -18);
  bad += check64("ACMAC small imaginary", cAccReadW(1), 68);

  cAccWriteW(0, 0);
  cAccWriteW(1, 0);
  cMacAccW(makeComplex16W(-32768, -32768),
           makeComplex16W(-32768, -32768));
  bad += check64("ACMAC retains 33-bit real", cAccReadW(0), 0);
  bad += check64("ACMAC retains 33-bit imaginary", cAccReadW(1), 2147483648LL);

  cAccWriteW(2, 5000000000LL);
  bad += check64("ACWR/ACRD preserve signed 64 bits", cAccReadW(2), 5000000000LL);

  printf("scalarW test: %d mismatches\n", bad);
  return bad != 0;
}
