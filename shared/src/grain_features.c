#include "grain_features.h"
#include <stddef.h>

static float clamp_value(float value, float minimum, float maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

void grain_features_to_array(
    const GrainFeatures *features,
    float output[GRAIN_FEATURE_COUNT])
{
    if (features == NULL || output == NULL) return;

    output[0] = features->area_ratio;
    output[1] = features->aspect_ratio;
    output[2] = features->roundness;
    output[3] = features->solidity;
    output[4] = features->mean_red;
    output[5] = features->mean_green;
    output[6] = features->mean_blue;
    output[7] = features->gray_texture_std;
}

void grain_features_normalize(
    const GrainFeatures *features,
    float output[GRAIN_FEATURE_COUNT])
{
    if (features == NULL || output == NULL) return;

    float raw[GRAIN_FEATURE_COUNT];

    grain_features_to_array(features, raw);

    output[0] = clamp_value(raw[0], 0.0f, 1.0f);
    output[1] = clamp_value(raw[1], 0.0f, 10.0f) / 10.0f;
    output[2] = clamp_value(raw[2], 0.0f, 1.0f);
    output[3] = clamp_value(raw[3], 0.0f, 1.0f);
    output[4] = clamp_value(raw[4], 0.0f, 255.0f) / 255.0f;
    output[5] = clamp_value(raw[5], 0.0f, 255.0f) / 255.0f;
    output[6] = clamp_value(raw[6], 0.0f, 255.0f) / 255.0f;
    output[7] = clamp_value(raw[7], 0.0f, 128.0f) / 128.0f;
}
