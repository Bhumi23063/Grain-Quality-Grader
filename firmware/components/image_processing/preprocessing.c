#include "image_processing.h"
#include <stdlib.h>
#include <string.h>

uint8_t image_calculate_threshold(
    const uint8_t *image,
    size_t length)
{
    if (image == NULL || length == 0)
        return 0;

    uint32_t histogram[256] = {0};

    for (size_t i = 0; i < length; i++)
        histogram[image[i]]++;

    uint64_t total_sum = 0;

    for (int i = 0; i < 256; i++)
        total_sum += (uint64_t)i * histogram[i];

    uint64_t background_sum = 0;
    uint32_t background_weight = 0;
    double max_variance = 0;
    uint8_t threshold = 0;

    for (int i = 0; i < 256; i++)
    {
        background_weight += histogram[i];

        if (background_weight == 0)
            continue;

        uint32_t foreground_weight =
            (uint32_t)length - background_weight;

        if (foreground_weight == 0)
            break;

        background_sum += (uint64_t)i * histogram[i];

        double background_mean =
            (double)background_sum / background_weight;

        double foreground_mean =
            (double)(total_sum - background_sum) /
            foreground_weight;

        double difference =
            background_mean - foreground_mean;

        double variance =
            (double)background_weight *
            foreground_weight *
            difference * difference;

        if (variance > max_variance)
        {
            max_variance = variance;
            threshold = (uint8_t)i;
        }
    }

    return threshold;
}

esp_err_t image_preprocess(
    const uint8_t *input,
    uint8_t *output,
    uint16_t width,
    uint16_t height)
{
    if (input == NULL || output == NULL ||
        width == 0 || height == 0)
        return ESP_ERR_INVALID_ARG;

    size_t total_pixels = (size_t)width * height;

    uint8_t threshold =
        image_calculate_threshold(input, total_pixels);

    for (size_t i = 0; i < total_pixels; i++)
    {
        output[i] =
            (input[i] > threshold) ? 255 : 0;
    }

    return ESP_OK;
}
