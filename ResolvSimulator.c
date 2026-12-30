

#include "F2806x_Device.h" // Headerfile Include File

#include <math.h>
#include <stdint.h>

#define FOC_PI 3.14159265358979323846f
#define FOC_TWO_PI 6.28318530717958647692f
#define RAD_to_DEG 57.29577951308311 //(360.0 / FOC_TWO_PI)
#define FOC_SQRT3 1.73205080756887729353f
#define FOC_INV_SQRT3 0.57735026918962576451f

#define LUT_SIZE 1024
#define LUT_SHIFT (32 - 10) // 32 бита акк. -> 8 бит индекса
#define AMP 340.0f          // амплитуда по вкусу
typedef struct {
  float sin_out, cos_out;
  float angle_rad;
  float Angl_deg;
  float Angl_deg_full;

  Uint32 phase_acc;
  Uint16 idx;
} resolver;

volatile resolver Rsolv; // результаты, видимые вне ISR

static void mInitCpuTim(float Freq, float Period);
static struct CPUTIMER_VARS CpuTim2;

// step = (RPM/60)) * Ts * 2^32
//        = f * 0.001s * 4294967296
volatile Uint32 freq_step = 214748365UL; // шаг для 50 Гц, можно менять на лету
Uint16 rpm = 700;
const float periodISR = 0.001; // sec
static float k;                // = 0xFFFFFFFF * periodISR;  4294967.296
static float sin_lut[LUT_SIZE];

static void InitSinLUT(void) {
  Uint16 i;
  k = 0xFFFFFFFF * periodISR; //  4294967.296
  freq_step = (Uint32)(k * ((float)rpm / 60.0));
  for (i = 0; i < LUT_SIZE; ++i) {
    sin_lut[i] = sinf(FOC_TWO_PI * (float)i / LUT_SIZE);
  }
}

void ini_ResolverSimulanor() {
  InitSinLUT();
  Rsolv.phase_acc = 0;
  // Configure CPU-Timer 2 to interrupt every 1ms: Period (in uSeconds)
  //
  // ConfigCpuTimer(&CpuTimer0, 90, 1000);
  // ConfigCpuTimer(&CpuTimer1, 90, 5000);
  // ConfigCpuTimer(&CpuTimer2, 90, 2000);
  mInitCpuTim( 90, periodISR * 1000000); // 1000);
}

void get_SinCos() { //(float *sin, float *cos) {

  Rsolv.idx = (Uint16)(Rsolv.phase_acc >> LUT_SHIFT); // 0..1024

  Rsolv.sin_out = /*AMP * */ sin_lut[Rsolv.idx];
  Rsolv.cos_out = sin_lut[(Rsolv.idx + LUT_SIZE >> 2) & (LUT_SIZE - 1)];

  // *sin = Rsolv.sin_out;
  // *cos = Rsolv.cos_out;
}

inline void incPhase() { Rsolv.phase_acc += freq_step; }

float get_Angle_RAD() {
  // float x, y;
  get_SinCos();
  Rsolv.angle_rad = atan2f(Rsolv.sin_out, Rsolv.cos_out);
  Rsolv.Angl_deg  = Rsolv.angle_rad * RAD_to_DEG;
  Rsolv.Angl_deg_full = Rsolv.Angl_deg<0.0?Rsolv.Angl_deg+360.0:Rsolv.Angl_deg;
  return Rsolv.angle_rad;
}

//
// cpu_timer2_isr -
//
//=================================
__interrupt void cpu_timer2_isr(void) {
  CpuTimer2.InterruptCount++;
  GpioDataRegs.GPBTOGGLE.bit.GPIO42 = 1;
  incPhase();
}

static void mInitCpuTim(float Freq, float Period) {

  //
  // Interrupts that are used in this example are re-mapped to
  // ISR functions found within this file.
  //
  EALLOW; // This is needed to write to EALLOW protected registers
  // PieVectTable.TINT0 = &cpu_timer0_isr;
  // PieVectTable.TINT1 = &cpu_timer1_isr;
  PieVectTable.TINT2 = &cpu_timer2_isr;
  EDIS;

  CpuTim2.RegsAddr = &CpuTimer2Regs;

  Uint32 PeriodInClocks;
  //
  // Initialize timer period
  //
  CpuTim2.CPUFreqInMHz = Freq;
  CpuTim2.PeriodInUSec = Period;
  PeriodInClocks = (Uint32)(Freq * Period);

  // 2. Остановить таймер перед настройкой
  CpuTim2.RegsAddr->TCR.bit.TSS = 1;
  // Counter decrements PRD+1 times each period
  CpuTim2.RegsAddr->PRD.all = PeriodInClocks - 1;

  // 3. Период и коэффициент деления
  //    Счёт идёт от PRD вниз до 0, затем прерывание
  CpuTim2.RegsAddr->TPRH.all = 0; // старшая половина предделителя
  CpuTim2.RegsAddr->TPR.all = 0;  // младшая половина предделителя

  // 1 = Stop timer, 0 = Start/Restart Timer
  //
  CpuTim2.RegsAddr->TCR.bit.TSS = 1;
  // 4. Перезагрузить счётчик значением периода
  CpuTim2.RegsAddr->TCR.bit.TRB = 1;
  CpuTim2.RegsAddr->TCR.bit.SOFT = 0;
  CpuTim2.RegsAddr->TCR.bit.FREE = 0; // Timer Free Run Disabled

  // 5. Разрешить прерывание таймера
  CpuTim2.RegsAddr->TCR.bit.TIE = 1;

  // 6. Разрешить CPU-линию INT14 (PIE для TINT2 не нужен!)
  IER |= M_INT14;

  // 7. Запустить таймер
  CpuTim2.RegsAddr->TCR.bit.TSS = 0;
}
//
// End of File
//
