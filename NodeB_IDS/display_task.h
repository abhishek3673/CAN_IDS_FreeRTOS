// display_task.h
#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "shared.h"

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDR     0x3C

static Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void task_display(void* pvParameters) {
  // Init OLED
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[DISPLAY] OLED init FAIL");
    vTaskDelete(NULL);
  }
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println("CAN IDS Boot...");
  oled.display();
  Serial.println("[DISPLAY] OLED OK");

  DisplayState local;  // local copy to minimize mutex hold time

  for (;;) {
    // Take snapshot of shared state
    if (xSemaphoreTake(oledMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      memcpy(&local, &dispState, sizeof(DisplayState));
      xSemaphoreGive(oledMutex);
    }

    oled.clearDisplay();
    oled.setCursor(0, 0);

    bool showAlert = local.alertActive &&
                     ((uint32_t)millis() - local.alertTime < 2000);

    if (showAlert) {
      // ── Alert screen ───────────────────────────────────
      oled.setTextSize(1);
      oled.println("!!! ALERT !!!");
      oled.println(local.alertMsg);
      oled.print("Alerts: ");
      oled.println(local.alertCount);
      oled.print("Pkts:   ");
      oled.println(local.packetCount);
    } else {
      // Clear alert flag
      if (xSemaphoreTake(oledMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        dispState.alertActive = false;
        xSemaphoreGive(oledMutex);
      }

      // ── Normal screen ──────────────────────────────────
      // Row 0: CAN ID
      oled.print("ID: 0x");
      oled.println(local.lastID, HEX);

      // Row 1-2: Data bytes
      oled.print("D: ");
      for (int i = 0; i < local.lastLen && i < 4; i++) {
        if (local.lastData[i] < 0x10) oled.print("0");
        oled.print(local.lastData[i], HEX);
        oled.print(" ");
      }
      oled.println();
      if (local.lastLen > 4) {
        oled.print("   ");
        for (int i = 4; i < local.lastLen; i++) {
          if (local.lastData[i] < 0x10) oled.print("0");
          oled.print(local.lastData[i], HEX);
          oled.print(" ");
        }
        oled.println();
      }

      // Row 3: Counters
      oled.print("Pkts:");
      oled.print(local.packetCount);
      oled.print(" Al:");
      oled.println(local.alertCount);

      // Row 4: Flood rate
      oled.print("Flood/s: ");
      oled.println(local.floodRate);
    }

    oled.display();
    vTaskDelay(pdMS_TO_TICKS(300));  // refresh 3Hz — no flicker
  }
}