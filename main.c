#include <xc.h>
#include <cp0defs.h>
#include <sys/attribs.h>
#include <stdint.h>
#include <stdio.h>
#include <proc/p32mz2048efm100.h>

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

void set_performance_mode()
{   
	unsigned int cp0;
	
    // Unlock Sequence
    asm volatile("di"); // Disable all interrupts
    SYSKEY = 0xAA996655;
    SYSKEY = 0x556699AA;  

    // PB1DIV
    // Peripheral Bus 1 cannot be turned off, so there's no need to turn it on
    PB1DIVbits.PBDIV = 1; // Peripheral Bus 1 Clock Divisor Control (PBCLK1 is SYSCLK divided by 2)

    // PB2DIV
    PB2DIVbits.ON = 1; // Peripheral Bus 2 Output Clock Enable (Output clock is enabled)
    PB2DIVbits.PBDIV = 1; // Peripheral Bus 2 Clock Divisor Control (PBCLK2 is SYSCLK divided by 2)

    // PB3DIV
    PB3DIVbits.ON = 1; // Peripheral Bus 2 Output Clock Enable (Output clock is enabled)
    PB3DIVbits.PBDIV = 1; // Peripheral Bus 3 Clock Divisor Control (PBCLK3 is SYSCLK divided by 2)

    // PB4DIV
    PB4DIVbits.ON = 1; // Peripheral Bus 4 Output Clock Enable (Output clock is enabled)
    while (!PB4DIVbits.PBDIVRDY); // Wait until it is ready to write to
    PB4DIVbits.PBDIV = 0; // Peripheral Bus 4 Clock Divisor Control (PBCLK4 is SYSCLK divided by 1)

    // PB5DIV
    PB5DIVbits.ON = 1; // Peripheral Bus 5 Output Clock Enable (Output clock is enabled)
    PB5DIVbits.PBDIV = 1; // Peripheral Bus 5 Clock Divisor Control (PBCLK5 is SYSCLK divided by 2)

    // PB7DIV
    PB7DIVbits.ON = 1; // Peripheral Bus 7 Output Clock Enable (Output clock is enabled)
    PB7DIVbits.PBDIV = 0; // Peripheral Bus 7 Clock Divisor Control (PBCLK7 is SYSCLK divided by 1)

    // PB8DIV
    PB8DIVbits.ON = 1; // Peripheral Bus 8 Output Clock Enable (Output clock is enabled)
    PB8DIVbits.PBDIV = 1; // Peripheral Bus 8 Clock Divisor Control (PBCLK8 is SYSCLK divided by 2)

    // PRECON - Set up prefetch
    PRECONbits.PFMSECEN = 0; // Flash SEC Interrupt Enable (Do not generate an interrupt when the PFMSEC bit is set)
    PRECONbits.PREFEN = 0b11; // Predictive Prefetch Enable (Enable predictive prefetch for any address)
    PRECONbits.PFMWS = 0b010; // PFM Access Time Defined in Terms of SYSCLK Wait States (Two wait states)

    // Set up caching
    cp0 = _mfc0(16, 0);
    cp0 &= ~0x07;
    cp0 |= 0b011; // K0 = Cacheable, non-coherent, write-back, write allocate
    _mtc0(16, 0, cp0);  

    // Lock Sequence
    SYSKEY = 0x33333333;
    asm volatile("ei"); // Enable all interrupts
}

void PWM_init()
{
    T2CON   = 0x0;      // Disable timer 2 when setting it up
    TMR2    = 0;        // Set timer 2 counter to 0

    /* Set up the period. Period = PBCLK3 frequency, which is SYS_FREQ / 2, divided by 50 Hhz and then divided again by 32 for our chosen pre-scaler. */
    PR2 = SYS_FREQ / 2 / 50 / 32;

    // Set up the pre-scaler
    T2CONbits.TCKPS = 0b101; // Pre-scale of 32

    // Turn on timer 2
    T2CONbits.TON   = 1;

    OC4CON = 0;             // Turn off Output Compare module 6
    OC4CONbits.OCTSEL = 0;  // Interrupt source for this module is Timer 2
    OC4CONbits.OCM = 0b110; // Output Compare Mode (OCM) is 6, which is PWM mode
    OC4RS = 0;              // Keep the signal low for the entire duration
    OC4CONbits.ON = 1;      // Turn on Output Compare module 6 (OC6)
    
    OC6CON = 0;             // Turn off Output Compare module 6
    OC6CONbits.OCTSEL = 0;  // Interrupt source for this module is Timer 2
    OC6CONbits.OCM = 0b110; // Output Compare Mode (OCM) is 6, which is PWM mode
    OC6RS = 0;              // Keep the signal low for the entire duration
    OC6CONbits.ON = 1;      // Turn on Output Compare module 6 (OC6)
}

