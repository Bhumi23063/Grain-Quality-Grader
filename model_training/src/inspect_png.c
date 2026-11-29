#include "image_loader.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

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

    size_t pixel_count = (size_t)image.width * (size_t)image.height;
    uint64_t red_sum = 0;
    uint64_t green_sum = 0;
    uint64_t blue_sum = 0;

    for (size_t i = 0; i < pixel_count; i++) {
        size_t offset = i * 3;
        red_sum += image.pixels[offset];
        green_sum += image.pixels[offset + 1];
        blue_sum += image.pixels[offset + 2];
    }

    printf("Image decoded successfully\n");
    printf("Width:  %d pixels\n", image.width);
    printf("Height: %d pixels\n", image.height);
    printf("Average RGB: %.2f, %.2f, %.2f\n",
           (double)red_sum / (double)pixel_count,
           (double)green_sum / (double)pixel_count,
           (double)blue_sum / (double)pixel_count);

    image_free(&image);
    return 0;
}