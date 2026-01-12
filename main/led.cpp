#include "driver/gpio.h"

#define LED_GPIO GPIO_NUM_2

void led_init(void)
{
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_GPIO, 0);
}

void led_set(uint8_t state)
{
    gpio_set_level(LED_GPIO, state);
}
