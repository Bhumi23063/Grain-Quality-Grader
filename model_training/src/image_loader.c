#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "image_loader.h"

#include <string.h>

static const char *last_error = "No error";

int image_load_rgb(const char *path, RGBImage *image)
{
    if (path == NULL || image == NULL) {
        last_error = "Image path or output pointer is null";
        return 0;
    }

    memset(image, 0, sizeof(*image));

    int source_channels = 0;
    image->pixels = stbi_load(
        path, &image->width, &image->height, &source_channels, 3
    );

    if (image->pixels == NULL) {
        last_error = stbi_failure_reason();
        if (last_error == NULL) {
            last_error = "Unknown image loading error";
        }
        return 0;
    }

    image->channels = 3;
    image->source_channels = source_channels;
    last_error = "No error";
    return 1;
}

void image_free(RGBImage *image)
{
    if (image != NULL) {
        stbi_image_free(image->pixels);
        memset(image, 0, sizeof(*image));
    }
}

const char *image_loader_error(void)
{
    return last_error;
}