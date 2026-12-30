#include "pico/stdlib.h"

#include "hardware_init.h"
#include "oled.h"
#include "sht41.h"

#include <stdio.h>
#include <stdint.h>

static int32_t round_temperature_tenths(double temperature)
{
    /* 負数でも切り捨てではなく小数第1位へ丸めるため、符号に応じて0.5を加減する。 */
    if (temperature >= 0.0) {
        return (int32_t)(temperature * 10.0 + 0.5);
    }

    return (int32_t)(temperature * 10.0 - 0.5);
}

int main()
{
    stdio_init_all();

    /* 他の機器がバスを利用する前に共有I2C0を初期化し、ピン割り当てと初期化順をmainで明示する。 */
    i2c_inst_t *i2c0_bus = hardware_init_i2c0();

    /* OLEDの初期化に失敗した場合は、センサ表示を始めても回復不能なため起動を中止する。 */
    if (!oled_init(i2c0_bus)) {
        printf("OLED initialization failed\n");
        return -1;
    }

    /* センサを読む前に表示経路を確認できるよう、起動直後に固定文字列を表示する。 */
    oled_clear();
    oled_draw_string(8, 28, "starting");
    if (!oled_display()) {
        printf("starting display failed\n");
        return -1;
    }
    printf("starting\n");

    while (true) {
        sht41_readings readings;
        char temperature_text[24];
        char humidity_text[24];

        if (sht41_read(i2c0_bus, &readings)) {
            /* OLEDのフォントは小数点を表示できるため、浮動小数点printfに頼らず整数表現へ丸める。 */
            const int32_t temperature_tenths = round_temperature_tenths(readings.temperature);
            const int32_t temperature_integer = temperature_tenths / 10;
            const int32_t temperature_fraction =
                temperature_tenths < 0 ? -(temperature_tenths % 10) : temperature_tenths % 10;

            snprintf(temperature_text, sizeof(temperature_text), "%ld.%ldC",
                     (long)temperature_integer, (long)temperature_fraction);
            snprintf(humidity_text, sizeof(humidity_text), "%u%%", (unsigned int)readings.humidity);

            /* 同じフレームを更新してから一度に転送し、温度と湿度の表示がずれて見えるのを防ぐ。 */
            oled_clear();
            oled_draw_string(8, 16, temperature_text);
            oled_draw_string(8, 40, humidity_text);
            if (!oled_display()) {
                printf("temperature display failed\n");
                return -1;
            }
            printf("temperature=%ld.%ldC humidity=%u%%\n",
                   (long)(temperature_tenths / 10),
                   (long)(temperature_tenths < 0 ? -(temperature_tenths % 10)
                                                 : temperature_tenths % 10),
                   (unsigned int)readings.humidity);
        } else {
            /* センサ応答が失われても表示経路の確認を続けられるよう、エラー状態を固定表示する。 */
            oled_clear();
            oled_draw_string(8, 28, "sensor error");
            if (!oled_display()) {
                printf("sensor error display failed\n");
                return -1;
            }
            printf("sensor error\n");
        }

        /* センサの初回応答を含めて約1秒周期にするため、測定失敗時も同じ待機間隔を維持する。 */
        sleep_ms(1000);
    }
}
