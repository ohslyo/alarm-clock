#ifndef SHT41_MATH_H
#define SHT41_MATH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 指定バイト列に対してSHT41形式のCRC-8を計算する。
 * 引数: dataは対象バイト列、lengthは対象バイト数。
 * 戻り値: 多項式0x31、初期値0xFFで計算したCRC-8。
 */
uint8_t sht41_crc8(const uint8_t *data, size_t length);

/**
 * 指定バイト列のCRC-8が期待値と一致するか確認する。
 * 引数: dataは対象バイト列、lengthは対象バイト数、expectedはセンサのCRCバイト。
 * 戻り値: 計算値とexpectedが一致する場合はtrue。
 */
bool sht41_verify_crc(const uint8_t *data, size_t length, uint8_t expected);

/**
 * SHT41の温度生値を温度へ変換する。
 * 引数: rawはセンサが返した16ビット温度生値。
 * 戻り値: -45 + 175 * raw / 65535で算出した温度。
 */
double sht41_raw_to_temperature(uint16_t raw);

/**
 * SHT41の湿度生値を整数湿度へ変換する。
 * 引数: rawはセンサが返した16ビット湿度生値。
 * 戻り値: 指定式で算出し四捨五入して0～100へ丸めた湿度。
 */
uint8_t sht41_raw_to_humidity(uint16_t raw);

#ifdef __cplusplus
}
#endif

#endif
