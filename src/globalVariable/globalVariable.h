#ifndef GLOBAL_VARIABLE_H
#define GLOBAL_VARIABLE_H

#include <stdint.h>

extern uint8_t R2158;
extern uint8_t R2159;
extern uint8_t R215A;
extern uint8_t startUp_stateMachine;            // memory address 0x215B
extern uint16_t startUp_stateMachine_timer;     // memory address 0x215D:0x215C
extern uint16_t secondDelayTimer;            // memory address 0x215F:0x215E
extern uint16_t storeTemperature;               // memory address 0x2161:0x2160
extern uint8_t lastResetReason;                     // memory address 0x2441
extern uint8_t R2006;
extern uint8_t R2442;

extern uint8_t triggerWindow;                   // memory address: 0x222F
extern uint16_t TDC_timeAligment[12];         // memory address: 0x21B7
extern uint16_t ADC_rangeCorrection[12*2];    // memory address: 0x2187
extern uint16_t CFD_saturationLevel;                // memory address: 0x2230
extern uint16_t boardTemperature;                   // memory address: 0x2232
extern uint16_t boardID;                            // memory address: 0x2232

#endif

