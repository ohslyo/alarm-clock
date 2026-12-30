#include "sht41.h"

#include "pico/stdlib.h"

#include "sht41_math.h"

#define SHT41_MEASURE_HIGH_PRECISION 0xFD
#define SHT41_RESPONSE_LENGTH 6

bool sht41_read(i2c_inst_t *i2c, sht41_readings *out)
{
    /* コマンドと応答を固定配列で扱い、応答の各データとCRCを同じ並びで検証する。 */
    uint8_t command = SHT41_MEASURE_HIGH_PRECISION;
    uint8_t response[SHT41_RESPONSE_LENGTH];

    if (out == NULL || i2c == NULL) {
        return false;
    }

    if (i2c_write_blocking(i2c, SHT41_I2C_ADDRESS, &command, sizeof(command), false) !=
        (int)sizeof(command)) {
        return false;
    }

    /* 高精度測定コマンドは応答生成に時間を要するため、センサ仕様の待機時間を確保する。 */
    sleep_ms(10);

    if (i2c_read_blocking(i2c, SHT41_I2C_ADDRESS, response, sizeof(response), false) !=
        (int)sizeof(response)) {
        return false;
    }

    /* 温度と湿度はそれぞれ独立にCRC検証し、一方でも破損している測定は表示へ渡さない。 */
    if (!sht41_verify_crc(&response[0], 2, response[2]) ||
        !sht41_verify_crc(&response[3], 2, response[5])) {
        return false;
    }

    const uint16_t temperature_raw =
        (uint16_t)((uint16_t)response[0] << 8U) | (uint16_t)response[1];
    const uint16_t humidity_raw =
        (uint16_t)((uint16_t)response[3] << 8U) | (uint16_t)response[4];

    out->temperature = sht41_raw_to_temperature(temperature_raw);
    out->humidity = sht41_raw_to_humidity(humidity_raw);
    return true;
}
