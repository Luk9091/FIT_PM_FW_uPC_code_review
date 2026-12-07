#include "ths788.h"
#include "leds.h"
#include "config.h"
#include "timer.h"

#include "errorCodes.h"

static inline void THS788_putClock(bool state){
    if (state){
        THS788_PORT.OUTSET = THS788_SPI_CLK_PIN_bm;
    } else {
        THS788_PORT.OUTCLR = THS788_SPI_CLK_PIN_bm;
    }
}


static inline void THS788_putData(bool state){
    if (state) {
        THS788_PORT.OUTSET = THS788_SPI_MOSI_PIN_bm;
    } else {
        THS788_PORT.OUTCLR = THS788_SPI_MOSI_PIN_bm;
    }
}

static inline void THS788_DataPulse(bool data){
    THS788_putData(data);
    THS788_putClock(1);
    THS788_putClock(0);
}



uint16_t THS788_read(uint8_t address, THS788_HSTROBE_t strobe){
    if (strobe > THS788_HSTROBE3) return 0;
    THS788_chipSelect(strobe, true);

    THS788_DataPulse(1);
    THS788_DataPulse(0);

    for (uint8_t i = 0; i < 8; i++){
        THS788_DataPulse(address & (1 << 7));
        address = address << 1;
    }

    uint16_t data = 0;
    THS788_PORT.DIRCLR = THS788_SPI_MOSI_PIN_bm;
    THS788_putClock(1);
    THS788_putClock(0);

    for (uint8_t i = 0; i < 16; i++){
        THS788_putClock(1);
        data = data << 1;
        if (THS788_PORT.IN & (THS788_SPI_MOSI_PIN_bm)) {
            data |= 1;
        }
        THS788_putClock(0);
    }

    THS788_chipSelect_disableAll();
    THS788_PORT.DIRSET = THS788_SPI_MOSI_PIN_bm;
    THS788_putClock(1);
    THS788_putClock(0);
    THS788_putClock(1);
    THS788_putClock(0);

    return data;
}

void THS788_write(uint8_t address, uint16_t data, THS788_HSTROBE_t strobe, bool programming){
    if (strobe == THS788_HSTROBE_ALL){
        THS788_chipSelect_enableAll();
    } else {
        THS788_chipSelect(strobe, true);
    }

    THS788_DataPulse(0);
    THS788_DataPulse(programming);

    for (uint8_t i = 8; i --> 0;){
        THS788_DataPulse(address & (1 << 7));
        address = address << 1;
    }
    for (uint8_t i = 16; i --> 0;){
        THS788_DataPulse(data & (1U << 15));
        data = data << 1;
    }

    THS788_putClock(1);
    THS788_putClock(0);
    THS788_chipSelect_disableAll();

    THS788_putClock(1);
    THS788_putClock(0);
    THS788_putClock(1);
    THS788_putClock(0);
}

void FPGA_THSs_reset_loop(){
    PORTE.INTCTRL = PORT_INT0LVL_LO_gc;
    ADC_PLL_POWER_DOWN_PORT.OUTCLR = ADC_PLL_POWER_DOWN_PIN_bm;
    THS788_reset(false);
    LED_PORT.OUTSET = LED_MODUL_READY_PIN_bm | LED_CLK_ERROR_PIN_bm;
    R2158 = 0;
    R2159 = 0;
    powerError_register &= 0x7F;
}
