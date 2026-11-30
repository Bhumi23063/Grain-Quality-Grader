#ifndef QUALITY_GRADE_H
#define QUALITY_GRADE_H

#include <stdint.h>
#include "esp_err.h"

typedef enum
{
    GRADE_PREMIUM = 0,
    GRADE_AVERAGE,
    GRADE_DAMAGED_BROKEN
} QualityGrade;

typedef struct
{
    uint32_t intact_count;
    uint32_t damaged_count;
    uint32_t broken_count;
    uint32_t stone_count;
    uint32_t chaff_count;
    float purity_percentage;
    QualityGrade grade;
} GrainQualityResult;

float calculate_purity(
    uint32_t intact,
    uint32_t damaged,
    uint32_t broken,
    uint32_t stones,
    uint32_t chaff
);

esp_err_t determine_quality_grade(
    GrainQualityResult *result
);

#endif
