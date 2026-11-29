#include "image_loader.h"

#include <stddef.h>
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

    const unsigned char threshold = 150;
    size_t total_pixels = (size_t)image.width * (size_t)image.height;
    size_t rice_color_pixels = 0;

    for (size_t i = 0; i < total_pixels; i++) {
        size_t offset = i * 3;

        unsigned char red = image.pixels[offset];
        unsigned char green = image.pixels[offset + 1];
        unsigned char blue = image.pixels[offset + 2];

        unsigned int brightness =
            (77U * red + 150U * green + 29U * blue) / 256U;

        if (brightness >= threshold) {
            rice_color_pixels++;
        }
    }

    double percentage =
        100.0 * (double)rice_color_pixels / (double)total_pixels;

    printf("Image: %d x %d pixels\n", image.width, image.height);
    printf("Brightness threshold: %u\n", threshold);
    printf("Bright pixels: %zu of %zu (%.2f%%)\n",
           rice_color_pixels, total_pixels, percentage);

    image_free(&image);
    return 0;
}