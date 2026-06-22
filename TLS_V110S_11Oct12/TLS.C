/*
|=========================================================================
|
|  TLS.C  - Target Locating System JBOX Interface
|
|  This is the main application program which runs on the TLS MCU on the
|  JBOX interace.
|
|  This processor has only one simple task:
|    Stretch on-time of TLS FIRE signal to ensure operator can see short 
|    exposure periods.
|
|    ROTSW selects the minimum ON time:
|      0 = No Stretching
|      1 = 200msec
|      2 = 300msec
|      3 = 400msec
|      4 = 500msec
|      5 = 600msec
|      6 = 700msec
|      7 = 800msec
|      8 = 900msec
|      9 = 1000msec
|  Notes:
|    1. For On periods > minimum, the on-time is not affected
|    2. If On period < minimum, then the output will be on for minimum.
|    
|
|
|  The Silabs C8051F500 processor is used, with these important features:
|    8051 compatible architecture
|    25mips (50mips if PLL is used)
|    64K on-chip Flash code memory
|      In-system programming of flash supports use for data storage
|    256 bytes on-chip DATA RAM
|    4K bytes on-chip XDATA RAM
|    1 UART, support 250KBPS+
|    32 channel 12-bit 200KSPS ADC
|    32 I/O (48-pin package)
|    2.5V core with internal voltage regulator
|    5.0V I/O (VIO=5.0)
|    On-chip 24.0mhz 0.5% oscillator
|    On-chip reset and supply voltage monitor
|    4 on-chip timers
|    Many other features, not used on this design
|
|  MCU Resource Utilization:
|    SYSCLK = 24.0Mhz internal Oscx1 (PLL disabled)
|    UART0 = RS485 ELCC Comm
|    SPI = not used
|    I2C = not used
|    CAN = not used (except on special Simulator Version)
|    LIN = not used
|    Timer0 = 1.0 msec periodic interrupt
|    Timer1 = UART0 baudclk (RS-485)
|    Timer2 = not used
|    Timer3 = not used
|    PCA0-PCA5 = not used
|    SYSCLK output = not used
|    CP0/CP1 = not used
|    REG0 = 5.0V input, VDD=2.6V
|    Analog Input:
|         P3.3: 24V monitor
|    Simple I/O Pins:
|         DIPSW (4)
|         LEDS (2)
|         RS485 Tranceiver RX/TX Enable (2)
|         Device I/O (12)
|    Interrupts:
|         1, TIMER0: 1msec periodic (Low Priority)
|         4, UART0:  RS485 Comm (Low Priority)
|        16, CAN0:   CAN  Comm (High Priority)
|    Register Banks:
|         0, Main + all interrupts
|         1, not used (data values)
|         2, not used (data values)
|         3, not used (data values)
|
|  Routines in this module:
|   MAIN() - main loop task
|   INIT() - system initialization
|   TIMER0_ISR()  -  Timer 0 interrupt service routine
|   DELAY() -  delay 10msec x N
|
|
|  Tools:  Keil C51 compiler
|
|  Created:  7/07/2010 S. Taylor
|
|
|=========================================================================
*/

#include "compiler_defs.h"    // Compiler macros
#include "C8051F500_defs.h"   // Register Defines


#define TLS_C           // We are inside LIN.C
#include "tls.h"     // global defines
#undef TLS_C




