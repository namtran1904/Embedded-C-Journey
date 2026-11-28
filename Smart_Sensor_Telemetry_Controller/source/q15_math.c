#include "q15_math.h"
#include <stdint.h>

int16_t Q15_Mult(int16_t a, int16_t b) {
  int32_t temp_mult = (int32_t)a * b;
  temp_mult = temp_mult >> 15;
  if (temp_mult > Q15_MAX) {
    temp_mult = Q15_MAX;
  } else if (temp_mult < Q15_MIN) {
    temp_mult = Q15_MIN;
  }
  int16_t res = temp_mult;
  return res;
}

int16_t Float_to_Q15(float float_in) {
  int16_t res;
  if (float_in >= 1.0f) {
    res = NUM_CONVERT - 1;
  } else if (float_in <= -1.0f) {
    res = -NUM_CONVERT;
  } else {
    res = float_in * NUM_CONVERT;
  }
  return res;
}

float Q15_to_Float(int16_t q15_in) {
  float res = (float)q15_in / NUM_CONVERT;
  return res;
}
