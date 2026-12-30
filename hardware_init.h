#ifndef HARDWARE_INIT_H
#define HARDWARE_INIT_H

#include "hardware/i2c.h"

/**
 * I2C0と共有ピンを初期化する。
 * 引数: なし。
 * 戻り値: 初期化済みのI2C0インスタンス。
 */
i2c_inst_t *hardware_init_i2c0(void);

#endif
