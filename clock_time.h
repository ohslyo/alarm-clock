#ifndef CLOCK_TIME_H
#define CLOCK_TIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int year;
    unsigned int month;
    unsigned int day;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
    unsigned int weekday;
} clock_time;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * UTCエポック秒へ日本標準時の9時間を加算する。
 * 引数: utc_secondsはSNTPが取得したUTCエポック秒。
 * 戻り値: 日本標準時へ変換したエポック秒。
 */
uint64_t clock_time_to_jst(uint64_t utc_seconds);

/**
 * 基準エポック秒へ経過マイクロ秒を加算する。
 * 引数: base_secondsは基準時刻、elapsed_microsecondsは基準時刻からの経過時間。
 * 戻り値: 経過時間を加算したエポック秒。
 */
uint64_t clock_time_add_elapsed(uint64_t base_seconds,
                                 uint64_t elapsed_microseconds);

/**
 * UTCマイクロ秒から次の秒境界までのマイクロ秒を返す。
 * 引数: epoch_microsecondsはUTCエポックマイクロ秒。
 * 戻り値: 次の秒境界までのマイクロ秒。
 */
uint64_t clock_time_microseconds_until_next_second(
    uint64_t epoch_microseconds);

/**
 * エポック秒を日付・曜日・時刻を含む構造体へ変換する。
 * 引数: epoch_secondsは変換対象のエポック秒。
 * 戻り値: 変換に成功した場合はtrue。
 */
bool clock_time_from_epoch(uint64_t epoch_seconds, clock_time *out);

/**
 * 日本時間の日付を指定形式へ整形する。
 * 引数: valueは変換済み時刻、bufferは出力先、sizeは出力先サイズ。
 * 戻り値: 書き込みに成功した場合はtrue。
 */
bool clock_time_format_date(const clock_time *value, char *buffer, size_t size);

/**
 * 日本時間の時刻を24時間制へ整形する。
 * 引数: valueは変換済み時刻、bufferは出力先、sizeは出力先サイズ。
 * 戻り値: 書き込みに成功した場合はtrue。
 */
bool clock_time_format_time(const clock_time *value, char *buffer, size_t size);

#ifdef __cplusplus
}
#endif

#endif
