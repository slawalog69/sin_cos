//###########################################################################
//
// FILE:   Example_2806xCpuTimer.c
//
// TITLE:  Cpu Timer Example
//
//! \addtogroup f2806x_example_list
//! <h1>Cpu Timer (cpu_timer)</h1>
//!
//! This example configures CPU Timer2, and increments
//! a counter each time the timer asserts an interrupt.
//!
//! \b Watch \b Variables \n 
//! - CpuTimer2.InterruptCount
//
//########################################################################### 
// $
//###########################################################################

//
// Included Files
//
#include "DSP28x_Project.h"     // Device Headerfile and Examples Include File
#include "math.h"   
//
// Function Prototypes
//
// __interrupt void cpu_timer0_isr(void);
// __interrupt void cpu_timer1_isr(void);

#define RAD_to_DEG  57.295779513 //(360.0 / FOC_TWO_PI)
#define FOC_PI 3.1415926535898f

__interrupt void cpu_timer2_isr(void);
static struct CPUTIMER_VARS CpuTim2;
void mInitCpuTim(struct CPUTIMER_VARS *Timer, float Freq, float Period);

extern void incPhase(); 
extern void get_SinCos(float *sin, float *cos);
extern void InitSinLUT(void) ;
float angle_rad, Angl_deg;
float l_sin;
float l_cos;
//
// Main
//
void main(void)
{
    //
    // Step 1. Initialize System Control:
    // PLL, WatchDog, enable Peripheral Clocks
    // This example function is found in the F2806x_SysCtrl.c file.
    //
    InitSysCtrl();

    //
    // Step 2. Initalize GPIO:
    // This example function is found in the F2806x_Gpio.c file and
    // illustrates how to set the GPIO to it's default state.
    //
    // InitGpio();  // Skipped for this example
    //
    // Step 3. Clear all interrupts and initialize PIE vector table:
    // Disable CPU interrupts
    //
    DINT;
    InitSinLUT( ) ;
    //
    EALLOW;
    GpioCtrlRegs.GPBMUX1.bit.GPIO42 = 0;  // 0=GPIO
    GpioCtrlRegs.GPBDIR.bit.GPIO42 = 1;	  // 1=OUTput,  0=INput 
    GpioDataRegs.GPBCLEAR.bit.GPIO42 = 1; // uncomment if --> Set Low initially

    EDIS;
    //
    // Initialize the PIE control registers to their default state.
    // The default state is all PIE interrupts disabled and flags are cleared.
    // This function is found in the F2806x_PieCtrl.c file.
    //
    InitPieCtrl();

    //
    // Disable CPU interrupts and clear all CPU interrupt flags:
    //
    IER = 0x0000;
    IFR = 0x0000;

    //
    // Initialize the PIE vector table with pointers to the shell Interrupt
    // Service Routines (ISR).
    // This will populate the entire table, even if the interrupt
    // is not used in this example.  This is useful for debug purposes.
    // The shell ISR routines are found in F2806x_DefaultIsr.c.
    // This function is found in F2806x_PieVect.c.
    //
    InitPieVectTable();

    //
    // Interrupts that are used in this example are re-mapped to
    // ISR functions found within this file.
    //
    EALLOW;  // This is needed to write to EALLOW protected registers
    // PieVectTable.TINT0 = &cpu_timer0_isr;
    // PieVectTable.TINT1 = &cpu_timer1_isr;
    PieVectTable.TINT2 = &cpu_timer2_isr;
    EDIS;    // This is needed to disable write to EALLOW protected registers

    //
    // Step 4. Initialize the Device Peripheral. This function can be
    //         found in F2806x_CpuTimers.c
    //
    // InitCpuTimers();   // For this example, only initialize the Cpu Timers

    //
    // Configure CPU-Timer 0, 1, and 2 to interrupt every second:
    // 80MHz CPU Freq, 1 second Period (in uSeconds)
    //
    // ConfigCpuTimer(&CpuTimer0, 90, 1000);
    // ConfigCpuTimer(&CpuTimer1, 90, 5000);
    // ConfigCpuTimer(&CpuTimer2, 90, 2000);
    CpuTim2.RegsAddr =  &CpuTimer2Regs;
     mInitCpuTim(&CpuTim2 , 90, 1000); 

    //
    // To ensure precise timing, use write-only instructions to write to the 
    // entire register. Therefore, if any of the configuration bits are changed
    // in ConfigCpuTimer and InitCpuTimers (in F2806x_CpuTimers.h), the below 
    // settings must also be updated.
    //
    // 
    //
    // Use write-only instruction to set TSS bit = 0
    //
    // CpuTimer0Regs.TCR.all = 0x4000;
    // 
    //
    // Use write-only instruction to set TSS bit = 0
    //
    // CpuTimer1Regs.TCR.all = 0x4000;
// 
    //
    // Use write-only instruction to set TSS bit = 0
    //
    // CpuTimer2Regs.TCR.all = 0x4000;

     // 7. Запустить таймер
//     CpuTimer2Regs.TCR.bit.TSS = 0;
//     //
//     // Step 5. User specific code, enable interrupts
//     //
// // 
//     //
//     // Enable CPU int1 which is connected to CPU-Timer 0, CPU int13
//     // which is connected to CPU-Timer 1, and CPU int 14, which is connected
//     // to CPU-Timer 2
//     //
//     // IER |= M_INT1;
//     // IER |= M_INT13;
//     IER |= M_INT14;
// 
    //
    // Enable TINT0 in the PIE: Group 1 interrupt 7
    //
    // PieCtrlRegs.PIEIER1.bit.INTx7 = 1; 
// 
    //
    // Enable global Interrupts and higher priority real-time debug events:
    //
    EINT;   // Enable Global interrupt INTM
    ERTM;   // Enable Global realtime interrupt DBGM
// 
    //
    // Step 6. IDLE loop. Just sit and loop forever (optional)
    //
    while (1) {
      get_SinCos(&l_sin, &l_cos);
     angle_rad  = atan2f(l_sin , l_cos );  
// if(angle_rad<0.0)
// angle_rad  =tangle_rad + FOC_PI;
    Angl_deg = angle_rad * RAD_to_DEG;
Angl_deg = Angl_deg<0.0?Angl_deg+360.0:Angl_deg;
    if(angle_rad < 0.05)
      angle_rad =0.0; 
    }
}

