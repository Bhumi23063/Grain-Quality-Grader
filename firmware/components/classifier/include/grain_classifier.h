#ifndef GRAIN_CLASSIFIER_H
#define GRAIN_CLASSIFIER_H

#include "esp_err.h"
#include "grain_features.h"
#include "grain_model.h"

esp_err_t grain_classifier_init(void);

esp_err_t grain_classifier_predict(
    const GrainFeatures *features,
    GrainPrediction *result
);

void grain_classifier_deinit(void);

#endif
