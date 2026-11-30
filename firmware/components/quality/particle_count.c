#include "particle_count.h"
#include <stdlib.h>
#include <stdint.h>

esp_err_t particle_count_detect(
    const uint8_t *binary_image,
    uint16_t width,
    uint16_t height,
    uint32_t min_area,
    uint32_t max_area,
    uint16_t *particle_count)
{
    if (binary_image == NULL ||
        particle_count == NULL ||
        width == 0 || height == 0 ||
        min_area == 0 || max_area < min_area)
    {
        return ESP_ERR_INVALID_ARG;
    }

    size_t total = (size_t)width * height;

    uint8_t *visited = calloc(total, sizeof(uint8_t));
    uint32_t *queue = malloc(total * sizeof(uint32_t));

    if (visited == NULL || queue == NULL)
    {
        free(visited);
        free(queue);
        return ESP_ERR_NO_MEM;
    }

    *particle_count = 0;

    for (size_t i = 0; i < total; i++)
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

        if (rear >= min_area && rear <= max_area)
        {
            if (*particle_count < UINT16_MAX)
                (*particle_count)++;
        }
    }

    free(visited);
    free(queue);

    return ESP_OK;
}
