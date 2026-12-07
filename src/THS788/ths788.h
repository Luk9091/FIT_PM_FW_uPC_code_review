#ifndef __THS788_H__
#define __THS788_H__

#include <stdbool.h>
#include "avr/io.h"

#include "ths788_regMap.h"

#define THS788_PORT PORTB
#define THS788_SPI_MOSI_PIN_bm  (1 << 1)
#define THS788_SPI_CLK_PIN_bm   (1 << 0)
#define THS788_RESET_PIN_bm     (1 << 5)
#define THS788_HSTROBE1_PIN_bp  (2)
#define THS788_HSTROBE1_PIN_bm  (1 << 2)
#define THS788_HSTROBE2_PIN_bm  (1 << 3)
#define THS788_HSTROBE3_PIN_bm  (1 << 4)

#define THS788_OVER_TEMPERATURE_PIN_bm (1 << 6)

typedef enum{
    THS788_HSTROBE1 = 0,
    THS788_HSTROBE2 = 1,
    THS788_HSTROBE3 = 2,
    THS788_HSTROBE_ALL = 3,
} THS788_HSTROBE_t;


uint16_t THS788_read(uint8_t address, THS788_HSTROBE_t strobe);
void THS788_write(uint8_t address, uint16_t data, THS788_HSTROBE_t strobe, bool programming);
void FPGA_THSs_reset_loop();

// index in range: 0:2
// 0 -> HSTROBE1
// 1 -> HSTROBE2
// 2 -> HSTROBE3
static inline void THS788_chipSelect(THS788_HSTROBE_t index, bool enable){
    index = index + THS788_HSTROBE1_PIN_bp;
    if (enable){
        THS788_PORT.OUTCLR = (1 << index);
    } else {
        THS788_PORT.OUTSET = (1 << index);
    }
}

static inline void THS788_chipSelect_enableAll(){
    THS788_PORT.OUTCLR = THS788_HSTROBE1_PIN_bm | THS788_HSTROBE2_PIN_bm | THS788_HSTROBE3_PIN_bm;
}
static inline void THS788_chipSelect_disableAll(){
    THS788_PORT.OUTSET = THS788_HSTROBE1_PIN_bm | THS788_HSTROBE2_PIN_bm | THS788_HSTROBE3_PIN_bm;
}

static inline void THS788_reset(bool reset){
    if (reset){
        THS788_PORT.OUTSET = THS788_RESET_PIN_bm;
    } else {
        THS788_PORT.OUTCLR = THS788_RESET_PIN_bm;
    }
}

static inline bool THS788_getOverTemperatureStatus(){
    return PORTB.IN & THS788_OVER_TEMPERATURE_PIN_bm;
}

#endif
