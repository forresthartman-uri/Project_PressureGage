#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "lps28.h"

int main()
{
    stdio_init_all();

    lps28_t pressure_sensor;
    if (!lps28_init(&pressure_sensor, i2c0, 16, 17, 100 * 1000)) {
        printf("LPS28 not found or failed to configure\n");
        while (true) {
            // Stop here so the error remains visible on the serial monitor.
            sleep_ms(1000);
        }
    }

    printf("LPS28 pressure (Pa):\n");

    while (true) {
        // Wait until the sensor reports that a new pressure sample is ready.
        bool pressure_ready;
        if (!lps28_is_pressure_ready(&pressure_sensor, &pressure_ready)) {
            printf("I2C error reading LPS28 status\n");
            sleep_ms(1000);
            continue;
        }

        if (!pressure_ready) {
            sleep_ms(100);
            continue;
        }

        uint32_t pressure_centi_pa;
        if (!lps28_read_pressure_centi_pa(&pressure_sensor, &pressure_centi_pa)) {
            printf("I2C error reading LPS28 pressure\n");
        } else {
            printf("%u.%02u\n",
                   (unsigned)(pressure_centi_pa / 100U),
                   (unsigned)(pressure_centi_pa % 100U));
        }

        sleep_ms(100);
    }
}
