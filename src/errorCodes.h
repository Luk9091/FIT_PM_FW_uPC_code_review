#ifndef __ERROR_CODES_H__
#define __ERROR_CODES_H__

#include <stdint.h>
#include <avr/io.h>

typedef enum {
    UPDATE_POWER_NOK = 1 << 1,
} UPDATE_STATUS_ERROR;

typedef enum {
    ERROR_POWER_OK = 1,
} POWER_ERROR;

typedef enum {
    TEMPERATURE_NORMAL      = 0x00,
    TEMPERATURE_ABOVE_CRIT  = 0x06,
    TEMPERATURE_ABOVE_HIGH  = 0x04,
    TEMPERATURE_BELOW_LOW   = 0x02,
} TEMPERATURE_ERROR_t;

uint8_t powerError_register;
#define updateStatusError_register GPIOR0

#endif
