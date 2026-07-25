#pragma once

#include <Arduino.h>
#include "esp_camera.h"

bool camera_begin();

camera_fb_t *camera_capture();

void camera_release(camera_fb_t *fb);
