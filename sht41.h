#ifndef SHT41_H
#define SHT41_H

#include <stdbool.h>
#include <stdint.h>

#include "hardware/i2c.h"

#define SHT41_I2C_ADDRESS 0x44

typedef struct {
    double temperature;
    uint8_t humidity;
} sht41_readings;

/**
 * SHT41へ高精度測定を依頼し、CRC検証済みの温湿度を取得する。
 * 引数: i2cは使用するI2Cインスタンス、outは取得結果の格納先。
 * 戻り値: 測定送信、読出し、CRC検証がすべて成功した場合はtrue。
 */
bool sht41_read(i2c_inst_t *i2c, sht41_readings *out);

#endif
