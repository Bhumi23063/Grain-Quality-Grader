#include <stdio.h>
#include "esp_log.h"
#include "esp_err.h"
#include "grain_camera.h"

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

    ESP_LOGI(TAG, "Camera initialized successfully!");

    // Capture grain image
    camera_fb_t *frame = grain_camera_capture();

    if (frame == NULL) {
        ESP_LOGE(TAG, "Image capture failed!");
        grain_camera_deinit();
        return;
    }

    ESP_LOGI(TAG, "Image captured successfully!");
    ESP_LOGI(TAG, "Image size: %u bytes",
             (unsigned int)frame->len);

    // Return camera frame buffer
    grain_camera_return(frame);

    ESP_LOGI(TAG, "Camera inspection step completed.");
}
