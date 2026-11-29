#ifndef MODEL_TRAIN_H
#define MODEL_TRAIN_H

#include "dataset_loader.h"

#define GRAIN_HIDDEN_UNITS 12

typedef struct {
    float input_weights[GRAIN_HIDDEN_UNITS][GRAIN_FEATURE_COUNT];
    float hidden_bias[GRAIN_HIDDEN_UNITS];

    float output_weights[GRAIN_CLASS_COUNT][GRAIN_HIDDEN_UNITS];
    float output_bias[GRAIN_CLASS_COUNT];
} GrainModel;

typedef struct {
    size_t epochs;
    float learning_rate;
    unsigned int random_seed;
} TrainOptions;

int grain_model_train(
    GrainModel *model,
    const GrainDataset *dataset,
    const TrainOptions *options
);

void grain_model_predict(
    const GrainModel *model,
    const float raw_features[GRAIN_FEATURE_COUNT],
    float probabilities[GRAIN_CLASS_COUNT]
);

#endif