#include <stdlib.h>
#include <stdint.h>

#include "esp_err.h"
#include "esp_camera.h"
#include "img_converters.h"

/*
 * Convert JPEG camera image into grayscale image.
 */
esp_err_t jpeg_to_grayscale(
    camera_fb_t *frame,
    uint8_t *grayscale,
    size_t grayscale_size)
{
    if (frame == NULL || grayscale == NULL)
        return ESP_ERR_INVALID_ARG;

    if (frame->format != PIXFORMAT_JPEG)
        return ESP_ERR_INVALID_ARG;

    size_t width = frame->width;
    size_t height = frame->height;

    if (width == 0 || height == 0 ||
        width > SIZE_MAX / height)
        return ESP_ERR_INVALID_SIZE;

    size_t pixels = width * height;

    if (pixels > SIZE_MAX / 3 ||
        grayscale_size < pixels)
        return ESP_ERR_INVALID_SIZE;

    uint8_t *rgb = malloc(pixels * 3);

    if (rgb == NULL)
        return ESP_ERR_NO_MEM;

    bool success = fmt2rgb888(
        frame->buf,
        frame->len,
        frame->format,
        rgb
    );

    if (!success)
    {
        free(rgb);
        return ESP_FAIL;
    }

    for (size_t i = 0; i < pixels; i++)
    {
        uint8_t r = rgb[i * 3];
        uint8_t g = rgb[i * 3 + 1];
        uint8_t b = rgb[i * 3 + 2];

        grayscale[i] =
            (uint8_t)((r + g + b) / 3);
    }

    free(rgb);

    return ESP_OK;
}
