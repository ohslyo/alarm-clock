#include "clock_time.h"

#include <stdio.h>

#define SECONDS_PER_DAY 86400ULL
#define JST_OFFSET_SECONDS 32400ULL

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

uint64_t clock_time_to_jst(uint64_t utc_seconds)
{
    return utc_seconds + JST_OFFSET_SECONDS;
}

bool clock_time_from_epoch(uint64_t epoch_seconds, clock_time *out)
{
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

bool clock_time_format_date(const clock_time *value, char *buffer, size_t size)
{
    static const char *const weekdays[] = {"Sun", "Mon", "Tue", "Wed",
                                           "Thu", "Fri", "Sat"};

    if (value == NULL || buffer == NULL || value->weekday >= 7U) {
        return false;
    }

    return snprintf(buffer, size, "%04d/%02u/%02u(%s)", value->year,
                    value->month, value->day, weekdays[value->weekday]) > 0;
}

bool clock_time_format_time(const clock_time *value, char *buffer, size_t size)
{
    if (value == NULL || buffer == NULL) {
        return false;
    }

    return snprintf(buffer, size, "%02u:%02u:%02u", value->hour,
                    value->minute, value->second) > 0;
}