//
// cpu_timer0_isr - 
//
// __interrupt void
// cpu_timer0_isr(void)
// {
//     EALLOW;
//     CpuTimer0.InterruptCount++;

//     //
//     // Acknowledge this interrupt to receive more interrupts from group 1
//     //
//     PieCtrlRegs.PIEACK.all = PIEACK_GROUP1;
//     EDIS;
// }

// //
// // cpu_timer1_isr - 
// //
// __interrupt void
// cpu_timer1_isr(void)
// {
//     EALLOW;
//     CpuTimer1.InterruptCount++;
   
//     //
//     // The CPU acknowledges the interrupt
//     //
//     EDIS;
// }

//
// cpu_timer2_isr - 
//

__interrupt void cpu_timer2_isr(void) {
  CpuTimer2.InterruptCount++;
  GpioDataRegs.GPBTOGGLE.bit.GPIO42 = 1; 
  incPhase(); 
}
//=================================



void mInitCpuTim(struct CPUTIMER_VARS *Timer, float Freq, float Period)
{

	Uint32 	PeriodInClocks;
    //
	// Initialize timer period
    //
	Timer->CPUFreqInMHz = Freq;
	Timer->PeriodInUSec = Period;
	PeriodInClocks = (Uint32) (Freq * Period);

    // 2. Остановить таймер перед настройкой
    Timer->RegsAddr->TCR.bit.TSS = 1;
    // Counter decrements PRD+1 times each period 
    Timer->RegsAddr->PRD.all = PeriodInClocks - 1;

    // 3. Период и коэффициент деления
    //    Счёт идёт от PRD вниз до 0, затем прерывание
    Timer->RegsAddr->TPRH.all = 0;      // старшая половина предделителя
    Timer->RegsAddr->TPR.all  = 0;        // младшая половина предделителя
  

    // 1 = Stop timer, 0 = Start/Restart Timer
    //    
    Timer->RegsAddr->TCR.bit.TSS = 1;
    // 4. Перезагрузить счётчик значением периода
    Timer->RegsAddr->TCR.bit.TRB = 1;
	Timer->RegsAddr->TCR.bit.SOFT = 0;
	Timer->RegsAddr->TCR.bit.FREE = 0;     // Timer Free Run Disabled

    // 5. Разрешить прерывание таймера
    Timer->RegsAddr->TCR.bit.TIE = 1;

    // 6. Разрешить CPU-линию INT14 (PIE для TINT2 не нужен!)
    IER |= M_INT14;

    // 7. Запустить таймер
    Timer->RegsAddr->TCR.bit.TSS = 0;
}
//
// End of File
//

