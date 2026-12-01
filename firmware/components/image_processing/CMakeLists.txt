idf_component_register(
    SRCS
        "preprocessing.c"
        "segmentation.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        esp_common
)
