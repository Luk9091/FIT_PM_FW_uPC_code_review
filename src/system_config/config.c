#include "config.h"
#include "pinout.h"

#include <avr/io.h>
#include <avr/xmega.h>
#include <avr/eeprom.h>

#include "clksys_driver.h"
// #include "usart_driver.h"
#include "usart.h"
#include "cdce62005.h"

#include "leds.h"
#include "timer.h"
#include "ths788.h"
#include "fpga_communication.h"
#include "dac.h"
#include "dma.h"
#include "errorCodes.h"

// #define F_CPU 32000000UL
#define BSEL    131
#define BSCALE   -3

bool lastPowerState = true;

static inline bool PORTE_INT0_powerStatusChanged(uint8_t powerStatsu, uint8_t powerErrorChange){
    if ((powerErrorChange & (1 << 3)) == 0 || (powerStatsu & (1 << 3)) == 1) return false;
    if (startUp_stateMachine != 2 || R2442 == 0) return true;
    R2442--;

    system_powerEnable(false);
    startUp_stateMachine = 1;
    startUp_stateMachine_timer = 5000;
    updateStatusError_register = 1;
    return false;
}

// Interrupt on PWM_OK and LDO_OK
ISR(PORTE_INT0_vect){
    uint8_t status = SREG;
    uint8_t powerStatus =
        (POWER_PORT.IN & POWER_OK_PIN_bm)        >> POWER_OK_PIN_bp |
        (POWER_PORT.IN & POWER_1V2LDO_PG_PIN_bm) >> (POWER_1V2LDO_PG_PIN_bp - 3);
    uint8_t powerError = powerError_register;
    powerError_register = (powerError_register & 0xF6) | powerStatus;
    uint8_t powerErrorChange = powerError ^ powerStatus;

    if ((powerErrorChange & (1 << 0)) == 0){
        if (PORTE_INT0_powerStatusChanged(powerStatus, powerErrorChange)){
            system_deinit();
            if ((powerStatus & POWER_ENABLE_PIN_bm) == 0) return;
            updateStatusError_register = 1;
        }
    } else if ((powerStatus & (1 << 0)) != 0) {
        startUp_stateMachine = 1;
        startUp_stateMachine_timer = 2000;
        updateStatusError_register = 1;
    } else {
        system_powerEnable(false);
        updateStatusError_register = 0x1;
        system_deinit();
    }

    LED_update_system_fail_status();
    SREG = status;
}


void system_clock_config(){
    CLKSYS_XOSC_Config(OSC_FRQRANGE_12TO16_gc, false, OSC_XOSCSEL_XTAL_16KCLK_gc);
    CLKSYS_Enable(OSC_RC2MEN_bm | OSC_XOSCEN_bm);
    while (!CLKSYS_IsReady(OSC_XOSCRDY_bm));

    CLKSYS_PLL_Config(OSC_PLLSRC_XOSC_gc, 2);
    CLKSYS_Enable(OSC_PLLEN_bm);
    while (!CLKSYS_IsReady(OSC_PLLRDY_bm));

    CPU_CCP = CCP_IOREG_gc;
    CLK_CTRL = CLK_SCLKSEL_PLL_gc;
    CLKSYS_Disable(OSC_RC2MEN_bm);
}


static inline void system_port_a_config(){
    PORTA_DIRSET = (0b1111 << 4) | (0b1011);
    PORTA_OUTSET = (0b1111 << 4) | (0b0011);

    PORTA_PIN2CTRL = PORT_OPC_PULLUP_gc;

    PORTA_PIN1CTRL = PORT_SRLEN_bm;
    PORTA_PIN3CTRL = PORT_SRLEN_bm;
    PORTA_PIN4CTRL = PORT_SRLEN_bm;
}

static inline void system_port_b_config(){
    PORTB_PIN2CTRL = PORT_ISC_FALLING_gc;

    PORTB_INT0MASK = 0x40;
}

static inline void system_port_c_config(){
    PORTC_PIN3CTRL = PORT_SRLEN_bm;
    PORTC_PIN4CTRL = PORT_OPC_WIREDORPULL_gc;
}

static inline void system_port_d_config(){
    PORTD_PIN1CTRL = PORT_OPC_WIREDAND_gc;
    PORTD_PIN2CTRL = PORT_OPC_WIREDAND_gc;

    PORTD_OUTCLR = 0x04;
    PORTD_OUTSET = 0x02;
    PORTD_DIRSET = 0x06;

    PORTD_INT0MASK = 0x08;
}

static inline void system_port_e_config(){
    PORTE.DIRSET = 0x04;

    PORTE.PIN0CTRL = PORT_ISC_RISING_gc;
    PORTE.PIN2CTRL = PORT_SRLEN_bm;

    PORTE.INT0MASK = 0x0A;
    PORTE.INT1MASK = 0x01;
}

