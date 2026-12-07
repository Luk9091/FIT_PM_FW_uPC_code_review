#include "timer.h"

#include <avr/io.h>
#include <avr/interrupt.h>

#include "globalVariable.h"

#include "config.h"
#include "leds.h"
#include "cdce62005.h"
#include "fpga_communication.h"
#include "errorCodes.h"
#include "adt7311.h"
#include "dac.h"
#include "ths788.h"

#include "FPGA_SPI_address.h"

static inline void TCC0_checkBaselineAndSendToDAC(uint8_t index, uint16_t baseLine_ADC0, uint16_t baseLine_ADC1){
    uint16_t maxBaseline = baseLine_ADC0;
    uint16_t minBaseline = baseLine_ADC1;
    if (maxBaseline < minBaseline) {
        maxBaseline = baseLine_ADC1;
        minBaseline = baseLine_ADC0;
    }

    int16_t baseline = 0;
    if (maxBaseline > 150){
        if (minBaseline < 30) return; // continue for loop
        baseline = (int16_t)150 - (int16_t)maxBaseline;
    } else if (minBaseline > 30){
        return; // continue for loop
    } else {
        baseline = (int16_t)30 - (int16_t)minBaseline;
    }

    uint16_t dacValue = DAC_ADC_zero_fixRange(DAC_partameters[(index * 4) + 2] + baseline);
    cli();
    FPGA_msg_send(FPGA_SPI_DAC_ADC_ZERO_CH1_ADDRESS + index * 4, dacValue);
    sei();
    DAC_setValue_ADC_zero(index, dacValue);
}

static inline void TCC0_update_ADCZero(){
    cli();
    uint16_t baselineOutOfRange_mask = FPGA_msg_read(FPGA_SPI_ADC_baseline_outOfRange_ADDRESS);
    sei();
    if (baselineOutOfRange_mask == 0) return;

    for (uint8_t i = 0; i < 12; i++){
        if (baselineOutOfRange_mask & 1) {
            cli();
            uint16_t baseLine_ADC0 = FPGA_msg_read(FPGA_SPI_BASELINE_ADC0_CH1_ADDRESS + i*2);
            sei();
            cli();
            uint16_t baseLine_ADC1 = FPGA_msg_read(FPGA_SPI_BASELINE_ADC1_CH1_ADDRESS + i*2);
            sei();
            TCC0_checkBaselineAndSendToDAC(i, baseLine_ADC0, baseLine_ADC1);
        }
        baselineOutOfRange_mask = baselineOutOfRange_mask >> 1;
    }
}

static inline void TCC0_systemPowerOn(){
    if (R215A == 1){
        R2159 = 2;
        CDCE62005_sync(false);
        CDCE62005_sync(true);
        THS788_reset(true);
        ADC_PLL_powerDown(false);
        if (THS788_getOverTemperatureStatus()) {
            cli();
            powerError_register |= 0x40;
            LED_put(LED_CLK_ERROR, true);
            system_powerEnable(false);
            sei();
            return;
        }

        PORTB.INTFLAGS = PORT_INT0IF_bm | PORT_INT1IF_bm;
        THS788_write(THS788_CONTROL_REG_0_ADDRESS, 0x8A00, THS788_HSTROBE_ALL, false);
        THS788_write(THS788_CONTROL_REG_1_ADDRESS, 0x0002, THS788_HSTROBE_ALL, false);



    }
    R215A--;
}


