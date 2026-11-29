#ifndef DATASET_LOADER_H
#define DATASET_LOADER_H

#include <stddef.h>

#include "grain_classes.h"

#define GRAIN_FEATURE_COUNT 8

/*
 * CSV feature order:
 * area_ratio, aspect_ratio, roundness, solidity,
 * mean_red, mean_green, mean_blue, gray_texture_std, class_id
 *
 * The first eight values describe one segmented object.
 * The final value is a class ID from grain_classes.h.
 */
typedef struct {
    float features[GRAIN_FEATURE_COUNT];
    GrainClass class_id;
} GrainSample;

typedef struct {
    GrainSample *samples;
    size_t count;
} GrainDataset;

/*
 * Loads numeric CSV rows into memory.
 * Blank lines and lines starting with # are ignored.
 * Returns 0 on success, -1 on failure.
 */
int dataset_load_csv(
    const char *file_path,
    GrainDataset *dataset,
    char *error_message,
    size_t error_message_size
);

void dataset_free(GrainDataset *dataset);

#endif