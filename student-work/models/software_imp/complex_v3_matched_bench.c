// Matched Version 3 benchmark: packed signed-16 inputs, wrapped scalar results.
#include <stdint.h>
#include <stdio.h>

#if defined(__riscv)
#include <riscv-pk/encoding.h>
#include "../../metrics.h"
#endif

#include "complex_accw.h"
#include "matched_complex_vectors16.h"

#ifndef VEC_N
#define VEC_N 50
#endif

#if (defined(V3_OP_ADD) + defined(V3_OP_MUL) + defined(V3_OP_MAC)) != 1
#error "Define exactly one of V3_OP_ADD, V3_OP_MUL, or V3_OP_MAC"
#endif

#if defined(V3_OP_ADD)
#define OP_NAME "add"
#define PHASE_SW "v3_add_sw"
#define PHASE_HW "v3_add_hw"
#elif defined(V3_OP_MUL)
#define OP_NAME "mul"
#define PHASE_SW "v3_mul_sw"
#define PHASE_HW "v3_mul_hw"
#else
#define OP_NAME "mac"
#define PHASE_SW "v3_mac_sw"
#define PHASE_HW "v3_mac_hw"
#endif

#if defined(V3_USE_ROCC)
#define MODE_NAME "hw"
#define PHASE_NAME PHASE_HW
#else
#define MODE_NAME "sw"
#define PHASE_NAME PHASE_SW
#endif

#define NOINLINE __attribute__((noinline))

volatile uint64_t sink;

static complex16w_t input_a[VEC_N];
static complex16w_t input_b[VEC_N];

#if defined(V3_OP_ADD)
static complex16w_t calculated[VEC_N];
static complex16w_t expected[VEC_N];
#elif defined(V3_OP_MUL)
static complex32w_result_t calculated[VEC_N];
static complex32w_result_t expected[VEC_N];
#endif

static void initialize_inputs(void) {
  for (int i = 0; i < VEC_N; ++i)
    matchedComplexPair16((size_t)i, &input_a[i], &input_b[i]);
}

#if defined(V3_OP_ADD)
static void initialize_expected(void) {
  for (int i = 0; i < VEC_N; ++i)
    expected[i] = cAddWrap16W(input_a[i], input_b[i]);
}

static NOINLINE void run_kernel(void) {
  for (int i = 0; i < VEC_N; ++i) {
#if defined(V3_USE_ROCC)
    calculated[i] = cAddAccW(input_a[i], input_b[i]);
#else
    calculated[i] = cAddWrap16W(input_a[i], input_b[i]);
#endif
  }
  sink = calculated[VEC_N - 1].packed32;
}

static int validate(void) {
  int mismatches = 0;
  for (int i = 0; i < VEC_N; ++i)
    mismatches += calculated[i].packed32 != expected[i].packed32;
  return mismatches;
}
#elif defined(V3_OP_MUL)
static void initialize_expected(void) {
  for (int i = 0; i < VEC_N; ++i)
    expected[i] = cMulWrap32W(input_a[i], input_b[i]);
}

static NOINLINE void run_kernel(void) {
  for (int i = 0; i < VEC_N; ++i) {
#if defined(V3_USE_ROCC)
    calculated[i] = cMulAccW(input_a[i], input_b[i]);
#else
    calculated[i] = cMulWrap32W(input_a[i], input_b[i]);
#endif
  }
  sink = calculated[VEC_N - 1].packed64;
}

static int validate(void) {
  int mismatches = 0;
  for (int i = 0; i < VEC_N; ++i)
    mismatches += calculated[i].packed64 != expected[i].packed64;
  return mismatches;
}
#else
static int64_t calculated_re;
static int64_t calculated_im;
static int64_t expected_re;
static int64_t expected_im;

static void initialize_expected(void) {
  expected_re = 0;
  expected_im = 0;
  for (int i = 0; i < VEC_N; ++i) {
    int64_t a = getReal16W(input_a[i]);
    int64_t b = getImag16W(input_a[i]);
    int64_t c = getReal16W(input_b[i]);
    int64_t d = getImag16W(input_b[i]);
    expected_re += a * c - b * d;
    expected_im += a * d + b * c;
  }
}

static NOINLINE void run_kernel(void) {
#if defined(V3_USE_ROCC)
  // Clear, N ACMAC commands, and both final reads are all inside the timed region.
  cAccWriteW(0, 0);
  cAccWriteW(1, 0);
  for (int i = 0; i < VEC_N; ++i)
    cMacAccW(input_a[i], input_b[i]);
  calculated_re = cAccReadW(0);
  calculated_im = cAccReadW(1);
#else
  calculated_re = 0;
  calculated_im = 0;
  for (int i = 0; i < VEC_N; ++i) {
    int64_t a = getReal16W(input_a[i]);
    int64_t b = getImag16W(input_a[i]);
    int64_t c = getReal16W(input_b[i]);
    int64_t d = getImag16W(input_b[i]);
    calculated_re += a * c - b * d;
    calculated_im += a * d + b * c;
  }
#endif
  sink = (uint64_t)calculated_re ^ (uint64_t)calculated_im;
}

static int validate(void) {
  return calculated_re != expected_re || calculated_im != expected_im;
}
#endif

int main(void) {
  initialize_inputs();
  initialize_expected();

#if defined(__riscv)
  hpm_setup();
  asm volatile("" ::: "memory");
  BENCH_BEGIN();
  run_kernel();
  BENCH_END(PHASE_NAME);
#else
  run_kernel();
#endif

  int mismatches = validate();
  printf("SPEC version=3 input=packed_s16x2 add=wrap16 mul=wrap32 mac=acc64\n");
  printf("RESULT version=3 op=%s mode=%s n=%d mismatches=%d\n",
         OP_NAME, MODE_NAME, VEC_N, mismatches);
#if defined(V3_OP_MAC)
  printf("MAC_RESULT re=%ld im=%ld expected_re=%ld expected_im=%ld "
         "timed_scope=clear+loop+reads\n",
         (long)calculated_re, (long)calculated_im,
         (long)expected_re, (long)expected_im);
#endif
  return mismatches != 0;
}