/*
|----------------------------------------------------
|   MAIN() - main loop task
|----------------------------------------------------
*/
void main (void)
{
    WORD xdata led_timer = 0;
    BYTE xdata rotsw_cnt = 0;
    BYTE xdata old_rotsw = 0;
    BYTE btemp;

    WORD xdata fire_timer = 0;
    BYTE xdata fire_state = 0; 

    BYTE xdata fire_on = 0;     // debounced FIRE input (1=Beam On)
    BYTE xdata old_fire_on = 0;  // undebounced input
    BYTE xdata fire_db_cnt = 0;  // debounce counter (msec)

#define  FIRE_DEBOUNCE    25    // BEAM ON input debounce timer (Msec)

    WORD xdata min_time_tbl[10] = {
        0,      // 0=No stretch
        200,    // 1=200msec
        300,    // 2=300msec
        400,    // 3=400msec
        500,    // 4=500msec
        600,    // 5=600msec
        700,    // 6=700msec
        800,    // 7=800msec
        900,    // 8=900msec
       1000     // 9=1000msec
    };

    init();

    BLINK_LED_N = 1; // Off
    STAT_LED_N = 1;  // Off


    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */


    while (1){


        // Every 1.0 Msec update tasks
        if(task_flg){
            MAIN_BLIP = 1;
            task_flg = 0;


            // Poll & debounce DIPSW
            btemp = ~P4 & 0x0F;
            if(btemp != old_rotsw){
                old_rotsw = btemp;
                rotsw_cnt = 25;     // 25msec debounce
            }
            else if(rotsw_cnt > 0){
                rotsw_cnt--;
            }
            else {
                // final debounced status
                rotsw = btemp;
            }

            // Blink Lamp
            if(fire_state == 0){
                BLINK_LED_N = 0;   // ON during INIT
                led_timer = 500;   // turn OFF right after INIT
            }
            else {   // blink
                led_timer++;
                if(led_timer > 500){
                    led_timer = 0;
                    BLINK_LED_N = !BLINK_LED_N;   // Toggle Blink Lamp
                }
            }


            // Debounce Input
            btemp = !TLS_FIRE_N;   // 1=Fire On
            if(btemp != old_fire_on){
                fire_db_cnt = FIRE_DEBOUNCE;    // 25ms
                old_fire_on = btemp;
            }        
            else if(fire_db_cnt){
                fire_db_cnt--;
            }
            else {
                // debounced input signal
                fire_on = btemp;
            }


            // Handle Pulse Stretching
            // State 0: Init Delay - wait 5sec after reset
            // State 1: Not active - wait for active input
            // State 2: Active Input - wait for Min Time
            // State 3: Wait for Input Off

            if(fire_state == 0){
                // No FIRE or PREP for 5 seconds
                fire_timer++;
                if(fire_timer > 5000){  // wait 5 seconds
                    fire_state = 1;
                    fire_timer = 0;
                }
               
            }
            else if(fire_state == 1){
                if(fire_on == 1) {  // 1 = Fire On
                    TLS_FIREO_N = 0;  // set output ON
                    fire_timer = min_time_tbl[rotsw];  // start timer
                    fire_state = 2;
                }
            }
            else if(fire_state == 2){
                if(fire_timer > 0)
                    fire_timer--;
                if(fire_timer == 0)
                    fire_state = 3;
            }
            else {  // fire_state == 3
                if(fire_on == 0) {
                    TLS_FIREO_N = 1;
                    fire_state = 1;
                }

            }
            

            if(fire_state == 0)
                // hold off PREP during INIT
                TLS_PREPO_N = 1;  // OFF
            else
                // Prep signal is not stretched nor debounced
                TLS_PREPO_N = TLS_PREP_N;

#if USE_ADC
            adc_update();
#endif
            MAIN_BLIP = 0;

        }  // end 1msec Task



   } // end while

} // end main



