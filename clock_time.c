#include "clock_time.h"

#include <stdio.h>

#define SECONDS_PER_DAY 86400ULL
#define JST_OFFSET_SECONDS 32400ULL

/*
 * 目的: UNIXエポック日数を年月日へ変換する。
 * 引数: daysはエポック起点からの日数、year/month/dayは変換出力先。
 * 戻り値: 年月日の計算が完了した場合はtrue。
 * 処理の先頭: 400年周期へ正規化し、閏年を含む暦計算を安定させる。
 */
static bool civil_from_days(int64_t days, int *year, unsigned int *month,
                            unsigned int *day)
{
    const int64_t adjusted = days + 719468;
    const int64_t era = adjusted >= 0 ? adjusted / 146097 : (adjusted - 146096) / 146097;
    const unsigned int day_of_era =
        (unsigned int)(adjusted - era * 146097);
    const unsigned int year_of_era =
        (day_of_era - day_of_era / 1460 + day_of_era / 36524 -
         day_of_era / 146096) /
        365;
    int calculated_year = (int)(year_of_era + era * 400);
    const unsigned int day_of_year =
        day_of_era - (365U * year_of_era + year_of_era / 4 -
                      year_of_era / 100);
    const unsigned int month_prime =
        (5U * day_of_year + 2U) / 153U;

    *month = month_prime + (month_prime < 10 ? 3 : (unsigned int)-9);
    calculated_year += (*month <= 2);
    *day = day_of_year - (153U * month_prime + 2U) / 5U + 1U;
    *year = calculated_year;
    return true;
}

/*
 * 目的: UTCエポック秒へ日本標準時の9時間を加算する。
 * 引数: utc_secondsはUTCエポック秒。
 * 戻り値: 日本標準時のエポック秒。
 * 処理の先頭: 固定オフセットを加算し、以降の日付変換をJST基準で行えるようにする。
 */
uint64_t clock_time_to_jst(uint64_t utc_seconds)
{
    return utc_seconds + JST_OFFSET_SECONDS;
}

/*
 * 目的: 基準時刻へ単調経過時間を加算し、ループ回数に依存しない時刻を得る。
 * 引数: base_secondsは基準エポック秒、elapsed_microsecondsは基準時刻からの経過時間。
 * 戻り値: 経過時間を加算したエポック秒。
 * 処理の先頭: マイクロ秒を秒へ変換して基準時刻へ加算する。
 */
uint64_t clock_time_add_elapsed(uint64_t base_seconds,
                                uint64_t elapsed_microseconds)
{
    return base_seconds + elapsed_microseconds / 1000000ULL;
}

/*
 * 目的: UTCマイクロ秒を次の秒境界へ揃えるための待ち時間を算出する。
 * 引数: epoch_microsecondsはUTCエポックマイクロ秒。
 * 戻り値: 次の秒境界までのマイクロ秒。
 * 処理の先頭: 秒内の余りを除いた次の整数秒までの距離を返す。
 */
uint64_t clock_time_microseconds_until_next_second(
    uint64_t epoch_microseconds)
{
    const uint64_t microseconds_in_second =
        epoch_microseconds % 1000000ULL;

    return microseconds_in_second == 0ULL
               ? 1000000ULL
               : 1000000ULL - microseconds_in_second;
}

/*
 * 目的: エポック秒を日付、時刻、曜日を含む構造体へ変換する。
 * 引数: epoch_secondsは変換対象、outは変換結果の出力先。
 * 戻り値: 出力先が有効で変換できた場合はtrue。
 * 処理の先頭: 出力先を検証し、不正なポインタへの書き込みを防ぐ。
 */
bool clock_time_from_epoch(uint64_t epoch_seconds, clock_time *out)
{
    /* 目的: 出力先がない場合は構造体へ書き込まず失敗を返す。 */
    if (out == NULL) {
        return false;
    }

    const uint64_t day_index = epoch_seconds / SECONDS_PER_DAY;
    const uint64_t seconds_in_day = epoch_seconds % SECONDS_PER_DAY;
    int year = 0;
    unsigned int month = 0;
    unsigned int day = 0;

    civil_from_days((int64_t)day_index, &year, &month, &day);

    out->year = year;
    out->month = month;
    out->day = day;
    out->hour = (unsigned int)(seconds_in_day / 3600U);
    out->minute = (unsigned int)((seconds_in_day % 3600U) / 60U);
    out->second = (unsigned int)(seconds_in_day % 60U);
    out->weekday = (unsigned int)((day_index + 4U) % 7U);
    return true;
}

/*
 * 目的: 変換済み時刻を画面用の日付文字列へ整形する。
 * 引数: valueは時刻、bufferは出力先、sizeは出力先サイズ。
 * 戻り値: 書式化に成功した場合はtrue。
 * 処理の先頭: 値と出力先を検証し、不正な曜日や短いバッファでの処理を防ぐ。
 */
bool clock_time_format_date(const clock_time *value, char *buffer, size_t size)
{
    static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed",
                                           "Thu", "Fri", "Sat"};

    /* 目的: 入力値と曜日範囲を検査し、不正な文字列化を防ぐ。 */
    if (value == NULL || buffer == NULL || value->weekday >= 7U) {
        return false;
    }

    return snprintf(buffer, size, "%04d/%02u/%02u(%s)", value->year,
                    value->month, value->day, weekdays[value->weekday]) > 0;
}

/*
 * 目的: 変換済み時刻を24時間制の時刻文字列へ整形する。
 * 引数: valueは時刻、bufferは出力先、sizeは出力先サイズ。
 * 戻り値: 書式化に成功した場合はtrue。
 * 処理の先頭: 出力引数を検証し、不正なポインタへの書き込みを防ぐ。
 */
bool clock_time_format_time(const clock_time *value, char *buffer, size_t size)
{
    /* 目的: 入力と出力ポインタを検査し、不正な書き込みを防ぐ。 */
    if (value == NULL || buffer == NULL) {
        return false;
    }

    return snprintf(buffer, size, "%02u:%02u:%02u", value->hour,
                    value->minute, value->second) > 0;
}
