# Native OV5640 camera self-test

This independent PlatformIO project bypasses the doorbell firmware, Wi-Fi and HTTP server. It uses the ESP32 camera driver directly with the Adafruit OV5640's documented 24 MHz external clock mode and starts in RGB565 capture mode.

Open the `camera-native-test` folder in VS Code, then build, upload and open the serial monitor at 115200 baud.

Expected result:

```
OV5640 PID: 0x5640
Capturing frames (native RGB565)...
Frame 1: 320x240, ... bytes, format 0
```
