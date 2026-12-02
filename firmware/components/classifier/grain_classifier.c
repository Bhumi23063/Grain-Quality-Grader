#include "grain_classifier.h"
#include "grain_model.h"

esp_err_t grain_classifier_init(void)
{
    return ESP_OK;
}

esp_err_t grain_classifier_predict(
    const GrainFeatures *features,
    GrainPrediction *result)
{
    if (features == NULL || result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    return grain_model_predict(features, result);
}

void grain_classifier_deinit(void)
{
    /* Model weights are stored in flash. Nothing to release. */
}
