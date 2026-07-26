#include <Arduino.h>
#include "esp_camera.h"
#include "driver/gpio.h"

// Waveshare ESP32-S3-ETH pins wired to the Adafruit OV5640 breakout.
constexpr int CAM_ENABLE = 8;
constexpr int PIN_XCLK = 3;
constexpr int PIN_SIOD = 48;
constexpr int PIN_SIOC = 47;
constexpr int PIN_D0 = 41; // Adafruit D2
constexpr int PIN_D1 = 45; // Adafruit D3
constexpr int PIN_D2 = 46; // Adafruit D4
constexpr int PIN_D3 = 42; // Adafruit D5
constexpr int PIN_D4 = 40; // Adafruit D6
constexpr int PIN_D5 = 38; // Adafruit D7
constexpr int PIN_D6 = 15; // Adafruit D8
constexpr int PIN_D7 = 18; // Adafruit D9
constexpr int PIN_VSYNC = 1;
constexpr int PIN_HREF = 2;
constexpr int PIN_PCLK = 39;

// JPEG is the final desired mode, but RGB565 is the robust baseline used by
// the earlier working sketch. Keep this test in RGB565 until capture works.
constexpr pixformat_t TEST_PIXEL_FORMAT = PIXFORMAT_RGB565;

void report_signal_activity()
{
    // Read-only sampling: this does not reconfigure the pins already assigned
    // to the camera peripheral. Any transition count above zero means that the
    // respective signal physically reaches the ESP32-S3 pin.
    int last_vsync = gpio_get_level(static_cast<gpio_num_t>(PIN_VSYNC));
    int last_href = gpio_get_level(static_cast<gpio_num_t>(PIN_HREF));
    int last_pclk = gpio_get_level(static_cast<gpio_num_t>(PIN_PCLK));
    uint32_t vsync_changes = 0;
    uint32_t href_changes = 0;
    uint32_t pclk_changes = 0;
    const uint32_t started = micros();

    while (micros() - started < 100000) {
        const int vsync = gpio_get_level(static_cast<gpio_num_t>(PIN_VSYNC));
        const int href = gpio_get_level(static_cast<gpio_num_t>(PIN_HREF));
        const int pclk = gpio_get_level(static_cast<gpio_num_t>(PIN_PCLK));

        vsync_changes += vsync != last_vsync;
        href_changes += href != last_href;
        pclk_changes += pclk != last_pclk;
        last_vsync = vsync;
        last_href = href;
        last_pclk = pclk;
    }

    Serial.printf("Signal activity (100 ms): VS=%u, HS=%u, PC=%u\n",
                  static_cast<unsigned>(vsync_changes),
                  static_cast<unsigned>(href_changes),
                  static_cast<unsigned>(pclk_changes));
}

void setup()
{
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    delay(1500);

    Serial.println("\n=== Native OV5640 camera self-test ===");
    Serial.printf("PSRAM: %s\n", psramFound() ? "OK" : "NOT FOUND");

    pinMode(CAM_ENABLE, OUTPUT);
    digitalWrite(CAM_ENABLE, LOW);
    delay(500);

    camera_config_t config = {};
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = PIN_D0;
    config.pin_d1 = PIN_D1;
    config.pin_d2 = PIN_D2;
    config.pin_d3 = PIN_D3;
    config.pin_d4 = PIN_D4;
    config.pin_d5 = PIN_D5;
    config.pin_d6 = PIN_D6;
    config.pin_d7 = PIN_D7;
    config.pin_xclk = PIN_XCLK;
    config.pin_pclk = PIN_PCLK;
    config.pin_vsync = PIN_VSYNC;
    config.pin_href = PIN_HREF;
    config.pin_sccb_sda = PIN_SIOD;
    config.pin_sccb_scl = PIN_SIOC;
    config.pin_pwdn = -1;
    config.pin_reset = -1;

    // The Adafruit breakout defaults to EXT XCLK and documents a 24 MHz input.
    config.xclk_freq_hz = 24000000;
    config.pixel_format = TEST_PIXEL_FORMAT;
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
    config.fb_location = CAMERA_FB_IN_PSRAM;

    const esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("INIT FAILED: 0x%X\n", err);
        return;
    }

    sensor_t *sensor = esp_camera_sensor_get();
    Serial.printf("OV5640 PID: 0x%04X\n", sensor->id.PID);
    sensor->set_framesize(sensor, FRAMESIZE_QVGA);

    delay(200);
    report_signal_activity();
    Serial.println("Capturing frames (native RGB565)...");
    for (int frame_no = 1; ; ++frame_no) {
        camera_fb_t *frame = esp_camera_fb_get();
        if (frame == nullptr) {
            Serial.printf("Frame %d: capture failed\n", frame_no);
            delay(1000);
            continue;
        }

        Serial.printf("Frame %d: %ux%u, %u bytes, format %d\n",
                      frame_no,
                      static_cast<unsigned>(frame->width),
                      static_cast<unsigned>(frame->height),
                      static_cast<unsigned>(frame->len),
                      frame->format);
        esp_camera_fb_return(frame);
        delay(1000);
    }
}

void loop()
{
    delay(1000);
}
