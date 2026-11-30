#ifndef GRAIN_CAMERA_H
#define GRAIN_CAMERA_H

#include "esp_err.h"
#include "esp_camera.h"

/* Initialize the grain camera */
esp_err_t grain_camera_init(void);

/* Capture an image of the grain */
camera_fb_t *grain_camera_capture(void);

/* Release the captured image memory */
void grain_camera_return(camera_fb_t *frame);

/* Deinitialize the camera */
esp_err_t grain_camera_deinit(void);

#endif
