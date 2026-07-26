#pragma once

#define HOSTNAME "Doorbell"

#define USE_DHCP true

#define CAMERA_JPEG_QUALITY 12

// QVGA is a reliable starting point for the OV5640 MJPEG stream. Raise this
// later (for example to FRAMESIZE_VGA) once camera capture is confirmed.
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA

// One RGB565 framebuffer is the stable choice while Wi-Fi is active.
#define CAMERA_FB_COUNT 1

// Netzwerk auswählen
#define USE_WIFI true
//#define USE_WIFI true


// WLAN
#define WIFI_SSID "FRITZ!Box 7530 UC"
#define WIFI_PASSWORD "14811395193047469112"
