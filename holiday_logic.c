#include "holiday_logic.h"

#include <stdint.h>
#include <string.h>

/*
 * 目的: 固定長文字列がYYYY-MM-DD形式か検査し、数値部分を分解する。
 * 引数: textは10文字の候補、year/month/dayは抽出先。
 * 戻り値: 書式と月日の範囲が妥当ならtrue。
 * 処理の先頭: 数値変換前に区切り文字と桁の位置を検査し、不正な文字による誤変換を防ぐ。
 */
static bool parse_date(const char *text, int *year, int *month, int *day)
{
    /* 目的: 固定桁の数字と区切り文字を先に検査し、不正文字の数値変換を防ぐ。 */
    if (text[0] < '0' || text[0] > '9' ||
        text[1] < '0' || text[1] > '9' ||
        text[2] < '0' || text[2] > '9' ||
        text[3] < '0' || text[3] > '9' ||
        text[4] != '-' || text[7] != '-' ||
        text[5] < '0' || text[5] > '9' ||
        text[6] < '0' || text[6] > '9' ||
        text[8] < '0' || text[8] > '9' ||
        text[9] < '0' || text[9] > '9') {
        return false;
    }

    *year = (text[0] - '0') * 1000 + (text[1] - '0') * 100 +
            (text[2] - '0') * 10 + (text[3] - '0');
    *month = (text[5] - '0') * 10 + (text[6] - '0');
    *day = (text[8] - '0') * 10 + (text[9] - '0');
    return *month >= 1 && *month <= 12 && *day >= 1 && *day <= 31;
}

/*
 * 目的: グレゴリオ暦の閏年判定を提供する。
 * 引数: yearは判定対象の年。
 * 戻り値: 閏年ならtrue。
 * 処理の先頭: 4年・100年・400年の規則を順に適用する。
 */
static bool is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

/*
 * 目的: 指定年月の日数を返し、年またぎ計算の基礎にする。
 * 引数: yearは年、monthは1から12の月。
 * 戻り値: 指定月の日数。
 * 処理の先頭: 基本日数表を参照し、2月だけ閏年判定で補正する。
 */
