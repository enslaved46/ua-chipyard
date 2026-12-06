// complex_accw.h -- Version 3 packed-16 arithmetic and RoCC wrappers
//
// Input format shared with Version 4:
//   bits [31:16] = signed 16-bit real, bits [15:0] = signed 16-bit imaginary.
//
// Version 3 result policy:
//   AADD  (funct7=1): two wrapped 16-bit components in rd[31:0].
//   ACMUL (funct7=0): two wrapped 32-bit components in rd[63:0].
//   ACMAC (funct7=5): exact 33-bit product components accumulated in two
//                     signed 64-bit slots (slot 0 real, slot 1 imaginary).
//   ACWR/ACRD (funct7=2/3): write/read one complete signed 64-bit slot.
#ifndef COMPLEX_ACCW_H
#define COMPLEX_ACCW_H

#include <stdint.h>

typedef struct {
  uint32_t packed32;
} complex16w_t;

typedef struct {
  uint64_t packed64;
} complex32w_result_t;

static inline complex16w_t makeComplex16W(int16_t re, int16_t im) {
  complex16w_t z;
  z.packed32 = ((uint32_t)(uint16_t)re << 16) | (uint32_t)(uint16_t)im;
  return z;
}

static inline complex16w_t complex16WFromPacked(uint32_t packed) {
  complex16w_t z;
  z.packed32 = packed;
  return z;
}

static inline int16_t getReal16W(complex16w_t z) {
  return (int16_t)(uint16_t)(z.packed32 >> 16);
}

static inline int16_t getImag16W(complex16w_t z) {
  return (int16_t)(uint16_t)z.packed32;
}

static inline complex32w_result_t makeComplex32W(int32_t re, int32_t im) {
  complex32w_result_t z;
  z.packed64 = ((uint64_t)(uint32_t)re << 32) | (uint64_t)(uint32_t)im;
  return z;
}

static inline int32_t getReal32W(complex32w_result_t z) {
  return (int32_t)(uint32_t)(z.packed64 >> 32);
}

static inline int32_t getImag32W(complex32w_result_t z) {
  return (int32_t)(uint32_t)z.packed64;
}

// Software reference for Version 3 AADD: modulo-2^16 per component.
static inline complex16w_t cAddWrap16W(complex16w_t z1, complex16w_t z2) {
  uint16_t re = (uint16_t)((uint16_t)getReal16W(z1) +
                           (uint16_t)getReal16W(z2));
  uint16_t im = (uint16_t)((uint16_t)getImag16W(z1) +
                           (uint16_t)getImag16W(z2));
  return makeComplex16W((int16_t)re, (int16_t)im);
}

// Software reference for Version 3 ACMUL: compute exactly in 64-bit C, then
// retain the low 32 bits of each signed complex-product component.
static inline complex32w_result_t cMulWrap32W(complex16w_t z1,
                                              complex16w_t z2) {
  int64_t a = getReal16W(z1);
  int64_t b = getImag16W(z1);
  int64_t c = getReal16W(z2);
  int64_t d = getImag16W(z2);
  uint32_t re = (uint32_t)(uint64_t)(a * c - b * d);
  uint32_t im = (uint32_t)(uint64_t)(a * d + b * c);
  return makeComplex32W((int32_t)re, (int32_t)im);
}

#if !defined(__riscv)
static int64_t sw_slotsW[4] __attribute__((unused));
#endif

static inline complex32w_result_t cMulAccW(complex16w_t z1,
                                           complex16w_t z2) {
#if defined(__riscv)
  uint64_t out;
  asm volatile(".insn r 0x0b, 7, 0, %0, %1, %2"
               : "=r"(out)
               : "r"((uint64_t)z1.packed32),
                 "r"((uint64_t)z2.packed32));
  complex32w_result_t r = { out };
  return r;
#else
  return cMulWrap32W(z1, z2);
#endif
}

static inline complex16w_t cAddAccW(complex16w_t z1, complex16w_t z2) {
#if defined(__riscv)
  uint64_t out;
  asm volatile(".insn r 0x0b, 7, 1, %0, %1, %2"
               : "=r"(out)
               : "r"((uint64_t)z1.packed32),
                 "r"((uint64_t)z2.packed32));
  return complex16WFromPacked((uint32_t)out);
#else
  return cAddWrap16W(z1, z2);
#endif
}

// slot 0 += real(z1*z2), slot 1 += imag(z1*z2). Product components are
// calculated at 33-bit precision by the hardware before 64-bit accumulation.
static inline void cMacAccW(complex16w_t z1, complex16w_t z2) {
#if defined(__riscv)
  uint64_t out;
  asm volatile(".insn r 0x0b, 7, 5, %0, %1, %2"
               : "=r"(out)
               : "r"((uint64_t)z1.packed32),
                 "r"((uint64_t)z2.packed32));
  (void)out;
#else
  int64_t a = getReal16W(z1);
  int64_t b = getImag16W(z1);
  int64_t c = getReal16W(z2);
  int64_t d = getImag16W(z2);
  sw_slotsW[0] += a * c - b * d;
  sw_slotsW[1] += a * d + b * c;
#endif
}

static inline void cAccWriteW(int slot, int64_t v) {
#if defined(__riscv)
  uint64_t out;
  asm volatile(".insn r 0x0b, 7, 2, %0, %1, %2"
               : "=r"(out)
               : "r"((uint64_t)v),
                 "r"((uint64_t)slot));
  (void)out;
#else
  sw_slotsW[slot & 3] = v;
#endif
}

static inline int64_t cAccReadW(int slot) {
#if defined(__riscv)
  uint64_t out;
  asm volatile(".insn r 0x0b, 7, 3, %0, %1, %2"
               : "=r"(out)
               : "r"((uint64_t)0),
                 "r"((uint64_t)slot));
  return (int64_t)out;
#else
  return sw_slotsW[slot & 3];
#endif
}

#endif
