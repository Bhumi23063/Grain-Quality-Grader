#include "grain_model.h"
#include "grain_model_weights.h"
#include <math.h>

static float sigmoid(float value)
{
    if (value < -20.0f) return 0.0f;
    if (value > 20.0f) return 1.0f;

    return 1.0f / (1.0f + expf(-value));
}

esp_err_t grain_model_predict(
    const GrainFeatures *features,
    GrainPrediction *prediction)
{
    if (features == NULL || prediction == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (TRAINED_FEATURE_COUNT != GRAIN_FEATURE_COUNT ||
        TRAINED_CLASS_COUNT != GRAIN_CLASS_COUNT) {
        return ESP_ERR_INVALID_SIZE;
    }

    float input[GRAIN_FEATURE_COUNT];
    float hidden[TRAINED_HIDDEN_UNITS];
    float logits[GRAIN_CLASS_COUNT];

    grain_features_normalize(features, input);

    /* Hidden layer */
    for (int h = 0; h < TRAINED_HIDDEN_UNITS; h++) {
        float sum = grain_hidden_bias[h];

        for (int f = 0; f < GRAIN_FEATURE_COUNT; f++) {
            sum += grain_input_weights[h][f] * input[f];
        }

        hidden[h] = sigmoid(sum);
    }

    /* Output layer */
    float largest = -INFINITY;

    for (int c = 0; c < GRAIN_CLASS_COUNT; c++) {
        float sum = grain_output_bias[c];

        for (int h = 0; h < TRAINED_HIDDEN_UNITS; h++) {
            sum += grain_output_weights[c][h] * hidden[h];
        }

        logits[c] = sum;

        if (sum > largest) {
            largest = sum;
        }
    }

    /* Softmax */
    float total = 0.0f;

    for (int c = 0; c < GRAIN_CLASS_COUNT; c++) {
        prediction->probabilities[c] =
            expf(logits[c] - largest);
        total += prediction->probabilities[c];
    }

    if (total <= 0.0f) {
        return ESP_FAIL;
    }

    int best = 0;

    for (int c = 0; c < GRAIN_CLASS_COUNT; c++) {
        prediction->probabilities[c] /= total;

        if (prediction->probabilities[c] >
            prediction->probabilities[best]) {
            best = c;
        }
    }

    prediction->predicted_class = (GrainClass)best;
    prediction->confidence = prediction->probabilities[best];

    return ESP_OK;
}
