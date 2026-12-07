#include "globalVariable.h"

uint8_t R2158 = 0;
uint8_t R2159 = 0;
uint8_t R215A = 0;
uint8_t startUp_stateMachine = 0;            // memory address 0x215B
uint16_t startUp_stateMachine_timer = 0;     // memory address 0x215D:0x215C
uint16_t secondDelayTimer = 1000;            // memory address 0x215F:0x215E
uint16_t storeTemperature = 0;               // memory address 0x2161:0x2160
uint8_t lastResetReason;                     // memory address 0x2441
uint8_t R2006;
uint8_t R2442 = 3;

uint8_t triggerWindow = 0;                   // memory address: 0x222F
uint16_t TDC_timeAligment[12] = {0};         // memory address: 0x21B7
uint16_t ADC_rangeCorrection[12*2] = {0};    // memory address: 0x2187
uint16_t CFD_saturationLevel;                // memory address: 0x2230
uint16_t boardTemperature;                   // memory address: 0x2232
uint16_t boardID;                            // memory address: 0x2232
