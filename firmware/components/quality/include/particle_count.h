#ifndef PARTICLE_COUNT_H
#define PARTICLE_COUNT_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t particle_count_detect(
    const uint8_t *binary_image,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint32_t max_area,
    uint16_t *particle_count
);

#endif
