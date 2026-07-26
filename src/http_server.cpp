#include "http_server.h"

#include <Arduino.h>
#include <WiFi.h>
#include <cstring>
#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "camera.h"
#include "img_converters.h"

namespace {

httpd_handle_t server = nullptr;
SemaphoreHandle_t camera_mutex = nullptr;
volatile bool snapshot_requested = false;
constexpr char STREAM_CONTENT_TYPE[] = "multipart/x-mixed-replace;boundary=frame";
constexpr char STREAM_BOUNDARY[] = "\r\n--frame\r\n";

esp_err_t handle_root(httpd_req_t *request)
{
    const String html =
        "<!doctype html><html><head><title>ESP32 Doorbell</title></head><body>"
        "<h1>ESP32 Doorbell</h1><p>Status: OK</p><p>IP: " + WiFi.localIP().toString() +
        "</p><p><a href='/snapshot'>Snapshot</a></p>"
        "<p><a href='/stream'>Live-Stream (MJPEG)</a></p>"
        "<img src='/stream' style='max-width:100%;height:auto' alt='Live-Stream'>"
        "</body></html>";

    httpd_resp_set_type(request, "text/html; charset=utf-8");
    return httpd_resp_send(request, html.c_str(), html.length());
}

esp_err_t handle_snapshot(httpd_req_t *request)
{
    snapshot_requested = true;
    if (xSemaphoreTake(camera_mutex, pdMS_TO_TICKS(10000)) != pdTRUE) {
        snapshot_requested = false;
        httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Camera is busy");
        return ESP_FAIL;
    }
    snapshot_requested = false;

    camera_fb_t *fb = camera_capture();
    if (fb == nullptr) {
        xSemaphoreGive(camera_mutex);
        httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "Camera capture failed");
        return ESP_FAIL;
    }

    uint8_t *jpg_buf = nullptr;
    size_t jpg_len = 0;
    const bool converted = fb->format != PIXFORMAT_JPEG;
    const bool ready = converted
        ? frame2jpg(fb, 80, &jpg_buf, &jpg_len)
        : ((jpg_buf = fb->buf), (jpg_len = fb->len), true);

    if (!ready) {
        camera_release(fb);
        xSemaphoreGive(camera_mutex);
        Serial.println("Snapshot: JPEG-Konvertierung fehlgeschlagen");
        httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "JPEG conversion failed");
        return ESP_FAIL;
    }

    httpd_resp_set_type(request, "image/jpeg");
    httpd_resp_set_hdr(request, "Cache-Control", "no-store, no-cache, must-revalidate");
    const esp_err_t result = httpd_resp_send(request,
                                             reinterpret_cast<const char *>(jpg_buf), jpg_len);
    if (converted) {
        free(jpg_buf);
    }
    camera_release(fb);
    xSemaphoreGive(camera_mutex);
    Serial.printf("Snapshot: %u Bytes JPEG\n", static_cast<unsigned>(jpg_len));
    return result;
}

esp_err_t handle_stream(httpd_req_t *request)
{
    httpd_resp_set_type(request, STREAM_CONTENT_TYPE);
    httpd_resp_set_hdr(request, "Access-Control-Allow-Origin", "*");

    while (true) {
        // Give a pending snapshot precedence over the next stream frame.
        if (snapshot_requested) {
            vTaskDelay(pdMS_TO_TICKS(5));
            continue;
        }

        if (xSemaphoreTake(camera_mutex, pdMS_TO_TICKS(2000)) != pdTRUE) {
            return ESP_FAIL;
        }

        camera_fb_t *fb = camera_capture();
        if (fb == nullptr) {
            xSemaphoreGive(camera_mutex);
            Serial.println("Stream: Kamera liefert kein Bild");
            return ESP_FAIL;
        }

        uint8_t *jpg_buf = nullptr;
        size_t jpg_len = 0;
        const bool converted = fb->format != PIXFORMAT_JPEG;
        const bool ready = converted
            ? frame2jpg(fb, 80, &jpg_buf, &jpg_len)
            : ((jpg_buf = fb->buf), (jpg_len = fb->len), true);

        if (!ready) {
            camera_release(fb);
            xSemaphoreGive(camera_mutex);
            Serial.println("Stream: JPEG-Konvertierung fehlgeschlagen");
            return ESP_FAIL;
        }

        char header[96];
        const int header_len = snprintf(header, sizeof(header),
                                        "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
                                        static_cast<unsigned>(jpg_len));

        esp_err_t result = httpd_resp_send_chunk(request, STREAM_BOUNDARY,
                                                  strlen(STREAM_BOUNDARY));
        if (result == ESP_OK) {
            result = httpd_resp_send_chunk(request, header, header_len);
        }
        if (result == ESP_OK) {
            result = httpd_resp_send_chunk(request,
                                           reinterpret_cast<const char *>(jpg_buf), jpg_len);
        }
        if (converted) {
            free(jpg_buf);
        }
        camera_release(fb);
        xSemaphoreGive(camera_mutex);

        // Let the snapshot handler acquire the mutex before streaming again.
        vTaskDelay(pdMS_TO_TICKS(5));

        if (result != ESP_OK) {
            // Gewöhnlich hat der Browser den Stream geschlossen.
            return result;
        }
    }
}

} // namespace

void webserver_begin()
{
    camera_mutex = xSemaphoreCreateMutex();
    if (camera_mutex == nullptr) {
        Serial.println("Kamera-Mutex konnte nicht erstellt werden");
        return;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.ctrl_port = 32768;
    config.stack_size = 8192;
    config.lru_purge_enable = true;

    if (httpd_start(&server, &config) != ESP_OK) {
        Serial.println("Webserver konnte nicht gestartet werden");
        return;
    }

    httpd_uri_t root_uri = {};
    root_uri.uri = "/";
    root_uri.method = HTTP_GET;
    root_uri.handler = handle_root;

    httpd_uri_t snapshot_uri = {};
    snapshot_uri.uri = "/snapshot";
    snapshot_uri.method = HTTP_GET;
    snapshot_uri.handler = handle_snapshot;

    httpd_uri_t stream_uri = {};
    stream_uri.uri = "/stream";
    stream_uri.method = HTTP_GET;
    stream_uri.handler = handle_stream;

    httpd_register_uri_handler(server, &root_uri);
    httpd_register_uri_handler(server, &snapshot_uri);
    httpd_register_uri_handler(server, &stream_uri);

    Serial.println();
    Serial.println("================================");
    Serial.println("Webserver gestartet");
    Serial.print("http://");
    Serial.println(WiFi.localIP());
    Serial.println("  /snapshot  einzelnes JPEG-Bild");
    Serial.println("  /stream    MJPEG-Live-Stream");
    Serial.println("================================");
}

void webserver_loop()
{
    // esp_http_server läuft in einem eigenen FreeRTOS-Task.
}
