#include <gtest/gtest.h>

#include "clock_time.h"

/* 目的: JST境界の前後で年月日変換が正しいことを確認する。引数: テスト名。戻り値: テスト結果。 */
TEST(ClockTime, ConvertsUtcAcrossJstDateBoundary) {
    clock_time value = {};

    ASSERT_TRUE(clock_time_from_epoch(clock_time_to_jst(86400ULL - 1U), &value));
    EXPECT_EQ(value.year, 1970);
    EXPECT_EQ(value.month, 1);
    EXPECT_EQ(value.day, 2);
    EXPECT_EQ(value.hour, 8);
    EXPECT_EQ(value.minute, 59);
    EXPECT_EQ(value.second, 59);
}

/* 目的: 閏年日と曜日計算を確認する。引数: テスト名。戻り値: テスト結果。 */
TEST(ClockTime, HandlesLeapYearDateAndWeekday) {
    clock_time value = {};

    ASSERT_TRUE(clock_time_from_epoch(clock_time_to_jst(951782400ULL), &value));
    EXPECT_EQ(value.year, 2000);
    EXPECT_EQ(value.month, 2);
    EXPECT_EQ(value.day, 29);
    EXPECT_EQ(value.weekday, 2);
}

/* 目的: 日付と時刻の表示形式を確認する。引数: テスト名。戻り値: テスト結果。 */
TEST(ClockTime, FormatsDateAndTime) {
    clock_time value = {2026, 12, 30, 15, 4, 5, 3};
    char date[32];
    char time[32];

    ASSERT_TRUE(clock_time_format_date(&value, date, sizeof(date)));
    ASSERT_TRUE(clock_time_format_time(&value, time, sizeof(time)));
    EXPECT_STREQ(date, "2026/12/30(Wed)");
    EXPECT_STREQ(time, "15:04:05");
}

/* 目的: 基準時刻へ経過マイクロ秒を加算し、ループ処理時間に依存しないことを確認する。 */
TEST(ClockTime, AddsElapsedMonotonicTimeToBase) {
    const uint64_t base = clock_time_to_jst(1767225600ULL);

    EXPECT_EQ(clock_time_add_elapsed(base, 0ULL), base);
    EXPECT_EQ(clock_time_add_elapsed(base, 61ULL * 1000000ULL), base + 61ULL);
}

/* 目的: 表示更新を次の整数秒境界へ揃える待ち時間を確認する。 */
TEST(ClockTime, CalculatesMicrosecondsUntilNextSecond) {
    EXPECT_EQ(clock_time_microseconds_until_next_second(123ULL * 1000000ULL),
              1000000ULL);
    EXPECT_EQ(clock_time_microseconds_until_next_second(
                  123ULL * 1000000ULL + 250000ULL),
              750000ULL);
    EXPECT_EQ(clock_time_microseconds_until_next_second(
                  123ULL * 1000000ULL + 999999ULL),
              1ULL);
}
