#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "esp_log.h"
#include "esp_err.h"
#include "esp_heap_caps.h"

#include "grain_camera.h"
#include "image_processing.h"

static const char *TAG = "GRAIN_GRADER";

void app_main(void)
{
    ESP_LOGI(TAG, "Grain Quality Grader Starting...");

    // Initialize camera
    esp_err_t err = grain_camera_init();

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera initialization failed!");
        return;
    }

    // Capture grain image
    camera_fb_t *frame = grain_camera_capture();

    if (frame == NULL) {
        ESP_LOGE(TAG, "Image capture failed!");
        grain_camera_deinit();
        return;
    }

    ESP_LOGI(TAG, "Image captured: %u bytes",
             (unsigned int)frame->len);

    size_t width = frame->width;
    size_t height = frame->height;
    size_t pixels = width * height;

    // Allocate image buffers in PSRAM
    uint8_t *grayscale = heap_caps_malloc(
        pixels, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    uint8_t *binary = heap_caps_malloc(
        pixels, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    uint8_t *segmented = heap_caps_malloc(
        pixels, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);

    // Check memory allocation
    if (grayscale == NULL || binary == NULL || segmented == NULL) {
        ESP_LOGE(TAG, "Image memory allocation failed!");

        free(grayscale);
        free(binary);
        free(segmented);

        grain_camera_return(frame);
        grain_camera_deinit();
        return;
    }

    // Convert JPEG image to grayscale
    err = jpeg_to_grayscale(frame, grayscale, pixels);

    grain_camera_return(frame);
    frame = NULL;

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Grayscale conversion failed!");

        free(grayscale);
        free(binary);
        free(segmented);

        grain_camera_deinit();
        return;
    }

    ESP_LOGI(TAG, "JPEG converted to grayscale!");

    // Convert grayscale image to binary
    // Convert grayscale image to binary
err = image_preprocess(
    grayscale,
    binary,
    (uint16_t)width,
    (uint16_t)height
);

if (err != ESP_OK) {
    ESP_LOGE(TAG, "Image preprocessing failed!");

    free(grayscale);
    free(binary);
    free(segmented);

    grain_camera_deinit();
    return;
}

ESP_LOGI(TAG, "Image preprocessing completed!");

// Identify connected grain regions
uint16_t grain_count = 0;

err = image_segment_grains(
    binary,
    segmented,
    (uint16_t)width,
    (uint16_t)height,
    20,
    &grain_count
);

if (err == ESP_OK) {
    ESP_LOGI(TAG, "Grain segmentation completed!");
    ESP_LOGI(TAG, "Connected grain regions: %u", grain_count);
} else {
    ESP_LOGE(TAG, "Grain segmentation failed!");
}

    
    // Release image memory
    free(grayscale);
    free(binary);
    free(segmented);

    // Deinitialize camera
    grain_camera_deinit();

    ESP_LOGI(TAG, "Image processing step completed!");
}