static inline void system_port_f_config(){
    PORTF.DIRSET = 0x09;
    PORTF.PIN7CTRL = PORT_OPC_PULLDOWN_gc;

    PORTF.INT0MASK = USART_CTS_PIN_bm;
    PORTF.INT1MASK = CDCE62005_PLL_LOCK_PIN_bm;
}

void system_gpio_config(){
    system_port_a_config();
    system_port_b_config();
    system_port_c_config();
    system_port_d_config();
    system_port_e_config();
    system_port_f_config();
    return;
}

void system_usart_config(){
    usart_readyToReceive(false);

    PORTF.DIRSET = USART_RTS_PIN_bm | USART_TXD_PIN_bm;
    USARTF0.CTRLC =
        USART_CMODE_ASYNCHRONOUS_gc |
        USART_PMODE_DISABLED_gc     |
        USART_CHSIZE_8BIT_gc;

    USARTF0.BAUDCTRLB = 0xD0;
    USARTF0.BAUDCTRLA = 0x83;
    // USART_Baudrate_Set(&USARTF0, 131, -3); // set baudrate: 115200

    USARTF0.CTRLB = USART_RXEN_bm | USART_TXEN_bm;
    USARTF0.CTRLA = USART_RXCINTLVL_MED_gc;
    usart_txd_irq_enable(false);
}

const static inline uint16_t freq_to_timer_top(const uint16_t freq_hz, const uint16_t PRESCALER){
    return F_CPU/(freq_hz * PRESCALER);
}

void system_timer_0_config() {
    TCC0_CTRLA      = TC_CLKSEL_DIV256_gc;
    TCC0_PER        = freq_to_timer_top(1e3, 256);
    TCC0_CTRLB      = TC_WGMODE_NORMAL_gc;
    TCC0_CTRLE      = TC_BYTEM_NORMAL_gc;
    TCC0_INTCTRLA   = TC_OVFINTLVL_LO_gc;
}

void system_interrupt_config(){
    PORTE.INTCTRL = PORT_INT0LVL_LO_gc;
    PORTF.INTCTRL = PORT_INT0LVL_MED_gc;
    PMIC.CTRL |= PMIC_MEDLVLEN_bm | PMIC_LOLVLEN_bm;
}

void system_eeprom_config(){
    NVM_CTRLB = NVM_EEMAPEN_bm; // Enable EEPROM
}

static inline void system_init_gpio(){
    THS788_chipSelect_disableAll();
    THS788_reset(true);
    FPGA_reset(true);
    PORTB.DIRSET = FPGA_RESET_PIN_bm | THS788_RESET_PIN_bm | THS788_HSTROBE1_PIN_bp | THS788_HSTROBE2_PIN_bm | THS788_HSTROBE3_PIN_bm | THS788_SPI_MOSI_PIN_bm | THS788_SPI_CLK_PIN_bm;

    DAC_chipSelect_disableAll();
    PORTC.DIRSET =
        DAC_SYNC_A_PIN_bm | DAC_SYNC_B_PIN_bm | DAC_SYNC_C_PIN_bm |
        ADC_PLL_POWER_DOWN_PIN_bm | CPLD_EVENT_IN_PIN_bm |
        CDCE62005_PLL_SPI_CLK_PIN_bm | CDCE62005_PLL_SPI_MOSI_PIN_bm; // The same pins for SPI are used in communications with DACs

    FPGA_SPI_DATA_chipSelect(false);
    PORTD.DIRSET =  FPGA_RESET_PIN_bm | FPGA_SPI_HMISO_PIN_bm;

    CDCE62005_chipSelect(false);
    PORTF.DIRSET = CDCE62005_SPI_CS_PIN_bm | CDCE62005_PLL_SYNC_PIN_bm;
}

static inline void system_init_spi(){
    FPGA_SPI_config();
    FPGA_HSPI_config();
}

void system_init(){
    system_init_gpio();
    system_init_spi();
    system_init_dma_config();

    // Exit the Synchronization state
    CDCE62005_send_control_settings(0x1008);
}

void system_deinit(){
    startUp_stateMachine_timer = 0;
    startUp_stateMachine = 0;
    R2159 = 0;
    lastResetReason = 0;
    R2006 = 0;
    PLL_oldStatus = 0;

    PORTE.INTCTRL = PORT_INT0LVL_LO_gc;
    PORTF.INTCTRL = PORT_INT0LVL_MED_gc;
    PORTB.INTCTRL = 0;
    PORTD.INTCTRL = 0;

    SPIC.CTRL = 0;
    PORTB.DIRCLR = 0xBF; // set all pin to in
    PORTC.DIRCLR = 0xFF; // set all pin to in
    PORTD.DIRCLR = 0x40; // set all pins to in
                         //
    PORTD.OUTCLR = (2 << 2); // force FPGA INIT B to low
    PORTF.OUTCLR = CDCE62005_PLL_SYNC_PIN_bm;
    PORTF.DIRCLR = 0x20;

    powerError_register = powerError_register & 0xEF;
    LED_disableAll();
    SPID.CTRL = 0;
    DMA.CTRL = 0;
}
