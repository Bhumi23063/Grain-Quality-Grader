#include "dataset_loader.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CSV_LINE_MAX 512

static void set_error(
    char *buffer,
    size_t buffer_size,
    const char *message)
{
    if (buffer != NULL && buffer_size > 0) {
        snprintf(buffer, buffer_size, "%s", message);
    }
}

static char *skip_spaces(char *text)
{
    while (*text != '\0' && isspace((unsigned char)*text)) {
        text++;
    }

    return text;
}

static int parse_sample_line(
    char *line,
    GrainSample *sample)
{
    char *cursor = line;

    for (size_t i = 0; i < GRAIN_FEATURE_COUNT; i++) {
        cursor = skip_spaces(cursor);

        errno = 0;
        char *end = NULL;
        float value = strtof(cursor, &end);

        if (end == cursor || errno == ERANGE || !isfinite(value)) {
            return -1;
        }

        sample->features[i] = value;
        cursor = skip_spaces(end);

        if (*cursor != ',') {
            return -1;
        }

        cursor++;
    }

    cursor = skip_spaces(cursor);

    errno = 0;
    char *end = NULL;
    long class_id = strtol(cursor, &end, 10);

    if (end == cursor || errno == ERANGE) {
        return -1;
    }

    cursor = skip_spaces(end);

    if (*cursor != '\0' || class_id < 0 || class_id >= GRAIN_CLASS_COUNT) {
        return -1;
    }

    sample->class_id = (GrainClass)class_id;
    return 0;
}

int dataset_load_csv(
    const char *file_path,
    GrainDataset *dataset,
    char *error_message,
    size_t error_message_size)
{
    if (file_path == NULL || dataset == NULL) {
        set_error(error_message, error_message_size, "Invalid argument.");
        return -1;
    }

    dataset->samples = NULL;
    dataset->count = 0;

    FILE *file = fopen(file_path, "r");
    if (file == NULL) {
        set_error(error_message, error_message_size, "Could not open CSV file.");
        return -1;
    }

    size_t capacity = 0;
    size_t line_number = 0;
    char line[CSV_LINE_MAX];
    int result = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        line_number++;

        size_t length = strlen(line);

        if (length == sizeof(line) - 1 && line[length - 1] != '\n') {
            char error[128];
            snprintf(error, sizeof(error), "Line %zu is too long.", line_number);
            set_error(error_message, error_message_size, error);
            result = -1;
            break;
        }

        char *content = skip_spaces(line);

        if (*content == '\0' || *content == '\n' || *content == '#') {
            continue;
        }

        GrainSample sample;

        if (parse_sample_line(content, &sample) != 0) {
            char error[160];
            snprintf(
                error,
                sizeof(error),
                "Invalid CSV row at line %zu; expected 8 features and class_id 0-3.",
                line_number
            );
            set_error(error_message, error_message_size, error);
            result = -1;
            break;
        }

        if (dataset->count == capacity) {
            size_t new_capacity = (capacity == 0) ? 32 : capacity * 2;
            GrainSample *new_samples = realloc(
                dataset->samples,
                new_capacity * sizeof(*dataset->samples)
            );

            if (new_samples == NULL) {
                set_error(error_message, error_message_size, "Out of memory.");
                result = -1;
                break;
            }

            dataset->samples = new_samples;
            capacity = new_capacity;
        }

        dataset->samples[dataset->count++] = sample;
    }

    if (ferror(file)) {
        set_error(error_message, error_message_size, "Error while reading CSV file.");
        result = -1;
    }

    fclose(file);

    if (result == 0 && dataset->count == 0) {
        set_error(error_message, error_message_size, "CSV contains no labeled samples.");
        result = -1;
    }

    if (result != 0) {
        dataset_free(dataset);
    } else if (error_message != NULL && error_message_size > 0) {
        error_message[0] = '\0';
    }

    return result;
}

void dataset_free(GrainDataset *dataset)
{
    if (dataset == NULL) {
        return;
    }

    free(dataset->samples);
    dataset->samples = NULL;
    dataset->count = 0;
}
