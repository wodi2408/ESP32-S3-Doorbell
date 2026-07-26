#include <Arduino.h>

#include "camera.h"
#include "network.h"
#include "http_server.h"

void setup()
{
    Serial.begin(115200);
    Serial.setDebugOutput(true);
    delay(2000);

    // Bring up the camera before Wi-Fi; RGB565 capture is most stable when
    // the camera driver owns its resources before the network starts.
    if (!camera_begin())
    {
        while (true)
            delay(1000);
    }

    if (!network_begin())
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
