#ifndef GRAIN_FEATURES_H
#define GRAIN_FEATURES_H

#include <stdint.h>
#include "esp_err.h"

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

void grain_features_to_array(
    const GrainFeatures *features,
    float output[GRAIN_FEATURE_COUNT]
);

void grain_features_normalize(
    const GrainFeatures *features,
    float output[GRAIN_FEATURE_COUNT]
);

#endif
