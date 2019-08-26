#include <xc.h>
#include <cp0defs.h>
#include <sys/attribs.h>

/* manual mode 
#pragma config FPLLIDIV = DIV_3         // System PLL Input Divider (3x Divider)
#pragma config FPLLRNG = RANGE_5_10_MHZ // System PLL Input Range (5-10 MHz Input)
#pragma config FPLLICLK = PLL_POSC      // System PLL Input Clock Selection (POSC is input to the System PLL)
#pragma config FPLLMULT = MUL_50        // System PLL Multiplier (PLL Multiply by 50)
#pragma config FPLLODIV = DIV_2         // System PLL Output Clock Divider (2x Divider)
#pragma config POSCMOD = EC             // Primary Oscillator Configuration (External clock mode)
#pragma config FNOSC = SPLL             // Oscillator Selection Bits (System PLL)
#pragma config DMTCNT =     DMT9
 */


/*** DEVCFG0 ***/

#pragma config DEBUG =      OFF
#pragma config JTAGEN =     OFF
#pragma config ICESEL =     ICS_PGx2
#pragma config TRCEN =      OFF
#pragma config BOOTISA =    MIPS32
#pragma config FECCCON =    OFF_UNLOCKED
#pragma config FSLEEP =     OFF
#pragma config DBGPER =     PG_ALL
#pragma config SMCLR =      MCLR_NORM
#pragma config SOSCGAIN =   GAIN_LEVEL_3
#pragma config SOSCBOOST =  ON
#pragma config POSCGAIN =   GAIN_LEVEL_3
#pragma config POSCBOOST =  ON
#pragma config EJTAGBEN =   NORMAL
#pragma config CP =         OFF

/*** DEVCFG1 ***/

#pragma config FNOSC =      SPLL
#pragma config DMTINTV =    WIN_127_128
#pragma config FSOSCEN =    OFF
#pragma config IESO =       OFF
#pragma config POSCMOD =    EC
#pragma config OSCIOFNC =   OFF
#pragma config FCKSM =      CSECME
#pragma config WDTPS =      PS32768
#pragma config WDTSPGM =    STOP
#pragma config FWDTEN =     OFF
#pragma config WINDIS =     NORMAL
#pragma config FWDTWINSZ =  WINSZ_25
#pragma config DMTCNT =     DMT9
#pragma config FDMTEN =     OFF
/*** DEVCFG2 ***/

#pragma config FPLLIDIV =   DIV_1
#pragma config FPLLRNG =    RANGE_8_16_MHZ
#pragma config FPLLICLK =   PLL_FRC
#pragma config FPLLMULT =   MUL_50
#pragma config FPLLODIV =   DIV_2
#pragma config UPLLFSEL =   FREQ_24MHZ
/*** DEVCFG3 ***/

#pragma config USERID =     0xffff
#pragma config FMIIEN =     OFF
#pragma config FETHIO =     ON
#pragma config PGL1WAY =    ON
#pragma config PMDL1WAY =   ON
#pragma config IOL1WAY =    ON
#pragma config FUSBIDIO =   OFF

/*** BF1SEQ0 ***/

#pragma config TSEQ =       0xffff
#pragma config CSEQ =       0x0000

#define SYS_FREQ 200000000 // Running at 200MHz

void __ISR_AT_VECTOR(_UART2_RX_VECTOR, IPL4SOFT) u2rx_handler(void) {
    IFS4bits.U2RXIF = 0;
    while (U2STAbits.URXDA) {
        uint8_t v = U2RXREG;
        LATEbits.LATE3 = 1;
    }
}

void __ISR_AT_VECTOR(_UART2_FAULT_VECTOR, IPL4SRS) u2fault_handler(void) {    
    IFS4bits.U2EIF = 0;
}

int main(void) {
    uint32_t pbClk = SYS_FREQ / 2;
    uint32_t i;
    ANSELA = 0x00;
    TRISA = 0x00;
    ANSELB = 0x00;
    TRISB = 0x00;
    ANSELC = 0x00;
    TRISC = 0x00;
    ANSELD = 0x00;
    TRISD = 0x00;
    ANSELE = 0x00;
    TRISE = 0x00;
    ANSELF = 0x00;
    TRISF = 0x00;
    LATA = 0;
    LATB = 0xFF;
    LATC = 0;
    LATD = 0;
    LATE = 0;
    LATF = 0;
 
    // move U2RX and U2TX to RPC3 / RPC2
    U2RXR = 0b1100; // RPC3
    RPC2R = 0b0010; // u2TX;

    /* RC3 input */
    TRISCbits.TRISC3 = 1;

    /* RE3 = led1 */
    TRISEbits.TRISE3 = 0;

    U2MODE = 0; // disable autobaud, TX and RX enabled only, 8N1, idle=HIGH
    U2BRG = pbClk / (16 * 9600) - 1;
    U2STAbits.URXEN = 1; // Enable the RX pin
    U2MODEbits.PDSEL = 0; // PDSEL controls how many data bits and how many parity bits we want, this is the default of 8-bit data, no parity bits that most terminals use
    U2MODEbits.STSEL = 0; // STSEL controls how many stop bits we use, let's use the default of 1
    

    /* disable uart receive interrupt */
    IEC4bits.U2RXIE = 0;
    
    /* clear flag */
    IFS4bits.U2RXIF = 0;
    IFS4bits.U2EIF = 0;
    
    /* priority 4, sub priority 1*/
    IPC36bits.U2RXIP = 4;
    IPC36bits.U2RXIS = 1;
    
    IEC4bits.U2EIE = 1;
    IEC4bits.U2RXIE = 1;
    
    /* enable vectored interrupts */
    INTCONbits.MVEC = 1;
    
    U2MODEbits.ON = 1; // Turn on the UART 2 peripheral
    asm volatile ("ei"); 
    
    while (1) {
        for (i = 0; i < 150000; ++i) {
        }
        LATEbits.LATE3 = 0;
    }
}