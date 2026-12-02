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

static int export_model_header(const GrainModel *model, const char *path)
{
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        perror("Could not save model weights");
        return -1;
    }

    fprintf(file,
            "#ifndef GRAIN_MODEL_WEIGHTS_H\n"
            "#define GRAIN_MODEL_WEIGHTS_H\n\n"
            "#define TRAINED_FEATURE_COUNT %d\n"
            "#define TRAINED_HIDDEN_UNITS %d\n"
            "#define TRAINED_CLASS_COUNT %d\n\n"
            "static const float grain_input_weights[%d][%d] = {\n",
            GRAIN_FEATURE_COUNT, GRAIN_HIDDEN_UNITS, GRAIN_CLASS_COUNT,
            GRAIN_HIDDEN_UNITS, GRAIN_FEATURE_COUNT);

    for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
        fprintf(file, "    {");
        for (size_t f = 0; f < GRAIN_FEATURE_COUNT; f++) {
            fprintf(file, "%s%.9gf", f ? ", " : "",
                    model->input_weights[h][f]);
        }
        fprintf(file, "}%s\n",
                h + 1 < GRAIN_HIDDEN_UNITS ? "," : "");
    }

    fprintf(file, "};\n\nstatic const float grain_hidden_bias[%d] = {\n    ",
            GRAIN_HIDDEN_UNITS);
    for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
        fprintf(file, "%s%.9gf", h ? ", " : "", model->hidden_bias[h]);
    }

    fprintf(file,
            "\n};\n\nstatic const float grain_output_weights[%d][%d] = {\n",
            GRAIN_CLASS_COUNT, GRAIN_HIDDEN_UNITS);
    for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
        fprintf(file, "    {");
        for (size_t h = 0; h < GRAIN_HIDDEN_UNITS; h++) {
            fprintf(file, "%s%.9gf", h ? ", " : "",
                    model->output_weights[c][h]);
        }
        fprintf(file, "}%s\n",
                c + 1 < GRAIN_CLASS_COUNT ? "," : "");
    }

    fprintf(file,
            "};\n\nstatic const float grain_output_bias[%d] = {\n    ",
            GRAIN_CLASS_COUNT);
    for (size_t c = 0; c < GRAIN_CLASS_COUNT; c++) {
        fprintf(file, "%s%.9gf", c ? ", " : "", model->output_bias[c]);
    }

    fprintf(file, "\n};\n\n#endif\n");
    fclose(file);
    return 0;
}

/* Train on 80% of samples and report accuracy on the held-out 20%. */
int main(int argc, char *argv[])
{
    const char *csv_path = "model_training/data/labeled_images.csv";
    const char *weights_path =
        "firmware/components/classifier/grain_model_weights.h";

    if (argc > 1) {
        csv_path = argv[1];
    }

    GrainDataset all = {0};
    char error_message[200];

    if (dataset_load_csv(csv_path, &all,
                         error_message, sizeof(error_message)) != 0) {
        fprintf(stderr, "Could not load training data: %s\n", error_message);
        return 1;
    }

    if (all.count < 5) {
        fprintf(stderr, "Need at least 5 labeled samples.\n");
        dataset_free(&all);
        return 1;
    }

    size_t *order = malloc(all.count * sizeof(*order));
    if (order == NULL) {
        fprintf(stderr, "Could not allocate split data.\n");
        dataset_free(&all);
        return 1;
    }

    for (size_t i = 0; i < all.count; i++) {
        order[i] = i;
    }

    /* Shuffle before splitting so each class is represented in both sets. */
    srand(123);
    for (size_t i = all.count; i > 1; i--) {
        size_t j = (size_t)rand() % i;
        size_t temp = order[i - 1];
        order[i - 1] = order[j];
        order[j] = temp;
    }

    size_t train_count = all.count * 80 / 100;
    size_t test_count = all.count - train_count;

    GrainDataset train = {0};
    GrainDataset test = {0};
    train.samples = malloc(train_count * sizeof(*train.samples));
    test.samples = malloc(test_count * sizeof(*test.samples));

    if (train.samples == NULL || test.samples == NULL) {
        fprintf(stderr, "Could not allocate train/test samples.\n");
        free(train.samples);
        free(test.samples);
        free(order);
        dataset_free(&all);
        return 1;
    }

    train.count = train_count;
    test.count = test_count;

    for (size_t i = 0; i < train_count; i++) {
        train.samples[i] = all.samples[order[i]];
    }
    for (size_t i = 0; i < test_count; i++) {
        test.samples[i] = all.samples[order[train_count + i]];
    }

    free(order);
    dataset_free(&all);

    GrainModel model;
    TrainOptions options = {
        .epochs = 100,
        .learning_rate = 0.05f,
        .random_seed = 42
    };

    printf("Training samples: %zu | held-out samples: %zu\n",
           train.count, test.count);

    if (grain_model_train(&model, &train, &options) != 0) {
        dataset_free(&train);
        dataset_free(&test);
        return 1;
    }

    size_t correct = 0;
    size_t confusion[GRAIN_CLASS_COUNT][GRAIN_CLASS_COUNT] = {{0}};

    for (size_t i = 0; i < test.count; i++) {
        float probabilities[GRAIN_CLASS_COUNT];
        grain_model_predict(&model, test.samples[i].features, probabilities);

        size_t predicted = 0;
        for (size_t c = 1; c < GRAIN_CLASS_COUNT; c++) {
            if (probabilities[c] > probabilities[predicted]) {
                predicted = c;
            }
        }

        size_t actual = (size_t)test.samples[i].class_id;
        if (predicted == actual) correct++;
        confusion[actual][predicted]++;
    }

    printf("Held-out accuracy: %.2f%% (%zu/%zu)\n",
           100.0f * (float)correct / (float)test.count,
           correct, test.count);

    printf("Confusion matrix (actual rows, predicted columns):\n");
    for (size_t actual = 0; actual < GRAIN_CLASS_COUNT; actual++) {
        for (size_t predicted = 0; predicted < GRAIN_CLASS_COUNT; predicted++) {
            printf("%4zu", confusion[actual][predicted]);
        }
        printf("\n");
    }

    if (export_model_header(&model, weights_path) != 0) {
        dataset_free(&train);
        dataset_free(&test);
        return 1;
    }

    printf("Saved model weights to %s\n", weights_path);

    dataset_free(&train);
    dataset_free(&test);
    return 0;
}