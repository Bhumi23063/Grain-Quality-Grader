#ifndef IMAGE_PROCESSING_H
#define IMAGE_PROCESSING_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "esp_camera.h"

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
/* Identify individual connected grain regions */
esp_err_t image_segment_grains(
    const uint8_t *binary_image,
    uint8_t *segmented_image,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t *grain_count
);
esp_err_t jpeg_to_grayscale(
    camera_fb_t *frame,
    uint8_t *grayscale,
    size_t grayscale_size
);
#endif