static void init_uart_debug(void)
{
    /* curiosity board - U1 RX=RD10 TX=RD15 */
    U1RXR = 0b0011; // RPD10
    RPD15R = 0b0001; // RPD15
    
    uint32_t pbClk = SYS_FREQ / 2;
    
    U1MODE = 0; // disable autobaud, TX and RX enabled only, 8N1, idle=HIGH
    U1BRG = pbClk / (16 * 115200) - 1;//PB_CLK / (16 * 9600) - 1;
    U1STA = 0;
    U1STAbits.URXEN = 1; // Enable the RX pin
    U1STAbits.UTXEN = 1; // Enable the TX pin
    U1MODEbits.PDSEL = 0; // PDSEL controls how many data bits and how many parity bits we want, this is the default of 8-bit data, no parity bits that most terminals use
    U1MODEbits.STSEL = 0; // STSEL controls how many stop bits we use, let's use the default of 1
    U1MODEbits.ON = 1; // Turn on the UART 3 peripheral (no interrupts)
}


static void delay_us(unsigned int us)
{
    // Convert microseconds us into how many clock ticks it will take
	us *= SYS_FREQ / 1000000 / 2; // Core Timer updates every 2 ticks       
    _CP0_SET_COUNT(0); // Set Core Timer count to 0    
    while (us > _CP0_GET_COUNT()); // Wait until Core Timer count reaches the number we calculated earlier
}

static void delay_ms(int ms)
{
    delay_us(ms * 1000);
}

void _mon_putc(char c)
 {
   while (U1STAbits.UTXBF)
   {
       ;; // wait for current transmission
   }
   U1TXREG = c;
}


int main(void) {
    set_performance_mode();
    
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
 
    PWM_init();
    
    init_uart_debug();
    //RPD10R = 0b1100; // set RD10 to OC6 output
    //RPB1R  = 0b1011; // = OC4
   

    /* RC3 input */
    TRISCbits.TRISC3 = 1;

    /* RE3 = led1 */
    TRISEbits.TRISE3 = 0;

//    U2MODE = 0; // disable autobaud, TX and RX enabled only, 8N1, idle=HIGH
//    U2BRG = pbClk / (16 * 9600) - 1;
//    U2STAbits.URXEN = 1; // Enable the RX pin
//    U2MODEbits.PDSEL = 0; // PDSEL controls how many data bits and how many parity bits we want, this is the default of 8-bit data, no parity bits that most terminals use
//    U2MODEbits.STSEL = 0; // STSEL controls how many stop bits we use, let's use the default of 1
//    
//
//    /* disable uart receive interrupt */
//    IEC4bits.U2RXIE = 0;
//    
//    /* clear flag */
//    IFS4bits.U2RXIF = 0;
//    IFS4bits.U2EIF = 0;
//    
//    /* priority 4, sub priority 1*/
//    IPC36bits.U2RXIP = 4;
//    IPC36bits.U2RXIS = 1;
//    
//    IEC4bits.U2EIE = 1;
//    IEC4bits.U2RXIE = 1;
//    
//    /* enable vectored interrupts */
//    INTCONbits.MVEC = 1;
    
    //U2MODEbits.ON = 1; // Turn on the UART 2 peripheral
    //asm volatile ("ei"); 
    
    /*
     RB0 = Blue
     RB1 = Green
     RB5 = Red 
    */
    // LATBbits.LATB1 = 1;
    //uint8_t blue = 0;
    uint8_t up = 1;
    while (1) {
#if 0
        /* 150000 ~ 20ms*/
        for (i = 0; i < 1000; ++i) {
        }
        
        if (up)
        {
            OC6RS += 2;
        }
        else 
        {
            OC6RS -= 2;
        }
        OC4RS = OC6RS;
        if ( (up && OC6RS > 70000) || (!up && OC6RS < 15))
        {
            //OC6RS = 0;
            up = !up;
            //LATBbits.LATB0 = !LATBbits.LATB0;
        }
        //if (OC4RS > 9000) {
        //    OC4RS = 0;
        //}
        // LATBbits.LATB0 = 1;
        
#endif
        //LATBbits.LATB5 = LATDbits.LATD10;
        //LATBbits.LATB5 = !LATDbits.LATD10;
        
        delay_ms(1000);
        printf("foo\r\n");
    }
}