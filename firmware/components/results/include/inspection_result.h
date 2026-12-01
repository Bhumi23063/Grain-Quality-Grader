#ifndef INSPECTION_RESULT_H
#define INSPECTION_RESULT_H

#include <stdint.h>
#include "esp_err.h"
#include "quality_grade.h"

typedef struct {
    uint32_t total_grains;
    uint32_t intact_grains;
    uint32_t damaged_grains;
    uint32_t broken_grains;
    uint32_t foreign_particles;

    float purity_percentage;

    QualityGrade quality_grade;

} InspectionResult;

esp_err_t inspection_result_init(InspectionResult *result);

esp_err_t inspection_result_update(
    InspectionResult *result,
    uint32_t intact,
    uint32_t damaged,
    uint32_t broken,
    uint32_t particles
);

#endif
