#ifndef IMAGE_PROCESSING_H
#define IMAGE_PROCESSING_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

/* Convert grayscale image into binary image */
esp_err_t image_preprocess(
    const uint8_t *input,
    uint8_t *output,
    uint16_t width,
    uint16_t height
);

/* Calculate automatic threshold using Otsu's method */
uint8_t image_calculate_threshold(
    const uint8_t *image,
    size_t length
);

#endif
