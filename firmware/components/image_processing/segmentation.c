#include "image_processing.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "esp_heap_caps.h"

esp_err_t image_segment_grains(
    const uint8_t *binary_image,
    uint8_t *segmented_image,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint16_t *grain_count)
{
    if (binary_image == NULL ||
        segmented_image == NULL ||
        grain_count == NULL ||
        width == 0 || height == 0 ||
        min_area == 0)
    {
        return ESP_ERR_INVALID_ARG;
    }

    size_t total_pixels = (size_t)width * height;

    if (total_pixels > SIZE_MAX / sizeof(uint32_t))
        return ESP_ERR_INVALID_SIZE;

    uint8_t *visited = heap_caps_calloc(
        total_pixels,
        sizeof(uint8_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    uint32_t *queue = heap_caps_malloc(
        total_pixels * sizeof(uint32_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT
    );

    if (visited == NULL || queue == NULL)
    {
        free(visited);
        free(queue);
        return ESP_ERR_NO_MEM;
    }

    memset(segmented_image, 0, total_pixels);
    *grain_count = 0;

    for (size_t i = 0; i < total_pixels; i++)
    {
        if (binary_image[i] == 0 || visited[i])
            continue;

        size_t front = 0;
        size_t rear = 0;

        queue[rear++] = (uint32_t)i;
        visited[i] = 1;

        while (front < rear)
        {
            uint32_t current = queue[front++];

            int x = current % width;
            int y = current / width;

            for (int dy = -1; dy <= 1; dy++)
            {
                for (int dx = -1; dx <= 1; dx++)
                {
                    if (dx == 0 && dy == 0)
                        continue;

                    int nx = x + dx;
                    int ny = y + dy;

                    if (nx < 0 || nx >= width ||
                        ny < 0 || ny >= height)
                        continue;

                    uint32_t neighbor =
                        (uint32_t)ny * width + nx;

                    if (binary_image[neighbor] != 0 &&
                        !visited[neighbor])
                    {
                        visited[neighbor] = 1;
                        queue[rear++] = neighbor;
                    }
                }
            }
        }

        if (rear >= min_area)
        {
            for (size_t j = 0; j < rear; j++)
                segmented_image[queue[j]] = 255;

            if (*grain_count < UINT16_MAX)
                (*grain_count)++;
        }
    }

    free(visited);
    free(queue);

    return ESP_OK;
}
