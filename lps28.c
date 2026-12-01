#include "lps28.h"

#include <stddef.h>

#include "pico/stdlib.h"

#define LPS28_ADDRESS 0x5C
#define LPS28_WHO_AM_I 0x0F
#define LPS28_CTRL_REG1 0x10
#define LPS28_CTRL_REG2 0x11
#define LPS28_STATUS 0x27
#define LPS28_PRESS_OUT_XL 0x28
#define LPS28_WHO_AM_I_VALUE 0xB4
#define LPS28_PRESSURE_READY 0x01

static bool write_register(lps28_t *sensor, uint8_t reg, uint8_t value)
{
    uint8_t data[] = {reg, value};
    return i2c_write_blocking(sensor->i2c,
                              sensor->address,
                              data,
                              sizeof(data),
                              false) == (int)sizeof(data);
}

static bool read_registers(lps28_t *sensor,
                           uint8_t reg,
                           uint8_t *data,
                           size_t length)
{
    if (i2c_write_blocking(sensor->i2c,
                           sensor->address,
                           &reg,
                           1,
                           true) != 1) {
        return false;
    }

    return i2c_read_blocking(sensor->i2c,
                             sensor->address,
                             data,
                             length,
                             false) == (int)length;
}

bool lps28_init(lps28_t *sensor,
                i2c_inst_t *i2c,
                uint8_t sda_gpio,
                uint8_t scl_gpio,
                uint32_t baud_rate)
{
    if (sensor == NULL || i2c == NULL) {
        return false;
    }

    sensor->i2c = i2c;
    sensor->address = LPS28_ADDRESS;

    i2c_init(sensor->i2c, baud_rate);
    gpio_set_function(sda_gpio, GPIO_FUNC_I2C);
    gpio_set_function(scl_gpio, GPIO_FUNC_I2C);
    gpio_pull_up(sda_gpio);
    gpio_pull_up(scl_gpio);

    uint8_t who_am_i;
    if (!read_registers(sensor, LPS28_WHO_AM_I, &who_am_i, 1) ||
        who_am_i != LPS28_WHO_AM_I_VALUE) {
        return false;
    }

    // Use 1 Hz output data rate and the default 1/4096 hPa per LSB range.
    return write_register(sensor, LPS28_CTRL_REG2, 0x00) &&
           write_register(sensor, LPS28_CTRL_REG1, 0x10);
}

bool lps28_is_pressure_ready(lps28_t *sensor, bool *ready)
{
    if (sensor == NULL || ready == NULL) {
        return false;
    }

    uint8_t status;
    if (!read_registers(sensor, LPS28_STATUS, &status, 1)) {
        return false;
    }

    *ready = (status & LPS28_PRESSURE_READY) != 0;
    return true;
}

bool lps28_read_pressure_centi_pa(lps28_t *sensor, uint32_t *pressure_centi_pa)
{
    if (sensor == NULL || pressure_centi_pa == NULL) {
        return false;
    }

    uint8_t pressure_bytes[3];
    if (!read_registers(sensor,
                        LPS28_PRESS_OUT_XL,
                        pressure_bytes,
                        sizeof(pressure_bytes))) {
        return false;
    }

    // Pressure is a 24-bit little-endian value, with 1 LSB = 1/4096 hPa.
    uint32_t raw_pressure = (uint32_t)pressure_bytes[0]
                          | ((uint32_t)pressure_bytes[1] << 8)
                          | ((uint32_t)pressure_bytes[2] << 16);

    // Convert to hundredths of Pa, rounding to the nearest 0.01 Pa.
    *pressure_centi_pa =
        ((uint64_t)raw_pressure * 10000U + 2048U) / 4096U;
    return true;
}
