#include <gtest/gtest.h>

#include "clock_time.h"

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

TEST(ClockTime, HandlesLeapYearDateAndWeekday) {
    clock_time value = {};

    ASSERT_TRUE(clock_time_from_epoch(clock_time_to_jst(951782400ULL), &value));
    EXPECT_EQ(value.year, 2000);
    EXPECT_EQ(value.month, 2);
    EXPECT_EQ(value.day, 29);
    EXPECT_EQ(value.weekday, 2);
}

TEST(ClockTime, FormatsDateAndTime) {
    clock_time value = {2026, 12, 30, 15, 4, 5, 3};
    char date[32];
    char time[32];

    ASSERT_TRUE(clock_time_format_date(&value, date, sizeof(date)));
    ASSERT_TRUE(clock_time_format_time(&value, time, sizeof(time)));
    EXPECT_STREQ(date, "2026/12/30(Wed)");
    EXPECT_STREQ(time, "15:04:05");
}
