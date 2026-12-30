#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

int main()
{
    if (cyw43_arch_init()) {
        return -1;
    }

    bool led_on = true;
    while (true) {
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, led_on);
        sleep_ms(500);
        led_on = !led_on;
    }
}
