#ifndef GRAIN_FEATURES_H
#define GRAIN_FEATURES_H

#include <stdint.h>
#include "image_loader.h"
#include "grain_classes.h"

#define GRAIN_FEATURE_COUNT 8

typedef struct {
    float area_ratio;
    float aspect_ratio;
    float roundness;
    float solidity;
    float mean_red;
    float mean_green;
    float mean_blue;
    float gray_texture_std;
} GrainFeatures;

int grain_features_extract(
    const RGBImage *image,
    GrainFeatures *features
);

void grain_features_normalize(
    const GrainFeatures *features,
    float normalized[GRAIN_FEATURE_COUNT]
);

#endif
