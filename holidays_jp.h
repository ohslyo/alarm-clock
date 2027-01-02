#ifndef HOLIDAYS_JP_H
#define HOLIDAYS_JP_H

#include "holiday_logic.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * 祝日データ同期用クリティカルセクションを初期化する。
 * 引数: なし。
 * 戻り値: なし。
 */
void holidays_jp_init(void);

/**
 * 当年と翌年の祝日データを取得し、成功した年だけ反映する。
 * 戻り値は両年の取得が成功した場合のみtrue。
 */
bool holidays_jp_refresh(int current_year);

/**
 * 現在保持している祝日データへの読み取り専用参照を返す。
 */
const char (*holidays_jp_get_dates(size_t *count))[HOLIDAY_DATE_LENGTH];

#endif
