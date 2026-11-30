#include "grain_camera.h"
#include "esp_log.h"
#include "esp_camera.h"

static const char *TAG = "GRAIN_CAMERA";

esp_err_t grain_camera_init(void)
{
    camera_config_t config = {
        .pin_pwdn = -1,
        .pin_reset = -1,

        .pin_xclk = 10,
        .pin_sccb_sda = 40,
        .pin_sccb_scl = 39,

        .pin_d7 = 48,
        .pin_d6 = 11,
        .pin_d5 = 12,
        .pin_d4 = 14,
        .pin_d3 = 16,
        .pin_d2 = 18,
        .pin_d1 = 17,
        .pin_d0 = 15,

        .pin_vsync = 38,
        .pin_href = 47,
        .pin_pclk = 13,

        .xclk_freq_hz = 20000000,

        .ledc_timer = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,

        .pixel_format = PIXFORMAT_JPEG,
        .frame_size = FRAMESIZE_QVGA,

        .jpeg_quality = 12,
        .fb_count = 1,
        .fb_location = CAMERA_FB_IN_PSRAM,
        .grab_mode = CAMERA_GRAB_WHEN_EMPTY
    };

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Camera initialization failed: 0x%x", err);
        return err;
    }

    ESP_LOGI(TAG, "Camera initialized successfully!");

    return ESP_OK;
}

camera_fb_t *grain_camera_capture(void)
{
    camera_fb_t *frame = esp_camera_fb_get();

    if (frame == NULL)
    {
        ESP_LOGE(TAG, "Failed to capture image");
        return NULL;
    }

    ESP_LOGI(TAG, "Image captured: %u bytes", (unsigned int)frame->len);

    return frame;
}

void grain_camera_return(camera_fb_t *frame)
{
    if (frame != NULL)
    {
        esp_camera_fb_return(frame);
    }
}

esp_err_t grain_camera_deinit(void)
{
    esp_err_t err = esp_camera_deinit();

    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "Camera deinitialized");
    }

    return err;
}
