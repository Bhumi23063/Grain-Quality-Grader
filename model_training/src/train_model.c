#include "model_train.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define EPSILON 1.0e-7f

static float clamp_value(float value, float minimum, float maximum)
{
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

/*
 * CSV feature order:
 * area_ratio, aspect_ratio, roundness, solidity,
 * mean_red, mean_green, mean_blue, gray_texture_std
 *
 * The ESP32 inference code must use the same scaling.
 */
static void scale_features(
    const float raw[GRAIN_FEATURE_COUNT],
    float scaled[GRAIN_FEATURE_COUNT])
{
    scaled[0] = clamp_value(raw[0], 0.0f, 1.0f);
    scaled[1] = clamp_value(raw[1], 0.0f, 10.0f) / 10.0f;
    scaled[2] = clamp_value(raw[2], 0.0f, 1.0f);
    scaled[3] = clamp_value(raw[3], 0.0f, 1.0f);
    scaled[4] = clamp_value(raw[4], 0.0f, 255.0f) / 255.0f;
    scaled[5] = clamp_value(raw[5], 0.0f, 255.0f) / 255.0f;
    scaled[6] = clamp_value(raw[6], 0.0f, 255.0f) / 255.0f;
    scaled[7] = clamp_value(raw[7], 0.0f, 128.0f) / 128.0f;
}

static float sigmoid(float value)
{
    if (value < -20.0f) {
        return 0.0f;
    }

    if (value > 20.0f) {
        return 1.0f;
    }

    return 1.0f / (1.0f + expf(-value));
}

static void forward_pass(
    const GrainModel *model,
    const float input[GRAIN_FEATURE_COUNT],
    float hidden[GRAIN_HIDDEN_UNITS],
    float probabilities[GRAIN_CLASS_COUNT])
{
    for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
        float sum = model->hidden_bias[h];

        for (size_t f = 0; f < GRAIN_FEATURE_COUNT; f++) {
            sum += model->input_weights[h][f] * input[f];
        }

        hidden[h] = sigmoid(sum);
    }

    float logits[GRAIN_CLASS_COUNT];
    float largest_logit = -INFINITY;

    for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
        float sum = model->output_bias[c];

        for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
            sum += model->output_weights[c][h] * hidden[h];
        }

        logits[c] = sum;

        if (sum > largest_logit) {
            largest_logit = sum;
        }
    }

    float total = 0.0f;

    for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
        probabilities[c] = expf(logits[c] - largest_logit);
        total += probabilities[c];
    }

    for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
        probabilities[c] /= total;
    }
}

static size_t best_class(const float probabilities[GRAIN_CLASS_COUNT])
{
    size_t best = 0;

    for (size_t c = 1; c < GRAIN_CLASS_COUNT; c++) {
        if (probabilities[c] > probabilities[best]) {
            best = c;
        }
    }

    return best;
}

static void initialize_model(GrainModel *model)
{
    const float input_limit =
        sqrtf(6.0f / (float)(GRAIN_FEATURE_COUNT + GRAIN_HIDDEN_UNITS));
    const float output_limit =
        sqrtf(6.0f / (float)(GRAIN_HIDDEN_UNITS + GRAIN_CLASS_COUNT));

    for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
        model->hidden_bias[h] = 0.0f;

        for (size_t f = 0; f < GRAIN_FEATURE_COUNT; f++) {
            float random_value = (float)rand() / (float)RAND_MAX;
            model->input_weights[h][f] =
                (2.0f * random_value - 1.0f) * input_limit;
        }
    }

    for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
        model->output_bias[c] = 0.0f;

        for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
            float random_value = (float)rand() / (float)RAND_MAX;
            model->output_weights[c][h] =
                (2.0f * random_value - 1.0f) * output_limit;
        }
    }
}

void grain_model_predict(
    const GrainModel *model,
    const float raw_features[GRAIN_FEATURE_COUNT],
    float probabilities[GRAIN_CLASS_COUNT])
{
    float scaled[GRAIN_FEATURE_COUNT];
    float hidden[GRAIN_HIDDEN_UNITS];

    scale_features(raw_features, scaled);
    forward_pass(model, scaled, hidden, probabilities);
}

