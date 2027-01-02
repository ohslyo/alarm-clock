#include "sht41_math.h"

/*
 * 目的: SHT41の通信仕様に従うCRC-8を計算する。
 * 引数: dataは計算対象、lengthは対象バイト数。
 * 戻り値: CRC-8の計算結果。
 * 処理の先頭: SHT41仕様の初期値0xFFを設定し、各バイトへ多項式0x31を適用する。
 */
uint8_t sht41_crc8(const uint8_t *data, size_t length)
{
    /* SHT41の通信仕様に合わせ、初期値0xFFで各ビットへ多項式0x31を適用する。 */
    uint8_t crc = 0xFF;

    /* 目的: 各入力バイトについてCRC状態を更新する。 */
    for (size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        /* 目的: 各ビットへSHT41仕様の多項式を適用する。 */
        for (unsigned int bit = 0; bit < 8; ++bit) {
            /* 目的: 最上位ビットに応じて多項式をXORする。 */
            if ((crc & 0x80U) != 0) {
                crc = (uint8_t)((crc << 1) ^ 0x31U);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }

    return crc;
}

/*
 * 目的: センサ応答のデータと期待CRCが一致するか検査する。
 * 引数: dataは応答データ、lengthはデータ長、expectedは応答に含まれるCRC。
 * 戻り値: 一致ならtrue。
 * 処理の先頭: 同じCRC計算経路を使い、実装差による検証誤りを防ぐ。
 */
bool sht41_verify_crc(const uint8_t *data, size_t length, uint8_t expected)
{
    return sht41_crc8(data, length) == expected;
}

/*
 * 目的: SHT41の16ビット生温度を摂氏へ変換する。
 * 引数: rawはセンサが返した温度値。
 * 戻り値: 摂氏温度。
 * 処理の先頭: センサ仕様のオフセットと倍率を適用する。
 */
double sht41_raw_to_temperature(uint16_t raw)
{
    return -45.0 + 175.0 * (double)raw / 65535.0;
}

/*
 * 目的: SHT41の16ビット生湿度を表示可能な整数パーセントへ変換する。
 * 引数: rawはセンサが返した湿度値。
 * 戻り値: 0から100に丸めた湿度。
 * 処理の先頭: センサ式を適用し、端値による範囲外を補正する。
 */
uint8_t sht41_raw_to_humidity(uint16_t raw)
{
    double humidity = -6.0 + 125.0 * (double)raw / 65535.0;

    /* センサ式の端値では式だけでは範囲外になり得るため、表示可能な湿度0～100へ正規化する。 */
    /* 目的: 負の湿度を表示可能な最小値へ補正する。 */
    if (humidity < 0.0) {
        humidity = 0.0;
    /* 目的: 上限を超える湿度を表示可能な最大値へ補正する。 */
    } else if (humidity > 100.0) {
        humidity = 100.0;
    }

    /* 文字列表示は整数湿度なので、整数への変換前に四捨五入する。 */
    humidity += 0.5;

    /* 目的: uint8_tの格納上限を超えないよう最終的な上限を保証する。 */
    if (humidity > 255.0) {
        return 255;
    }

    return (uint8_t)humidity;
}
