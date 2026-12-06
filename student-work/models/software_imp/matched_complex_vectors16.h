// Authoritative deterministic inputs for the matched Version 3/Version 4 study.
// Both designs should consume these exact packed signed-16 component pairs.
#ifndef MATCHED_COMPLEX_VECTORS16_H
#define MATCHED_COMPLEX_VECTORS16_H

#include <stddef.h>
#include <stdint.h>

#include "complex_accw.h"

typedef struct {
  int16_t ar;
  int16_t ai;
  int16_t br;
  int16_t bi;
} matched_pair16_t;

static const matched_pair16_t matched_pattern16[] = {
  {      0,      0,      0,      0 },
  {      1,      2,      3,      4 },
  {     -1,     -2,     -3,     -4 },
  {  32767,  32767,      1,      1 },
  { -32768, -32768,     -1,     -1 },
  { -32768, -32768, -32768, -32768 },
  {  32767, -32768, -32768,  32767 },
  {  12345, -23456, -30000,  20000 },
  {   -500,    500,   -500,    500 },
  {   -100,   -500,   -100,   -500 },
  {  30000,  30000,  30000, -30000 },
  { -30000,  30000,  30000,  30000 },
  {  32767,      0,  32767,      0 },
  {      0, -32768,      0, -32768 },
  {      7,    -11,     13,     17 },
  {  -2048,   4096,   8192, -16384 }
};

#define MATCHED_PATTERN16_COUNT \
  (sizeof(matched_pattern16) / sizeof(matched_pattern16[0]))

static inline void matchedComplexPair16(size_t index,
                                        complex16w_t *a,
                                        complex16w_t *b) {
  const matched_pair16_t *p =
      &matched_pattern16[index % MATCHED_PATTERN16_COUNT];
  *a = makeComplex16W(p->ar, p->ai);
  *b = makeComplex16W(p->br, p->bi);
}

#endif