int grain_model_train(
    GrainModel *model,
    const GrainDataset *dataset,
    const TrainOptions *options)
{
    if (model == NULL || dataset == NULL || options == NULL) {
        fprintf(stderr, "Training error: invalid argument.\n");
        return -1;
    }

    if (dataset->samples == NULL || dataset->count == 0) {
        fprintf(stderr, "Training error: dataset has no samples.\n");
        return -1;
    }

    if (options->epochs == 0 || options->learning_rate <= 0.0f) {
        fprintf(stderr, "Training error: invalid training settings.\n");
        return -1;
    }

    size_t *sample_order = malloc(dataset->count * sizeof(*sample_order));

    if (sample_order == NULL) {
        fprintf(stderr, "Training error: memory allocation failed.\n");
        return -1;
    }

    srand(options->random_seed);
    initialize_model(model);

    for (size_t i = 0; i < dataset->count; i++) {
        sample_order[i] = i;
    }

    for (size_t epoch = 0; epoch < options->epochs; epoch++) {
        for (size_t i = dataset->count; i > 1; i--) {
            size_t j = (size_t)rand() % i;
            size_t temporary = sample_order[i - 1];
            sample_order[i - 1] = sample_order[j];
            sample_order[j] = temporary;
        }

        float total_loss = 0.0f;
        size_t correct_predictions = 0;

        for (size_t n = 0; n < dataset->count; n++) {
            const GrainSample *sample =
                &dataset->samples[sample_order[n]];

            float input[GRAIN_FEATURE_COUNT];
            float hidden[GRAIN_HIDDEN_UNITS];
            float probabilities[GRAIN_CLASS_COUNT];
            float output_delta[GRAIN_CLASS_COUNT];
            float hidden_delta[GRAIN_HIDDEN_UNITS];

            scale_features(sample->features, input);
            forward_pass(model, input, hidden, probabilities);

            size_t prediction = best_class(probabilities);

            if (prediction == (size_t)sample->class_id) {
                correct_predictions++;
            }

            float correct_probability = probabilities[sample->class_id];

            if (correct_probability < EPSILON) {
                correct_probability = EPSILON;
            }

            total_loss -= logf(correct_probability);

            for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
                output_delta[c] = probabilities[c];

                if (c == (size_t)sample->class_id) {
                    output_delta[c] -= 1.0f;
                }
            }

            for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
                float delta = 0.0f;

                for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
                    delta += output_delta[c] *
                             model->output_weights[c][h];
                }

                hidden_delta[h] =
                    delta * hidden[h] * (1.0f - hidden[h]);
            }

            for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
                for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
                    model->output_weights[c][h] -=
                        options->learning_rate *
                        output_delta[c] *
                        hidden[h];
                }

                model->output_bias[c] -=
                    options->learning_rate * output_delta[c];
            }

            for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
                for (size_t f = 0; f < GRAIN_FEATURE_COUNT; f++) {
                    model->input_weights[h][f] -=
                        options->learning_rate *
                        hidden_delta[h] *
                        input[f];
                }

                model->hidden_bias[h] -=
                    options->learning_rate * hidden_delta[h];
            }
        }

        printf(
            "Epoch %zu/%zu | loss: %.4f | training accuracy: %.2f%%\n",
            epoch + 1,
            options->epochs,
            total_loss / (float)dataset->count,
            100.0f * (float)correct_predictions / (float)dataset->count
        );
    }

    free(sample_order);
    return 0;
}

/* Training program entry point; kept here to match your file structure. */
int main(int argc, char *argv[])
{
    const char *csv_path = "model_training/data/labeled_samples.csv";

    if (argc > 1) {
        csv_path = argv[1];
    }

    GrainDataset dataset = {0};
    char error_message[200];

    if (dataset_load_csv(
            csv_path,
            &dataset,
            error_message,
            sizeof(error_message)
        ) != 0) {
        fprintf(stderr, "Could not load training data: %s\n", error_message);
        return 1;
    }

    GrainModel model;
    TrainOptions options = {
        .epochs = 100,
        .learning_rate = 0.05f,
        .random_seed = 42
    };

    printf("Loaded %zu labeled samples.\n", dataset.count);
    printf("Training the grain classifier...\n");

    int result = grain_model_train(&model, &dataset, &options);
    dataset_free(&dataset);

    if (result != 0) {
        return 1;
    }

    printf("Training finished. Accuracy shown above is training-set accuracy.\n");
    return 0;
}