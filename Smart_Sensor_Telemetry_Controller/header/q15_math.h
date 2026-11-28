#ifndef Q15_MATH_H
#define Q15_MATH_H
#include <stdint.h>

#define NUM_CONVERT 32768.0f
#define Q15_MAX 32767
#define Q15_MIN -32768

int16_t Q15_Mult(int16_t a, int16_t b);

int16_t Float_to_Q15(float float_in);

float Q15_to_Float(int16_t q15_in);

#endif
