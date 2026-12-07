#include "fpga_communication.h"
#include "FPGA_SPI_address.h"



#include <avr/interrupt.h>
#include "timer.h"
#include "globalVariable.h"




// NOTE: Needed to be tested
void FPGA_send_mcu_timestamp(timestamp_t timestamp){
    FPGA_SPI_config();
    FPGA_DATA_send(FPGA_SPI_TIMESTAMP_ADDRESS, timestamp);
}


// NOTE: Needed to be tested
void FPGA_read_updateRequest(uint16_t status[4]){
    FPGA_SPI_config();
    FPGA_SPI_DATA_chipSelect(true);
    FPGA_send_address(0xF0, FPGA_READ);
    for (uint8_t i = 0; i < 4; i++){
        status[i] = FPGA_raw_read_16bit(0);
    }
    FPGA_SPI_DATA_chipSelect(false);
}

// NOTE: Needed to be tested
uint16_t FPGA_msg_read(uint8_t address){
    FPGA_SPI_config();
    FPGA_SPI_DATA_chipSelect(true);
    FPGA_send_address(address, FPGA_READ);
    uint16_t ret = FPGA_raw_read_16bit(0x0000);
    FPGA_SPI_DATA_chipSelect(false);
    return ret;
}

// NOTE: Needed to be tested
void FPGA_msg_send(uint8_t address, uint16_t data){
    FPGA_SPI_config();
    FPGA_SPI_DATA_chipSelect(true);
    FPGA_send_address(address, FPGA_WRITE);
    FPGA_raw_send_16bit(data);
    FPGA_SPI_DATA_chipSelect(false);
}

uint32_t FPGA_read(uint8_t address){
    FPGA_SPI_config();
    FPGA_SPI_DATA_chipSelect(true);
    FPGA_send_address(address, FPGA_READ);
    uint32_t recv= 0;
    for(uint8_t i = 3; i --> 0;){
        recv |= FPGA_raw_read_8bit(0xFF) << (8 * i);
    }
    FPGA_SPI_DATA_chipSelect(false);
    return recv;
}

void FPGA_softreset(uint8_t startUpStateMachone_nextStep){
    startUp_stateMachine = startUpStateMachone_nextStep;
    FPGA_reset(true);
    if (R2159 == 0 || R2159 == 5){
        R2159 = 4;
    }
}

void FPGA_settings_init(){
    cli();
    FPGA_msg_send(FPGA_SPI_CHANNEL_MASK_ADDRESS, 0x0000);
    sei();

    cli();
    FPGA_msg_send(FPGA_SPI_TRIG_SETTINGS, triggerWindow);
    sei();

    for (uint8_t i = 0; i < 12; i++){
        cli();
        FPGA_msg_send(FPGA_SPI_TDC_TIME_ALIGMENT_ADDRESS + i, TDC_timeAligment[i]);
        sei();
    }

    for (uint8_t i = 0; i < 2*12; i++){
        cli();
        FPGA_msg_send(FPGA_SPI_ADC0_RANGE_CORRECTION_ADDRESS + i, ADC_rangeCorrection[i]);
        sei();
    }
    cli();
    FPGA_msg_send(FPGA_SPI_TRIGGER_CHARGE_LEVEL_ADDRESS, CFD_saturationLevel);
    sei();

    cli();
    FPGA_msg_send(FPGA_SPI_BOARD_TEMPERATURE_ADDRESS, boardTemperature);
    sei();

    cli();
    FPGA_msg_send(FPGA_SPI_BOARD_ID_ADDRESS, boardID);
    sei();

    cli();
    FPGA_msg_send(FPGA_SPI_CHANNEL_MASK_ADDRESS, 0x0FFF);
    sei();
}
