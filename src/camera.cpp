#include "camera.h"

#include <Arduino.h>
#include "esp_camera.h"

#include "camera_pins.h"
#include "config.h"

bool camera_begin()
{
    pinMode(CAM_ENABLE, OUTPUT);
    digitalWrite(CAM_ENABLE, LOW);

    delay(500);

    Serial.println();
    Serial.println("=== Kamera Initialisierung ===");

    Serial.printf("PSRAM: %s\n", psramFound() ? "OK" : "NICHT GEFUNDEN");

    // Neue esp32-camera-Versionen enthalten weitere Felder. Nullinitialisierung
    // verhindert, dass diese zufällige Stack-Werte erhalten.
    camera_config_t config = {};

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

    // Verified with the separate native self-test for the Adafruit OV5640
    // breakout in EXT-XCLK mode.
    config.xclk_freq_hz = 24000000;

    // RGB565 is the known-working capture format for the current camera wiring.
    // HTTP handlers convert it to JPEG for browsers.
    config.pixel_format = PIXFORMAT_RGB565;
    config.frame_size   = CAMERA_FRAME_SIZE;

    config.jpeg_quality = CAMERA_JPEG_QUALITY;

    config.fb_count     = CAMERA_FB_COUNT;
    config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
    config.fb_location  = CAMERA_FB_IN_PSRAM;

    Serial.println("Initialisiere Kamera...");

    esp_err_t err = esp_camera_init(&config);

    if (err != ESP_OK)
    {
        Serial.printf("Kamera Fehler: 0x%X\n", err);
        return false;
    }

    sensor_t *sensor = esp_camera_sensor_get();
    if (sensor == nullptr)
    {
        Serial.println("Kamera Fehler: Sensor nicht verfügbar");
        return false;
    }

    sensor->set_framesize(sensor, CAMERA_FRAME_SIZE);
    sensor->set_pixformat(sensor, PIXFORMAT_RGB565);

    Serial.printf("OV5640 erkannt (PID: 0x%04X)\n", sensor->id.PID);

    // The proven setup needs a short sensor settling period. I2C detection only
    // proves that the OV5640 control interface works; DVP frames can be ready
    // noticeably later.
    delay(1000);

    for (int i = 0; i < 5; ++i)
    {
        camera_fb_t *discard = esp_camera_fb_get();
        if (discard != nullptr)
        {
            esp_camera_fb_return(discard);
        }
        delay(100);
    }

    Serial.println("Warte auf erstes Kamera-Testbild...");
    camera_fb_t *test_frame = nullptr;
    for (int i = 0; i < 10; ++i)
    {
        test_frame = esp_camera_fb_get();
        if (test_frame != nullptr)
        {
            break;
        }
        delay(200);
    }

    if (test_frame == nullptr)
    {
        Serial.println("Kamera Fehler: OV5640 erkannt, aber nach Wiederholungsversuchen kein Bild-Frame verfügbar");
        return false;
    }
    Serial.printf("Kamera-Testbild: %u Bytes (Format %d)\n",
                  static_cast<unsigned>(test_frame->len), test_frame->format);
    esp_camera_fb_return(test_frame);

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
