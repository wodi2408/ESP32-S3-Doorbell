#include "network.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config.h"

bool network_begin()
{
    Serial.println("Verbinde WLAN...");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    uint32_t start = millis();

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");

        if (millis() - start > 30000)
        {
            Serial.println();
            Serial.println("WLAN Timeout!");
            return false;
        }
    }

    Serial.println();
    Serial.println("WLAN verbunden");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    return true;
}