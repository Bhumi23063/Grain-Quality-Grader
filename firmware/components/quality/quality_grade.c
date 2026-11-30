#include "quality_grade.h"

float calculate_purity(uint32_t intact,
                       uint32_t damaged,
                       uint32_t broken,
                       uint32_t stones,
                       uint32_t chaff)
{
    uint64_t total_grains = (uint64_t)intact + damaged + broken;
    uint64_t total_items = total_grains + stones + chaff;

    if (total_items == 0) {
        return 0.0f;
    }

    return ((float)total_grains / (float)total_items) * 100.0f;
}

esp_err_t determine_quality_grade(GrainQualityResult *result)
{
    if (result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint64_t total_grains =
        (uint64_t)result->intact_count +
        result->damaged_count +
        result->broken_count;

    if (total_grains == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    result->purity_percentage = calculate_purity(
        result->intact_count,
        result->damaged_count,
        result->broken_count,
        result->stone_count,
        result->chaff_count
    );

    float defective_percentage =
        ((float)((uint64_t)result->damaged_count +
                 result->broken_count) /
         (float)total_grains) * 100.0f;

    if (result->purity_percentage >= 98.0f &&
        defective_percentage <= 2.0f) {
        result->grade = GRADE_PREMIUM;
    }
    else if (result->purity_percentage >= 90.0f &&
             defective_percentage <= 15.0f) {
        result->grade = GRADE_AVERAGE;
    }
    else {
        result->grade = GRADE_DAMAGED_BROKEN;
    }

    return ESP_OK;
}
