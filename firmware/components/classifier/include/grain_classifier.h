#ifndef GRAIN_CLASSIFIER_H
#define GRAIN_CLASSIFIER_H

#include <stdint.h>
#include "esp_err.h"

/* Grain quality classes */
typedef enum {
    GRAIN_CLASS_PREMIUM = 0,
    GRAIN_CLASS_AVERAGE,
    GRAIN_CLASS_DAMAGED_BROKEN
} GrainClass;

/* Classifier prediction result */
typedef struct {
    GrainClass predicted_class;
    float confidence;
} GrainClassification;

/* Initialize the grain classifier */
esp_err_t grain_classifier_init(void);

/* Predict the quality of a grain image */
esp_err_t grain_classifier_predict(
    const uint8_t *image,
    uint16_t width,
    uint16_t height,
    GrainClassification *result
);

/* Release classifier resources */
void grain_classifier_deinit(void);

#endif
