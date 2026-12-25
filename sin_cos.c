

#include "F2806x_Device.h" // Headerfile Include File

#include <math.h>
#include <stdint.h>

#define FOC_PI 3.14159265358979323846f
#define FOC_TWO_PI 6.28318530717958647692f
#define FOC_SQRT3 1.73205080756887729353f
#define FOC_INV_SQRT3 0.57735026918962576451f

#define LUT_SIZE 256
#define LUT_SHIFT (32 - 8) // 32 бита акк. -> 8 бит индекса
#define AMP 340.0f        // амплитуда по вкусу

Uint32 step;
Uint16 rpm = 50 * 60;

static float sin_lut[LUT_SIZE];

volatile float sin_out, cos_out; // результаты, видимые вне ISR
// step = (RPM/60)) * Ts * 2^32
//        = f * 0.001s * 4294967296
volatile Uint32 freq_step = 214748365UL; // шаг для 50 Гц, можно менять на лету

static Uint32 phase_acc = 0;

void InitSinLUT(void) {
  Uint16 i;
  for (i = 0; i < LUT_SIZE; ++i) {
    sin_lut[i] = sinf(FOC_TWO_PI * (float)i / LUT_SIZE);
  }
}

void get_SinCos(float *sin, float *cos) {

  Uint16 idx = (Uint16)(phase_acc >> LUT_SHIFT); // 0..255
  sin_out = /*AMP * */ sin_lut[idx];
  cos_out = sin_lut[(idx + LUT_SIZE / 4) & (LUT_SIZE - 1)];

  *sin = sin_out;
  *cos = cos_out;
}

void incPhase() { phase_acc += freq_step; }
