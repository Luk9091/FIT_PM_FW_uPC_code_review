#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

#include "leds.h"
#include "config.h"
#include "usart.h"
#include "fixPoint.h"
#include "adt7311.h"
#include "cdce62005.h"
#include "errorCodes.h"
#include "dac.h"
#include "timer.h"
#include "fpga_communication.h"
#include "ths788.h"

#include "FPGA_SPI_address.h"


int main(){
    system_clock_config();
    system_gpio_config();
    system_usart_config();
    // Timer 0 config
    system_timer_0_config();
    // EEPROM controller
    usart_set_allowToTransmit(usart_isAllowToTransmit());

    // check power
    system_interrupt_config();
    ADT7311_faults_clear();
    // adt7311_8bits_write(ADT7311_CONFIG_REG_ADDR, 0x50);
    adt7311_8bits_write(ADT7311_CONFIG_REG_ADDR, ADT7311_CONFIG_REG_MODE_SPS | ADT7311_CONFIG_REG_COMPARATOR_MODE);
    adt7311_16bits_write(ADT7311_T_CRIT_SETPOINT_REG_ADDR, adt7311_celsiusToThreshold(50)); // by default: 70
    adt7311_16bits_write(ADT7311_T_HIGH_SETPOINT_REG_ADDR, adt7311_celsiusToThreshold(40)); // by default: 60
    // adt7311_16bits_write(ADT7311_T_HYST_SETPOINT_REG_ADDR, adt7311_celsiusToThreshold(0)); // by default: 5 NOTE: This value is set by default after restart
    // EEPROM read

    cli_send_msg("\033c");

    cli_send_msg("Hello world!\r\n");
    // system_init();
    // do {
    //     cli_send_msg("Try run PLL\r\n");
    //     system_powerEnable(false);
    //     _delay_ms(10);
    //     system_powerEnable(true);
    //     _delay_ms(100);
    //     CDCE62005_sync(true);
    //
    //     CDCE62005_control_reset();
    //     sei();
    // } while(!CDCE62005_getLockTimeout(250));
    // cli_send_msg("Successful LOCK\r\n");
    //
    // uint16_t status = FPGA_msg_read(0x7F);
    // cli_send_msg("Status: 0x");
    // cli_send_hex_16bits(status);
    // cli_send_newLine();
    //
    // cli_send_msg("Send timestamp: 0x");
    // cli_send_hex_32bits(FLASH_TIMESTAMP);
    // cli_send_newLine();
    //
    // FPGA_send_mcu_timestamp(FLASH_TIMESTAMP);
    // uint32_t timestamp = FPGA_read(0);
    // cli_send_msg("Read sent timestamp: 0x");
    // cli_send_hex_32bits(timestamp);
    // cli_send_newLine();

    while(1){
        LED_toggle(LED_SYSTEM_FAIL);
        _delay_ms(250);
    }

    return 0;
}
