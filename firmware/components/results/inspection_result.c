#include "inspection_result.h"
#include <string.h>

esp_err_t inspection_result_init(InspectionResult *result)
{
    if (result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(result, 0, sizeof(InspectionResult));

    return ESP_OK;
}

esp_err_t inspection_result_update(
    InspectionResult *result,
    uint32_t intact,
    uint32_t damaged,
    uint32_t broken,
    uint32_t particles)
{
    if (result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    result->intact_grains = intact;
    result->damaged_grains = damaged;
    result->broken_grains = broken;
    result->foreign_particles = particles;

    result->total_grains = intact + damaged + broken;

    GrainQualityResult quality = {
        .intact_count = intact,
        .damaged_count = damaged,
        .broken_count = broken,
        .stone_count = particles,
        .chaff_count = 0
    };

    esp_err_t err = determine_quality_grade(&quality);

    if (err != ESP_OK) {
        return err;
    }

    result->purity_percentage = quality.purity_percentage;
    result->quality_grade = quality.grade;

    return ESP_OK;
}
