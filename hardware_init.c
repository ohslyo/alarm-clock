#include "hardware_init.h"

#include "hardware/gpio.h"
#include "pico/stdlib.h"

/* 共有I2C0のピン割り当てを一か所に集約し、機器ドライバへGPIO番号を漏らさない。 */
#define I2C0_SDA_PIN 4
#define I2C0_SCL_PIN 5
#define I2C0_BAUDRATE 400000

i2c_inst_t *hardware_init_i2c0(void)
{
    i2c_init(i2c0, I2C0_BAUDRATE);
    gpio_set_function(I2C0_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C0_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(I2C0_SDA_PIN);
    gpio_pull_up(I2C0_SCL_PIN);
    return i2c0;
}
