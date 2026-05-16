// NodeB_IDS.ino
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include "shared.h"
#include "can_rx_task.h"
#include "ids_task.h"
#include "display_task.h"
#include "serial_task.h"

// ── GLOBAL HANDLES ─────────────────────────────────────────────
QueueHandle_t     canQueue;
SemaphoreHandle_t oledMutex;
DisplayState      dispState;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  // Queue: holds 20 CAN frames max
  canQueue  = xQueueCreate(20, sizeof(CANFrame));
  oledMutex = xSemaphoreCreateMutex();

  if (!canQueue || !oledMutex) {
    Serial.println("FATAL: Queue/Mutex create FAIL");
    while (1);
  }

  memset(&dispState, 0, sizeof(DisplayState));

  // Create tasks
  //                              fn             name          stack   param  priority  handle
  xTaskCreate(task_can_rx,    "CAN_RX",    4096, NULL, 5, NULL);  // HIGH
  xTaskCreate(task_ids,       "IDS",       4096, NULL, 5, NULL);  // HIGH
  xTaskCreate(task_display,   "DISPLAY",   4096, NULL, 2, NULL);  // LOW
  xTaskCreate(task_serial,    "SERIAL",    2048, NULL, 1, NULL);  // LOW

  Serial.println("All tasks created. FreeRTOS scheduler running.");
  // setup() returns → scheduler takes over
}

void loop() {
  // Intentionally empty. FreeRTOS owns execution.
  vTaskDelay(portMAX_DELAY);
}