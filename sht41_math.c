#include "sht41_math.h"

uint8_t sht41_crc8(const uint8_t *data, size_t length)
{
    /* SHT41の通信仕様に合わせ、初期値0xFFで各ビットへ多項式0x31を適用する。 */
    uint8_t crc = 0xFF;

    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (unsigned int bit = 0; bit < 8; ++bit) {
            if ((crc & 0x80U) != 0) {
                crc = (uint8_t)((crc << 1) ^ 0x31U);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }

    return crc;
}

bool sht41_verify_crc(const uint8_t *data, size_t length, uint8_t expected)
{
    return sht41_crc8(data, length) == expected;
}

double sht41_raw_to_temperature(uint16_t raw)
{
    return -45.0 + 175.0 * (double)raw / 65535.0;
}

uint8_t sht41_raw_to_humidity(uint16_t raw)
{
    double humidity = -6.0 + 125.0 * (double)raw / 65535.0;

    /* センサ式の端値では式だけでは範囲外になり得るため、表示可能な湿度0～100へ正規化する。 */
    if (humidity < 0.0) {
        humidity = 0.0;
    } else if (humidity > 100.0) {
        humidity = 100.0;
    }

    /* 文字列表示は整数湿度なので、整数への変換前に四捨五入する。 */
    humidity += 0.5;

    if (humidity > 255.0) {
        return 255;
    }

    return (uint8_t)humidity;
}
