#include <Arduino.h>

#include "camera.h"
#include "network.h"
#include "http_server.h"

void setup()
{
    Serial.begin(115200);
    delay(2000);

    if (!network_begin())
    {
        while (true)
            delay(1000);
    }

    if (!camera_begin())
    {
        while (true)
            delay(1000);
    }

    webserver_begin();
}

void loop()
{
    webserver_loop();
}