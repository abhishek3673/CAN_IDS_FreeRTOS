// NodeA_FaultInjector.ino
#include <Arduino.h>
#include <SPI.h>
#include <mcp_can.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define CAN_CS_PIN 5
MCP_CAN CAN_BUS(CAN_CS_PIN);

// ── FRAMES ─────────────────────────────────────────────────────
void sendFrame(uint32_t id, uint8_t* d, uint8_t len) {
  CAN_BUS.sendMsgBuf(id, 0, len, d);
}

void normalTraffic() {
  uint8_t rpm[8]   = {0x07, 0xD0, 0, 0, 0, 0, 0, 0};
  uint8_t spd[8]   = {0x3C, 0, 0, 0, 0, 0, 0, 0};
  uint8_t thr[8]   = {0x4D, 0, 0, 0, 0, 0, 0, 0};
  uint8_t cool[8]  = {0x5A, 0, 0, 0, 0, 0, 0, 0};
  sendFrame(0x0C0, rpm,  8);
  sendFrame(0x0D0, spd,  8);
  sendFrame(0x110, thr,  8);
  sendFrame(0x130, cool, 8);
}

void fakeIDAttack() {
  uint8_t d[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  sendFrame(0xDEAD, d, 8);
  Serial.println("[A] Sent fake ID 0xDEAD");
}

void replayAttack() {
  uint8_t d[8] = {0xAA, 0xBB, 0xCC, 0xDD, 0, 0, 0, 0};
  for (int i = 0; i < 10; i++) {
    sendFrame(0x0C0, d, 8);
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  Serial.println("[A] Replay done: 10x same frame on 0x0C0");
}

void floodAttack() {
  uint8_t d[8] = {0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01};
  for (int i = 0; i < 100; i++) {
    sendFrame(0x100, d, 8);
    vTaskDelay(pdMS_TO_TICKS(5));
  }
  Serial.println("[A] Flood done: 100 pkts");
}

// ── SERIAL MENU TASK ───────────────────────────────────────────
bool continuousMode = false;

void printMenu() {
  Serial.println("\n=== CAN FAULT INJECTOR ===");
  Serial.println("1 - Normal traffic (4 OBD frames)");
  Serial.println("2 - Fake ID (0xDEAD)");
  Serial.println("3 - Replay attack (10x same)");
  Serial.println("4 - Flood (100 pkts, 5ms gap)");
  Serial.println("5 - Continuous normal mode");
  Serial.print("Choice: ");
}

void task_menu(void* pvParameters) {
  printMenu();
  for (;;) {
    if (continuousMode) {
      normalTraffic();
      vTaskDelay(pdMS_TO_TICKS(500));
      if (Serial.available()) {
        Serial.read();
        continuousMode = false;
        Serial.println("\nContinuous mode OFF");
        printMenu();
      }
      continue;
    }

    if (Serial.available()) {
      char c = Serial.read();
      Serial.println(c);
      switch (c) {
        case '1': normalTraffic();  Serial.println("[A] Normal sent"); break;
        case '2': fakeIDAttack();   break;
        case '3': replayAttack();   break;
        case '4': floodAttack();    break;
        case '5':
          continuousMode = true;
          Serial.println("Continuous ON. Any key to stop.");
          break;
        default: break;
      }
      if (!continuousMode) {
        vTaskDelay(pdMS_TO_TICKS(300));
        printMenu();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void setup() {
  Serial.begin(115200);

  while (CAN_BUS.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK) {
    Serial.println("MCP2515 init FAIL, retry...");
    delay(500);
  }
  CAN_BUS.setMode(MCP_NORMAL);
  Serial.println("Node A — CAN OK");

  xTaskCreate(task_menu, "MENU", 4096, NULL, 3, NULL);
}

void loop() {
  vTaskDelay(portMAX_DELAY);
}