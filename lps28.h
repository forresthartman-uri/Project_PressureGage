#ifndef LPS28_H
#define LPS28_H

#include <stdbool.h>
#include <stdint.h>

#include "hardware/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    i2c_inst_t *i2c;
    uint8_t address;
} lps28_t;

bool lps28_init(lps28_t *sensor,
                i2c_inst_t *i2c,
                uint8_t sda_gpio,
                uint8_t scl_gpio,
                uint32_t baud_rate);

bool lps28_is_pressure_ready(lps28_t *sensor, bool *ready);

bool lps28_read_pressure_centi_pa(lps28_t *sensor, uint32_t *pressure_centi_pa);

#ifdef __cplusplus
}
#endif

#endif
