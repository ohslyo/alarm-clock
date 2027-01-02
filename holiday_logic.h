#ifndef HOLIDAY_LOGIC_H
#define HOLIDAY_LOGIC_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HOLIDAY_DATE_LENGTH 11
#define HOLIDAY_MAX_DATES 64

/**
 * JSONからYYYY-MM-DD形式の日付文字列を抽出する。
 */
bool holiday_extract_dates(const char *json, size_t length,
                           char dates[][HOLIDAY_DATE_LENGTH],
                           size_t capacity, size_t *count);

/**
 * 指定日が祝日データに含まれるか判定する。
 */
bool holiday_is_today(const char dates[][HOLIDAY_DATE_LENGTH], size_t count,
                      const char today[HOLIDAY_DATE_LENGTH]);

/**
 * 指定日より後の次祝日までの日数を返す。次祝日がない場合は-1。
 */
int holiday_days_until_next(const char dates[][HOLIDAY_DATE_LENGTH],
                            size_t count,
                            const char today[HOLIDAY_DATE_LENGTH],
                            char next_date[HOLIDAY_DATE_LENGTH]);

#ifdef __cplusplus
}
#endif

#endif