/*
|------------------------------------------------------------
|   INIT() - system initialization
|
|   This routine is called once immediately after wakeup to
|   initialize the processor and all required routines.
|
|   In general we want to do the minimum initialization here
|   that is needed to get up and running.  The application
|   code will handle the remaining init.
|------------------------------------------------------------
*/
void init(void){
    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */

    // disable watchdog timer
    PCA0MD &= ~0x40;     /* (0) disable watchdog timer */

    // Disable *all* interrupts
    IE = 0x00;          /* (all) EA = 0 */
    IP = 0x00;          /* (all) all low priority */
    EIE1 = 0x00;        /* (all)  disable all extended interrupts */
    EIP1 = 0x00;        /* (0, F) */
    EIE2 = 0x00;        /* (all) */
    EIP2 = 0x00;        /* (0, F) */

    //  Enable VDD Monitor
    VDM0CN = 0x80;    /* (0) VDMEN = 1 */

    //  Select Voltage Regulator
    REG0CN = 0x10;    /* Enable Regulator at 2.6V (high-required for flash prog) */

    //  Enable VDD Monitor
//    VDM0CN = 0x80;    /* VDMEN = 1, VDMLVL=0 Vrst-low=1.75V  */
    VDM0CN = 0xA0;    /* VDMEN = 1, VDMLVL=1 Vrst-high=2.3V  */

    P0MAT = 0xFF;     // (0) Match Reg not used
    P0MASK = 0x00;    // (0) No Match pins enabled
    P1MAT = 0xFF;     // (0) Match Reg not used
    P1MASK = 0x00;    // (0) No Match pins enabled
    P2MAT = 0xFF;     // (0) Match Reg not used
    P2MASK = 0x00;    // (0) No Match pins enabled
    P3MAT = 0xFF;     // (0) Match Reg not used
    P3MASK = 0x00;    // (0) No Match pins enabled

    SFRPAGE = CONFIG_PAGE;        //Port SFR's on Configuration page (0F)

    //  Configure I/O pins
    P0MDIN = 0xFE;    // (F) 0:Analog, 1:digital */
    P0MDOUT = 0xFE;   // (F) 1:push-pull outputs, 0:open-drain/inputs
    P0 = 0x01;        // 1:output high (or input), 0:output low
    P0SKIP = 0xFF;    // (F) 1:skip, 0:don't skip */
                      //              dig out hl skp
                      // P0.7 [0x80] = 1   1   0  1  Not Connected (output 0)
                      // P0.6 [0x40] = 1   1   0  1  Not Connected (output 0)
                      // P0.5 [0x20] = 1   1   0  1  Not Connected (output 0)
                      // P0.4 [0x10] = 1   1   0  1  Not Connected (output 0)
                      // P0.3 [0x08] = 1   1   0  1  Not Connected (output 0)
                      // P0.2 [0x04] = 1   1   0  1  Not Connected (output 0)
                      // P0.1 [0x02] = 1   1   0  1  P0_1 = Blip output
                      // P0.0 [0x01] = 0   0   1  1  VREF = analog output


    P1MDIN = 0xFF;    // (F) 0:Analog, 1:digital */
    P1MDOUT = 0xFF;   // (F) 1:push-pull outputs, 0:open-drain/inputs
    P1 = 0x00;        // 1:output high (or input), 0:output low
    P1SKIP = 0xFF;    // (F) 1:skip, 0:don't skip */
                      //              dig out hl skp
                      // P1.7 [0x80] = 1   1   0  1  Not Connected (output 0)
                      // P1.6 [0x40] = 1   1   0  1  Not Connected (output 0)
                      // P1.5 [0x20] = 1   1   0  1  Not Connected (output 0)
                      // P1.4 [0x10] = 1   1   0  1  Not Connected (output 0)
                      // P1.3 [0x08] = 1   1   0  1  Not Connected (output 0)
                      // P1.2 [0x04] = 1   1   0  1  Not Connected (output 0)
                      // P1.1 [0x02] = 1   1   0  1  Not Connected (output 0)
                      // P1.0 [0x01] = 1   1   0  1  Not Connected (output 0)

    P2MDIN = 0xFF;    // (F) 0:Analog, 1:digital */
    P2MDOUT = 0xCF;   // (F) 1:push-pull outputs, 0:open-drain/inputs
    P2 = 0x33;        // 1:output high (or input), 0:output low
    P2SKIP = 0xFF;    // (F) 1:skip, 0:don't skip */
                      //              dig out hl skp
                      // P2.7 [0x80] = 1   1   0  1  Not Connected (output 0)
                      // P2.6 [0x40] = 1   1   0  1  Not Connected (output 0)
                      // P2.5 [0x20] = 1   0   1  1  TLS_PREP input
                      // P2.4 [0x10] = 1   0   1  1  TLS_FIRE input
                      // P2.3 [0x08] = 1   1   0  1  Not Connected (output 0)
                      // P2.2 [0x04] = 1   1   0  1  Not Connected (output 0)
                      // P2.1 [0x02] = 1   1   1  1  TLS_PREP0 (output)
                      // P2.0 [0x01] = 1   1   1  1  TLS_FIRE0 (output)


    P3MDIN = 0xF7;    // (F) 0:Analog, 1:digital */
    P3MDOUT = 0xF7;   // (F) 1:push-pull outputs, 0:open-drain/inputs
    P3 = 0x38;        // 1:output high (or input), 0:output low
    P3SKIP = 0xFF;    // (F) 1:skip, 0:don't skip */
                      //              dig out hl skp
                      // P3.7 [0x80] = 1   1   0  1  P3_7 TP
                      // P3.6 [0x40] = 1   1   0  1  Not Connected (0)
                      // P3.5 [0x20] = 1   1   1  1  LED4_N Output
                      // P3.4 [0x10] = 1   1   1  1  LED3_N Output
                      // P3.3 [0x08] = 0   0   1  1  MON_V12 Analog Input
                      // P3.2 [0x04] = 1   1   0  1  P3_2 TP
                      // P3.1 [0x02] = 1   1   0  1  Not Connected (output 0)
                      // P3.0 [0x01] = 1   1   0  1  Not Connected (output 0)

    P4MDOUT = 0xF0;   // (F) 1:push-pull outputs, 0:open-drain/inputs
    P4 = 0x0F;        // 1:output high (or input), 0:output low
                      //              out hl
                      // P4.7 [0x80] = 1   0   P4_7 spare
                      // P4.6 [0x40] = 1   0   P4_6 spare
                      // P4.5 [0x20] = 1   0   P4_5 spare
                      // P4.4 [0x10] = 1   0   P4_4 spare
                      // P4.3 [0x08] = 0   1   ROTSW4 Input
                      // P4.2 [0x04] = 0   1   ROTSW3 Input
                      // P4.1 [0x02] = 0   1   ROTSW2 Input
                      // P4.0 [0x01] = 0   1   ROTSW1 Input

    /*
    |      XBR0.7 = CP1AE, 0=disable Async CP1
    |      XBR0.6 = CP1E, 0=disable CP1
    |      XBR0.5 = CP0AE, 0=disable Async CP0
    |      XBR0.4 = CP0E, 0=Disable CP0
    |      XBR0.3 = SMB0E, 0=Disable SMB
    |      XBR0.2 = SPIOE, 0=Disable SPI
    |      XBR0.1 = CAN0E, 0=Disable CAN
    |      XBR0.0 = URT0E, 0=Disable UART0
    */
    XBR0 = 0x00;     /* (F) enable: None */

    /*
    |      XBR1.7 = T1E, 0=disable T1
    |      XBR1.6 = T0E, 0=disable T0
    |      XBR1.5 = ECIE, 0 =disable PCA0 External counter input
    |      XBR1.4 = PCA0ME.2, 0    000=CEX0, CEX1, CEX2, CEX3, CEX4 disabled
    |      XBR1.3 = PCA0ME.1, 0
    |      XBR1.2 = PCA0ME.0, 0
    |      XBR1.1 = SYSCKE, 0=disable SYSCLK output
    |      XBR1.0 = reserved, 0
    */
    XBR1 = 0x00;     /* (F)  */


    /*
    |      XBR2.7 = WEAKPUD, 0=enable weak pullups
    |      XBR2.6 = XBARE, 1=Enable Crossbar
    |      XBR2.5 = reserved, 0
    |      XBR2.4 = reserved, 0
    |      XBR2.3 = reserved, 0
    |      XBR2.2 = reserved, 0
    |      XBR2.1 = reserved, 0
    |      XBR2.0 = LIN0E, 0 = disable LIN
    */
    XBR2 = 0x40;     /* (F) enable: crossbar, weak pullups  */


    LED3_N = 0;    // Blink LAMP ON

    /*
     |  Setup for internal oscillator for:
     |
     |   Up till now we have been running on internal 24.0Mhz/128 oscillator.
     |   We'll switch to full 24.0mhz mode
     */
    CLKSEL = 0x00;     // (F) stay with internal oscillator
    OSCICN = 0xC7;     // (F) Use Internal Osc / 1  (24.0mhz)
    OSCXCN = 0x00;     // (F) External OSC disabled
    CLKMUL = 0x00;     // (F) Clock multiplier disabled

    /*
     |  Setup Time Based Interrupt using Timer0:
     |    Timer 0 in 16-bit mode 1, runs on clk=sysclk/4
     */
    CKCON = 0x09; // (all) Timer1.clk=sysclk, timer0.clk=prescaled_clk=sysclk/4


    TMOD = 0x21;  // (all) Timer1=8-bit autoreload (mode2)
                  // Timer0=16-bit timer (mode1)
    TL0 = TH0 = 0xFF;  // (all) immediate reload
    TR0 = 1;      // TCON.4 (all) start timer 0
    ET0 = 1;      // IE.1 (all) Enable Timer 0 Interrupt


    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */

#if USE_ADC
    adc_init();
#endif
    RSTSRC = 0x02;   /* (0) Enable VDD monitor RESET source */

    EA = 1;          /* from now on, interrupts enabled */


}


