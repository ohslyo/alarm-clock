#include "holiday_logic.h"

#include <gtest/gtest.h>

#include <cstring>

/* 目的: JSON内の祝日文字列を抽出する。引数: TESTマクロのテスト名。戻り値: テスト結果。 */
TEST(HolidayLogic, ExtractsDatesFromJson)
{
    const char json[] = "{\"2027-01-01\":\"元日\",\"2027-02-11\":\"建国記念の日\"}";
    char dates[4][HOLIDAY_DATE_LENGTH];
    size_t count = 0;

    ASSERT_TRUE(holiday_extract_dates(json, strlen(json), dates, 4, &count));
    EXPECT_EQ(count, 2U);
    EXPECT_STREQ(dates[0], "2027-01-01");
    EXPECT_STREQ(dates[1], "2027-02-11");
}

/* 目的: 指定日が祝日一覧に一致する判定を検証する。引数: TESTマクロのテスト名。戻り値: テスト結果。 */
TEST(HolidayLogic, DetectsTodayAsHoliday)
{
    const char dates[][HOLIDAY_DATE_LENGTH] = {"2027-01-01", "2027-02-11"};
    EXPECT_TRUE(holiday_is_today(dates, 2, "2027-01-01"));
    EXPECT_FALSE(holiday_is_today(dates, 2, "2027-01-02"));
}

/* 目的: 次祝日までの日数を検証する。引数: TESTマクロのテスト名。戻り値: テスト結果。 */
TEST(HolidayLogic, CalculatesDaysUntilNextHoliday)
{
    const char dates[][HOLIDAY_DATE_LENGTH] = {"2027-01-01", "2027-02-11"};
    char next[HOLIDAY_DATE_LENGTH] = {};

    EXPECT_EQ(holiday_days_until_next(dates, 2, "2027-01-01", next), 41);
    EXPECT_STREQ(next, "2027-02-11");
}

/* 目的: 年またぎの次祝日検索を検証する。引数: TESTマクロのテスト名。戻り値: テスト結果。 */
TEST(HolidayLogic, FindsHolidayAcrossYearBoundary)
{
    const char dates[][HOLIDAY_DATE_LENGTH] = {"2027-12-31", "2028-01-01"};
    char next[HOLIDAY_DATE_LENGTH] = {};

    EXPECT_EQ(holiday_days_until_next(dates, 2, "2027-12-30", next), 1);
    EXPECT_STREQ(next, "2027-12-31");
}

/* 目的: 次祝日がない場合の失敗値を検証する。引数: TESTマクロのテスト名。戻り値: テスト結果。 */
TEST(HolidayLogic, HandlesNoNextHoliday)
{
    const char dates[][HOLIDAY_DATE_LENGTH] = {"2027-01-01"};
    char next[HOLIDAY_DATE_LENGTH] = {};

    EXPECT_EQ(holiday_days_until_next(dates, 1, "2027-01-02", next), -1);
}

TEST(HolidayLogic, RejectsDatesBeyondCapacity)
{
    const char json[] = "{\"2027-01-01\":\"A\",\"2027-01-02\":\"B\",\"2027-01-03\":\"C\"}";
    char dates[2][HOLIDAY_DATE_LENGTH];
    size_t count = 0;

    EXPECT_FALSE(holiday_extract_dates(json, strlen(json), dates, 2, &count));
    EXPECT_EQ(count, 3U);
}
