#include "http_server.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

#include "camera.h"
#include "img_converters.h"

WebServer server(80);

void handleRoot()
{
    String html;

    html += "<html><head>";
    html += "<title>ESP32 Doorbell</title>";
    html += "<meta http-equiv='refresh' content='5'>";
    html += "</head><body>";

    html += "<h1>ESP32 Doorbell</h1>";

    html += "<p>Status: OK</p>";

    html += "<p>IP: ";
    html += WiFi.localIP().toString();
    html += "</p>";

    html += "<p><a href='/snapshot'>Snapshot</a></p>";

    html += "</body></html>";

    server.send(200, "text/html", html);
}

void handleSnapshot()
{
    camera_fb_t *fb = camera_capture();

    if (fb == nullptr)
    {
        server.send(500, "text/plain", "Kamera Fehler");
        return;
    }

    uint8_t *jpg_buf = nullptr;
    size_t jpg_len = 0;

    if (fb->format == PIXFORMAT_JPEG)
    {
        server.sendHeader("Content-Type", "image/jpeg");
        server.sendHeader("Content-Length", String(fb->len));

        server.send(200);

        WiFiClient client = server.client();
        client.write(fb->buf, fb->len);

        camera_release(fb);
        return;
    }

    bool ok = frame2jpg(fb, 85, &jpg_buf, &jpg_len);

    camera_release(fb);

    if (!ok)
    {
        server.send(500, "text/plain", "JPEG Konvertierung fehlgeschlagen");
        return;
    }

    server.sendHeader("Content-Type", "image/jpeg");
    server.sendHeader("Content-Length", String(jpg_len));

    server.send(200);

    WiFiClient client = server.client();
    client.write(jpg_buf, jpg_len);

    free(jpg_buf);
}
void webserver_begin()
{
    server.on("/", HTTP_GET, handleRoot);
    server.on("/snapshot", HTTP_GET, handleSnapshot);

    server.begin();

    Serial.println();
    Serial.println("================================");
    Serial.println("Webserver gestartet");
    Serial.print("http://");
    Serial.println(WiFi.localIP());
    Serial.println("================================");
}

void webserver_loop()
{
    server.handleClient();
}