/*
|-------------------------------------------------------------------------
|  TIMER0_ISR()  -  Timer 0 interrupt service routine
|
|  This routine is called every 1msec as a result of Timer0 overflow.
|    reload = 65536-[(24.0E6/4)*1e-3] = 65536-6000 = 59536
|-------------------------------------------------------------------------
*/
void Timer0_ISR (void) interrupt 1
{
    TMR_ISR_BLIP = 1;
    TR0 = 0;    /* TCON.4 (all) stop timer 0 */
    TH0 = HIGHBYTE(59536);  /* (all) 1.0msec */
    TL0 = LOWBYTE(59536);   /* (all) */
    TR0 = 1;   /* TCON.4 (all) start timer 0 */

    timer++;   /* global tick timer */

    task_flg = 1;

    TMR_ISR_BLIP = 0;
}

/*
|---------------------------------------
|   DELAY() -  delay 10msec x N
|---------------------------------------
*/
#if 0  // not currently used
void delay(int dly)
{
    int stime;

    stime = timer;
    while(timer - stime < dly){ };
}
#endif




#if USE_ADC

/*
|---------------------------------------------------------------
|  ADC_INIT()  -  initialize Analog sub-systems
|
|  ADC0 - 12-bit ADC
|  REF0 - Analog reference
|---------------------------------------------------------------
*/
void adc_init(void){

    SFRPAGE = ACTIVE_PAGE;  /* Default SFR page (0) */

    REF0CN = 0x17;   /* (0x10) use internal VREF=2.25V, enable Temp sensor */

    /* 12-bit ADC0 */
    ADC0CF = 0x20;   /* use SYSCLK/5 (2.45mhz), no repeat, gain disabled */
    ADC0CN = 0x80;   /* ADC0 enabled, No burst, manual start, right justify */
    ADC0TK = 0xFF;   /* Dual Tracking */


}

