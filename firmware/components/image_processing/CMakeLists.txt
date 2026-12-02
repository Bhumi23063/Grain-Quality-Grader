idf_component_register(
    SRCS
        "preprocessing.c"
        "segmentation.c"
        "jpeg_to_grayscale.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        esp_common
        esp32-camera
)
