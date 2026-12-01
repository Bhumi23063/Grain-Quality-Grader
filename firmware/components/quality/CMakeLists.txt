idf_component_register(
    SRCS
        "quality_grade.c"
        "particle_count.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        esp_common
)
