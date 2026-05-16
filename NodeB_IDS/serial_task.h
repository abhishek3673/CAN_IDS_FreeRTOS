// serial_task.h
#pragma once
#include "shared.h"

void task_serial(void* pvParameters) {
  Serial.println("[SERIAL] Logger task started");

  DisplayState local;

  for (;;) {
    if (xSemaphoreTake(oledMutex, pdMS_TO_TICKS(30)) == pdTRUE) {
      memcpy(&local, &dispState, sizeof(DisplayState));
      xSemaphoreGive(oledMutex);
    }

    Serial.print("PKT:");
    Serial.print(local.packetCount);
    Serial.print(" | ID:0x");
    Serial.print(local.lastID, HEX);
    Serial.print(" | D:");
    for (int i = 0; i < local.lastLen; i++) {
      if (local.lastData[i] < 0x10) Serial.print("0");
      Serial.print(local.lastData[i], HEX);
      Serial.print(" ");
    }
    Serial.print("| AL:");
    Serial.print(local.alertCount);
    Serial.print(" | FL:");
    Serial.println(local.floodRate);

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