/*
|-----------------------------------------------------------------------
|   ADC0_CONVERT()  -  initiate an ADC conversion and return result
|
|   This routine will initiate a conversion using ADC0, then
|   wait for and return the 12-bit result.
|
|   These channels are available:
|     0 =
|     1 =
|     2 =
|     3 =
|     4 =
|     5 =
|     6 =
|     7 =
|     8 = On-chip Temp Sensor
|
|   Result is returned as 16-bit unsigned value, left justified.
|
|------------------------------------------------------------------
*/
WORD  adc0_convert(BYTE ch)
{
    WORD  tick;

//    BLIP_TP13 = 1;   /* blip */
    SFRPAGE = ACTIVE_PAGE;   /* 0 */

    ADC0MX = ch;    /* select MUX channel */
    AD0INT = 0;
    AD0BUSY = 1;    /* start conversion */
    tick = 0x8000;
    while(!AD0INT){
        tick--;
        if(tick == 0){
            if(adc0_fault == 0){
//                printf("\nADC0 Timeout.");
                adc0_fault = 1;
            }
            return(0);
        }
    };
    adc0_fault = 0;
//    BLIP_TP13 = 0;   /* blip */
    return(ADC0);   /* return 16-bit value */

}

/*
|-------------------------------------------------------------
|   ADC_UPDATE()  -  read & convert ADC values
|
|   Scale factors are derived such that:
|     value = (adc * scaler) / 4096
|
|   24V monitor:
|     scaler = Vref * 12v/v * 10 = 270 
|   
|   Measured time:  27uS
|-------------------------------------------------------------
*/
void adc_update(void){


    ADC_BLIP = 1;    // P2.1  TP12

        // scaling for 24V Supply
        // R1=56.2K, R2=5.11K
        // Scale such that:  (adc*scaler)>>12 = VoltsX10
        // scale = 4096 * 10v/v * (r1+r2/r1) * vref / 4095
        //       = 4096 * 10 * (5.11+56.2/5.11) * 2.25 / 4095 = 270

        v24mon_adc = adc0_convert(ADC0MX_P3_3);

        // Average 16 samples
        v24mon_accum = v24mon_accum - v24mon_ave + v24mon_adc;
        v24mon_ave = v24mon_accum >> 4;  // 16x average

        // scale to Voltsx10
        v24mon_volts = (((long)(v24mon_ave-config[CFG_V24_OFFS]) * config[CFG_V24_SCALER])+2048) >> 12;
        if(v24mon_volts > 255)
            v24mon_volts = 255;  // restrict to one BYTE for COMM link

    ADC_BLIP = 0;   // P2.1  TP12

}
#endif   // USE_ADC



/* end TLS.C */