ISR(TCC0_OVF_vect){
    if (R2159 != 0){
        if (R2159 != 1){

        } else {
            TCC0_systemPowerOn();
        }
    }
    switch (startUp_stateMachine) {
        case 1:{
                startUp_stateMachine_timer--;
                if (startUp_stateMachine_timer != 0) break;
                if (lastPowerState == 0) break;
                cli();
                if ((powerError_register & 0x07) != 0x1){
                    sei();
                    startUp_stateMachine = 0;
                    break;
                }

                system_powerEnable(true);
                sei();
                startUp_stateMachine = 2;
                startUp_stateMachine_timer = 1000;
           } break;
        case 2:{
                startUp_stateMachine_timer--;
                if (startUp_stateMachine_timer != 0) break;
                if ((powerError_register & (1 << 3)) == 0){
                    cli();
                    system_powerEnable(false);
                    updateStatusError_register |= (1 << 1);
                    LED_update_system_fail_status();
                    sei();
                    startUp_stateMachine = 0;
                    break;
                }

                startUp_stateMachine_timer = 1000;
                R2442 = 3;
                system_init();
                startUp_stateMachine = 3;
            } break;
        case 3:{
                startUp_stateMachine_timer--;
                if (startUp_stateMachine_timer != 0) break;
                CDCE62005_control_reset();
                FPGA_initB(true);
                FPGA_programB(false);
                FPGA_programB(true);

                startUp_stateMachine = 4;
                startUp_stateMachine_timer = 5000;
            } break;
        case 4: {
                if (FPGA_getDone()){
                    startUp_stateMachine = 5;
                    cli();
                    powerError_register |= 0x10;
                    sei();
                    DAC_set_allParameters();
                } else {
                    startUp_stateMachine_timer--;
                    if (startUp_stateMachine_timer == 0){
                        cli();
                        updateStatusError_register |= (1 << 1);
                        LED_update_system_fail_status();
                        sei();
                        startUp_stateMachine = 0;
                    }
                    break;
                }
            } // without brake
        case 5: {
                if ((PORTB.OUT & FPGA_RESET_PIN_bm) == 0) break;
                PORTD.INTFLAGS = PORT_INT0IF_bm;
                PORTD.INTCTRL = PORT_INT0LVL_MED_gc;
                if (R2159 != 0) break;
                startUp_stateMachine = 0;
                cli();
                FPGA_send_mcu_timestamp(FLASH_TIMESTAMP);
                sei();
                FPGA_settings_init();
            } break;
    }

    if (secondDelayTimer == 500){
        if (updateStatusError_register & (1 << 0)){
            LED_toggle(LED_SYSTEM_FAIL);
        }
        if (updateStatusError_register & (1 << 2)){
            LED_toggle(LED_CLK_IN);
        }
    }
    secondDelayTimer--;
    if (secondDelayTimer == 0){
        cli();
        if (updateStatusError_register & (1 << 0)){
            LED_toggle(LED_SYSTEM_FAIL);
        }
        if (updateStatusError_register & (1 << 2)){
            LED_toggle(LED_CLK_IN);
        }
        sei();
        secondDelayTimer = 1000;
        uint16_t temperature_read =  adt7311_16bits_read(ADT7311_TEMPERATURE_VALUE_REG_ADDR);
        uint8_t temperature_status = temperature_read & 0b111;
        TEMPERATURE_ERROR_t temperature_error_code = 0;
        if (temperature_status & ADT7311_TEMPERATURE_ABOVE_CRIT_bm){
            temperature_error_code = TEMPERATURE_ABOVE_CRIT;
        } else if (temperature_status & ADT7311_TEMPERATURE_ABOVE_HIGH_bm){
            temperature_error_code = TEMPERATURE_ABOVE_HIGH;
        } else if (temperature_status & ADT7311_TEMPERATURE_BELOW_LOW_bm){
            temperature_error_code = TEMPERATURE_BELOW_LOW;
        }

        cli();
        if ((powerError_register & 0x06) != temperature_error_code){
            powerError_register = (powerError_register & 0xF9) | temperature_error_code;
            if ((updateStatusError_register & (1 << 1)) == 0){
                if (temperature_status == TEMPERATURE_ABOVE_CRIT){
                    updateStatusError_register |= 1 << 1;
                } else if (temperature_status != TEMPERATURE_NORMAL){
                    updateStatusError_register |= 1 << 0;
                }
                LED_update_system_fail_status();
            }
        }
        sei();

        uFixPoint_t temperature = adt7311_raw13bits_to_celsius(temperature_read);
        uint16_t temperature10 = uFixPoint_multiplay_int16(temperature, 10);

        uint16_t old_temperature10 = storeTemperature;
        storeTemperature = temperature10;
        if (PORTE.INTCTRL & (1 << 3)){
            if (old_temperature10 != temperature10){
                cli();
                FPGA_msg_send(FPGA_SPI_BOARD_TEMPERATURE_ADDRESS, temperature10);
                sei();
            }
            if ((updateStatusError_register & (1 << 3)) == 0){
                TCC0_update_ADCZero();
            } // else return;
        } // else return;
    }
}
