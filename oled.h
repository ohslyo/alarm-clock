#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hardware/i2c.h"

#define OLED_I2C_ADDRESS 0x3C
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

/**
 * 初期化済みI2CバスへOLEDの表示コマンドを送って初期化する。
 * 引数: i2cは共有I2Cバスのインスタンス。
 * 戻り値: 初期化と初期コマンド送信が成功した場合はtrue。
 */
bool oled_init(i2c_inst_t *i2c);

/**
 * フレームバッファを消去する。
 * 引数: なし。
 * 戻り値: なし。
 */
void oled_clear(void);

/**
 * フレームバッファへ文字列を描画する。
 * 引数: xはピクセル単位の左端、yはピクセル単位の上端、textはASCII文字列。
 * 戻り値: なし。textがNULLの場合は何も描画しない。
 */
void oled_draw_string(size_t x, size_t y, const char *text);

/**
 * フレームバッファをOLEDへ転送して表示を更新する。
 * 引数: なし。
 * 戻り値: 全ページの転送と表示開始コマンドが成功した場合はtrue。
 */
bool oled_display(void);

#endif
