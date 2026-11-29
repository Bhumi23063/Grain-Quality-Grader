#ifndef IMAGE_LOADER_H
#define IMAGE_LOADER_H

#include <stdint.h>

typedef struct {
    uint8_t *pixels;
    int width;
    int height;
    int channels;
    int source_channels;
} RGBImage;

int image_load_rgb(const char *path, RGBImage *image);
void image_free(RGBImage *image);
const char *image_loader_error(void);

#endif