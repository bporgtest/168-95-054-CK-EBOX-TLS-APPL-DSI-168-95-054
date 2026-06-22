/*
|=============================================================
|   TLS.H   -   Defines for TLS
|
|=============================================================
*/

#define TRUE         1
#define FALSE        0


// Compile Options
#define  USE_ADC     0



// *** Common Defines **
#if !defined(BYTE_DEF)
  typedef unsigned char BYTE;
  typedef unsigned int WORD;
  typedef unsigned long;
  #define BYTE_DEF
#endif

#if !defined(min)
  #define MAX(a,b) (((a) > (b)) ? (a) : (b))
  #define MIN(a,b) (((a) < (b)) ? (a) : (b))
  #define RANGE_LMT(a, l, h) (((a) > (h)) ? (h) : (((a) < (l)) ? (l) : (a)))
  /* note: this macro allows clean BYTE to WORD conversions (without hassles with sign extension */
  #define BTOW(msb, lsb)((((msb)&0xFF)<<8) | ((lsb)&0xFF))
#endif


#if !defined(LOWBYTE)
  #define LOWBYTE(word)   ((BYTE)( (word)&0xFF) )
  #define HIGHBYTE(word)  (LOWBYTE( (word)>>8 ) )
  #define DIM(x)          (sizeof(x) / sizeof(x[0]))
#endif

//-----------------------------------------------------------------------------
// Global CONSTANTS
//-----------------------------------------------------------------------------


//
//  Flash Memory Map:
//       0xFC00-FFFF reserved for SiLabs
//       0xFA00-FBFF reserved for flash lock byte
//       0x4000-F9FF Not Used (free)
//       0x0000-3FFF Application Code
//
//  Note: No bootloader
//
//  XRAM
//       0x0000-0FFF 4K internal XRAM
//


//  *** Global Values ***
//  These values are owned by BOOT.C module and
//  are "extern" to other modules.
//
#if defined(TLS_C)
  #define  _EXTRN_            // inside CAMP.C module
#else
  #define  _EXTRN_  extern    // all other modules
#endif

_EXTRN_ bit   task_flg;
_EXTRN_ BYTE  timer;    /* 10msec tick timer  */


// Software Name String
_EXTRN_ const char code SoftwareName[]
 #if defined(TLS_C)
  = "TLS_Jbox_IF V1.1 11Oct2012"
 #endif
;



_EXTRN_ BYTE xdata rotsw;

#if USE_ADC
// 12V Supply monitor
_EXTRN_  WORD  v12mon_adc;     // most recent ADC conversion
_EXTRN_  WORD  v12mon_accum;   // average accumulator
_EXTRN_  WORD  v12mon_ave;     // averaged ADC value
_EXTRN_  WORD  v12mon_volts;   // scaled to voltsx10
_EXTRN_ bit  adc0_fault;       // 1=ADC0 fault has occurred (stuck)


// ADC Mux Selectors
#define  ADC0MX_P3_3     0x1B     // ADC Mux for P3.3 
#define  ADC0MX_P3_7     0x1F     // ADC Mux for P3.7
#define  ADC0MX_TEMP     0x30     // ADC Mux for Temp Sensor
#define  ADC0MX_VDD      0x31     // ADC Mux for VDD
#define  ADC0MX_GND      0x32     // ADC Mux for GND
#endif  // USE_ADC


//----------------------------------------------------------------------

/*  Port Usage - many unused pins tied to VIA pads noted: Vxx  */
sbit   VREF         = P0^0;   /* P0.0 VREF (analog) */
sbit   P0_1         = P0^1;   /* P0.1 TP1 via */
#define  TMR_ISR_BLIP   P0_1     /* blip each 10msec timer isr */
sbit   P0_2         = P0^2;   /* P0.2 not connected */
sbit   P0_3         = P0^3;   /* P0.3 not connected */
sbit   P0_4         = P0^4;   /* P0.4 not connected */
sbit   P0_5         = P0^5;   /* P0.5 not connected */
sbit   P0_6         = P0^6;   /* P0.6 not connected */
sbit   P0_7         = P0^7;   /* P0.7 not connected */

sbit   P1_0         = P1^0;   /* P1.0 not connected */
sbit   P1_1         = P1^1;   /* P1.1 not connected */
sbit   P1_2         = P1^2;   /* P1.2 not connected */
sbit   P1_3         = P1^3;   /* P1.3 not connected */
sbit   P1_4         = P1^4;   /* P1.4 not connected */
sbit   P1_5         = P1^5;   /* P1.5 not connected */
sbit   P1_6         = P1^6;   /* P1.6 not connected */
sbit   P1_7         = P1^7;   /* P1.7 not connected */

sbit   TLS_FIREO_N  = P2^0;   /* P2.0 FIRE Output Signal (0=On) */
sbit   TLS_PREPO_N  = P2^1;   /* P2.1 PREP Output Signal (0=on) */
sbit   P2_2         = P2^2;   /* P2.2 not connected */
sbit   P2_3         = P2^3;   /* P2.3 not connected */
sbit   TLS_FIRE_N   = P2^4;   /* P2.4 FIRE Input Signal (0=On) */
sbit   TLS_PREP_N   = P2^5;   /* P1.5 PREP input (0= On) */
sbit   P2_5         = P2^5;   /* P2.5 not connected */
sbit   P2_6         = P2^6;   /* P2.6 not connected */
sbit   P2_7         = P2^7;   /* P2.7 not connected */
#define ADC_BLIP   P2_7

sbit   P3_0         = P3^0;   /* P3.0 not connected */
sbit   P3_1         = P3^1;   /* P3.1 not connected */
sbit   P3_2         = P3^2;   /* P3.2 TP17 via */
#define  MAIN_BLIP    P3_2      /* test Blip each main loop */
sbit   MON_V12      = P3^3;   /* P3.3 12V Voltage Monitor (analog) */
sbit   LED3_N       = P3^4;   /* P3.4 Status LED #3 Output, 0=On, 1=Off */
  #define  BLINK_LED_N  LED3_N
sbit   LED4_N       = P3^5;   /* P3.5 Status LED #4 Output, 0=On, 1=Off */
  #define  STAT_LED_N   LED4_N
sbit   P3_6         = P3^6;   /* P3.6 not connected */
sbit   P3_7         = P3^7;   /* P3.7 TP19 via */
#define  UART_BLIP   P3_7       /* Test blip each UART ISR */

// Note: P4 ports are not bit addressible
#define  ROTSW1       0x01    /* P4.0 ROTSW bit 0 Input */
#define  ROTSW2       0x02    /* P4.1 ROTSW bit 1 Input */
#define  ROTSW3       0x03    /* P4.2 ROTSW bit 2 Input */
#define  ROTSW4       0x04    /* P4.3 ROTSW bit 3 Input */
//     P4_4           0x10    /* P4.4 (spare) */
//     P4_5           0x20    /* P4.5 (spare) */
//     P4_6           0x40    /* P4.6 (spare) */
//     P4_7           0x80    /* P4.7 (spare) */


#undef _EXTRN_

/* Prototypes for functions in LIN.C */
/*** Function prototypes ***/
void main (void);
void init(void);
void delay(int dly);
#if USE_ADC
void adc_update(void);
void adc_init(void);
#endif  // USE_ADC

/* end LIN.H */
