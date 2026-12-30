#include "pico/stdlib.h"

#include "oled.h"

int main()
{
    if (!oled_init()) {
        return -1;
    }

    oled_clear();
    oled_draw_string(52, 28, "test");
    if (!oled_display()) {
        return -1;
    }

    while (true) {
        tight_loop_contents();
    }
}
