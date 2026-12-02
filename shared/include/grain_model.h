#ifndef GRAIN_MODEL_H
#define GRAIN_MODEL_H

#include <stdint.h>
#include "esp_err.h"
#include "grain_features.h"
#include "grain_classes.h"

typedef struct {
    GrainClass predicted_class;
    float probabilities[GRAIN_CLASS_COUNT];
    float confidence;
} GrainPrediction;

esp_err_t grain_model_predict(
    const GrainFeatures *features,
    GrainPrediction *prediction
);

#endif
