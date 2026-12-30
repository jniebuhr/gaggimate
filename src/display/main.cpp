#include "main.h"
#include <display/util/PsramWsBuffer.h>

#ifndef GAGGIMATE_HEADLESS
#include <lvgl.h>
#endif

Controller controller;

void setup() {
    heap_caps_malloc_extmem_enable(MALLOC_PSRAM_FROM); // before the screen, Wi-Fi and Bluetooth start
    Serial.begin(115200);
    controller.setup();
}

void loop() {
    controller.loop();
    delay(50);
}
