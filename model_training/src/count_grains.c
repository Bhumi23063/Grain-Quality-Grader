#include "image_loader.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BRIGHTNESS_THRESHOLD 150U
#define MIN_COMPONENT_AREA 100U

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <image-file>\n", argv[0]);
        return 1;
    }

    RGBImage image;

    if (!image_load_rgb(argv[1], &image)) {
        fprintf(stderr, "Could not load image: %s\n", image_loader_error());
        return 1;
    }

    size_t width = (size_t)image.width;
    size_t height = (size_t)image.height;
    size_t total_pixels = width * height;

    uint8_t *mask = calloc(total_pixels, sizeof(*mask));
    size_t *queue = malloc(total_pixels * sizeof(*queue));

    if (mask == NULL || queue == NULL) {
        fprintf(stderr, "Could not allocate image-processing memory.\n");
        free(mask);
        free(queue);
        image_free(&image);
        return 1;
    }

    for (size_t i = 0; i < total_pixels; i++) {
        size_t offset = i * 3;
        unsigned int red = image.pixels[offset];
        unsigned int green = image.pixels[offset + 1];
        unsigned int blue = image.pixels[offset + 2];

        unsigned int brightness =
            (77U * red + 150U * green + 29U * blue) / 256U;

        if (brightness >= BRIGHTNESS_THRESHOLD) {
            mask[i] = 1;
        }
    }

    size_t grain_estimate = 0;
    size_t small_regions = 0;

    for (size_t start = 0; start < total_pixels; start++) {
        if (mask[start] == 0) {
            continue;
        }

        size_t head = 0;
        size_t tail = 0;
        size_t area = 0;

        mask[start] = 0;
        queue[tail++] = start;

        while (head < tail) {
            size_t current = queue[head++];
            size_t x = current % width;
            size_t y = current / width;
            area++;

            size_t min_x = (x == 0) ? 0 : x - 1;
            size_t max_x = (x + 1 < width) ? x + 1 : x;
            size_t min_y = (y == 0) ? 0 : y - 1;
            size_t max_y = (y + 1 < height) ? y + 1 : y;

            for (size_t ny = min_y; ny <= max_y; ny++) {
                for (size_t nx = min_x; nx <= max_x; nx++) {
                    size_t neighbor = ny * width + nx;

                    if (mask[neighbor] != 0) {
                        mask[neighbor] = 0;
                        queue[tail++] = neighbor;
                    }
                }
            }
        }

        if (area >= MIN_COMPONENT_AREA) {
            grain_estimate++;
        } else {
            small_regions++;
        }
    }

    printf("Estimated separate grains: %zu\n", grain_estimate);
    printf("Small bright regions ignored: %zu\n", small_regions);
    printf("Note: touching grains may be counted as one region.\n");

    free(mask);
    free(queue);
    image_free(&image);
    return 0;
}