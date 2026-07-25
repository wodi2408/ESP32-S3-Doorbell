#include "camera.h"

#include <Arduino.h>
#include "esp_camera.h"

#include "camera_pins.h"

bool camera_begin()
{
    pinMode(CAM_ENABLE, OUTPUT);
    digitalWrite(CAM_ENABLE, LOW);

    delay(500);

    Serial.println();
    Serial.println("=== Kamera Initialisierung ===");

    Serial.printf("PSRAM: %s\n", psramFound() ? "OK" : "NICHT GEFUNDEN");

    camera_config_t config;

    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;

    config.pin_d0 = CAM_PIN_D0;
    config.pin_d1 = CAM_PIN_D1;
    config.pin_d2 = CAM_PIN_D2;
    config.pin_d3 = CAM_PIN_D3;
    config.pin_d4 = CAM_PIN_D4;
    config.pin_d5 = CAM_PIN_D5;
    config.pin_d6 = CAM_PIN_D6;
    config.pin_d7 = CAM_PIN_D7;

    config.pin_xclk  = CAM_PIN_XCLK;
    config.pin_pclk  = CAM_PIN_PCLK;
    config.pin_vsync = CAM_PIN_VSYNC;
    config.pin_href  = CAM_PIN_HREF;

    config.pin_sccb_sda = CAM_PIN_SIOD;
    config.pin_sccb_scl = CAM_PIN_SIOC;

    config.pin_pwdn  = CAM_PIN_PWDN;
    config.pin_reset = CAM_PIN_RESET;

    config.xclk_freq_hz = 20000000;

    // Stabilste Einstellung für OV5640
    config.pixel_format = PIXFORMAT_RGB565;
    config.frame_size   = FRAMESIZE_QVGA;

    config.jpeg_quality = 20;

    config.fb_count     = 1;
    config.grab_mode    = CAMERA_GRAB_LATEST;
    config.fb_location  = CAMERA_FB_IN_PSRAM;

    Serial.println("Initialisiere Kamera...");

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        Serial.printf("Kamera Fehler: 0x%X\n", err);
        return false;
    }

    sensor_t *sensor = esp_camera_sensor_get();

    sensor->set_framesize(sensor, FRAMESIZE_QVGA);
    sensor->set_pixformat(sensor, PIXFORMAT_RGB565);

    Serial.printf("OV5640 erkannt (PID: 0x%04X)\n", sensor->id.PID);

    // Erste Bilder verwerfen
    delay(500);

    for (int i = 0; i < 5; i++)
    {
        camera_fb_t *tmp = esp_camera_fb_get();

        if (tmp)
            esp_camera_fb_return(tmp);

        delay(50);
    }

    Serial.println("Kamera bereit.");

    return true;
}

camera_fb_t *camera_capture()
{
    return esp_camera_fb_get();
}

void camera_release(camera_fb_t *fb)
{
    if (fb)
        esp_camera_fb_return(fb);
}