static int days_in_month(int year, int month)
{
    static const int days[] = {0, 31, 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    int result = days[month];
    /* 目的: 2月だけ閏年規則で日数を補正する。 */
    if (month == 2 && is_leap_year(year)) {
        result++;
    }
    return result;
}

/*
 * 目的: 日付文字列が実在する暦日か検査する。
 * 引数: textはYYYY-MM-DD形式の文字列。
 * 戻り値: 書式と実在性が妥当ならtrue。
 * 処理の先頭: 書式解析を先に行い、その結果を月末判定へ渡す。
 */
static bool valid_date(const char *text)
{
    int year;
    int month;
    int day;
    return parse_date(text, &year, &month, &day) &&
           day <= days_in_month(year, month);
}

/*
 * 目的: 日付を比較可能な連続した日序数へ変換する。
 * 引数: textは検証済みのYYYY-MM-DD文字列。
 * 戻り値: 年1月1日を基準にした経過日序数。
 * 処理の先頭: 年ごとの閏年を加算し、月またぎでも同じ基準で比較できる値を作る。
 */
static int64_t ordinal(const char *text)
{
    int year;
    int month;
    int day;
    int64_t total = 0;
    int i;

    parse_date(text, &year, &month, &day);
    /* 目的: 対象年より前の全年の日数を加算し、年またぎ比較の基準を作る。 */
    for (i = 1; i < year; i++) {
        total += is_leap_year(i) ? 366 : 365;
    }
    /* 目的: 対象月より前の月の日数を加算し、月内の位置へ進める。 */
    for (i = 1; i < month; i++) {
        total += days_in_month(year, i);
    }
    return total + day;
}

/*
 * 目的: JSON内の引用符で囲まれた実在する日付を抽出する。
 * 引数: jsonは応答本文、lengthは本文長、datesは出力先、capacityは格納上限、countは抽出件数。
 * 戻り値: 1件以上抽出できた場合はtrue。
 * 処理の先頭: 出力引数を初期化し、呼び出し側が失敗時に古い件数を使わないようにする。
 */
bool holiday_extract_dates(const char *json, size_t length,
                           char dates[][HOLIDAY_DATE_LENGTH],
                           size_t capacity, size_t *count)
{
    size_t i;
    size_t found = 0;

    /* 目的: 件数出力先がない場合は抽出結果を安全に返せないため拒否する。 */
    if (count == NULL) {
        return false;
    }
    *count = 0;
    /* 目的: 入力または出力が無効ならデータ破損を防ぐため抽出しない。 */
    if (json == NULL || dates == NULL || capacity == 0) {
        return false;
    }

    /* 目的: 10文字の日付候補を本文全体から順に探索する。 */
    for (i = 0; i + HOLIDAY_DATE_LENGTH <= length; i++) {
        /* 目的: 引用符で囲まれた実在する日付だけを祝日候補として採用する。 */
        if (json[i] == '"' && valid_date(&json[i + 1]) &&
            i + HOLIDAY_DATE_LENGTH < length &&
            json[i + HOLIDAY_DATE_LENGTH] == '"') {
            /* 目的: 出力上限内だけ書き込み、抽出件数は上限超過を含めて記録する。 */
            if (found < capacity) {
                memcpy(dates[found], &json[i + 1], HOLIDAY_DATE_LENGTH - 1);
                dates[found][HOLIDAY_DATE_LENGTH - 1] = '\0';
            }
            found++;
        }
    }
    *count = found;
    return found > 0 && found <= capacity;
}

/*
 * 目的: 指定日が祝日一覧に含まれるか判定する。
 * 引数: datesは祝日一覧、countは件数、todayは判定対象日。
 * 戻り値: 一致する祝日があればtrue。
 * 処理の先頭: 対象日を検証し、不正な文字列で配列検索を開始しない。
 */
bool holiday_is_today(const char dates[][HOLIDAY_DATE_LENGTH], size_t count,
                      const char today[HOLIDAY_DATE_LENGTH])
{
    size_t i;
    /* 目的: 不正な基準日なら配列検索せずfalseを返す。 */
    if (today == NULL || !valid_date(today)) {
        return false;
    }
    /* 目的: 全祝日と基準日を順に比較する。 */
    for (i = 0; i < count; i++) {
        /* 目的: 一致した祝日を見つけた時点でtrueを返す。 */
        if (strcmp(dates[i], today) == 0) {
            return true;
        }
    }
    return false;
}

/*
 * 目的: 指定日より後で最も近い祝日までの日数と日付を求める。
 * 引数: datesは祝日一覧、countは件数、todayは基準日、next_dateは次祝日の出力先。
 * 戻り値: 次祝日までの日数。次祝日がない、または基準日が不正なら-1。
 * 処理の先頭: 基準日を検証し、比較不能な入力で年またぎ検索を開始しない。
 */
int holiday_days_until_next(const char dates[][HOLIDAY_DATE_LENGTH],
                            size_t count,
                            const char today[HOLIDAY_DATE_LENGTH],
                            char next_date[HOLIDAY_DATE_LENGTH])
{
    size_t i;
    int64_t today_ordinal;
    int64_t best_ordinal = 0;
    size_t best_index = count;

    /* 目的: 不正な基準日なら次祝日探索を開始しない。 */
    if (today == NULL || !valid_date(today)) {
        return -1;
    }
    today_ordinal = ordinal(today);
    /* 目的: 全祝日候補を基準日より後の最短候補として比較する。 */
    for (i = 0; i < count; i++) {
        /* 目的: 不正な祝日文字列を比較対象から除外する。 */
        int64_t candidate;
        if (!valid_date(dates[i])) {
            continue;
        }
        candidate = ordinal(dates[i]);
        /* 目的: 基準日より後の候補だけを保持し、より近い祝日へ更新する。 */
        if (candidate > today_ordinal &&
            (best_index == count || candidate < best_ordinal)) {
            best_index = i;
            best_ordinal = candidate;
        }
    }
    /* 目的: 候補がない場合は日数を算出せず-1を返す。 */
    if (best_index == count) {
        return -1;
    }
    /* 目的: 出力先がある場合だけ次祝日文字列をコピーする。 */
    if (next_date != NULL) {
        memcpy(next_date, dates[best_index], HOLIDAY_DATE_LENGTH);
    }
    return (int)(best_ordinal - today_ordinal);
}
