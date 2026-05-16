// can_rx_task.h
#pragma once
#include <mcp_can.h>
#include "shared.h"

#define CAN_CS_PIN  5
#define CAN_INT_PIN 4

static MCP_CAN CAN_BUS(CAN_CS_PIN);

void task_can_rx(void* pvParameters) {
  // Init MCP2515
  while (CAN_BUS.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) != CAN_OK) {
    Serial.println("[CAN_RX] MCP2515 init FAIL, retry...");
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  CAN_BUS.setMode(MCP_NORMAL);
  pinMode(CAN_INT_PIN, INPUT);
  Serial.println("[CAN_RX] MCP2515 OK");

  CANFrame frame;

  for (;;) {
    if (!digitalRead(CAN_INT_PIN)) {  // INT low = msg waiting
      long unsigned int rxId;
      unsigned char rxLen = 0;
      unsigned char rxBuf[8];

      CAN_BUS.readMsgBuf(&rxId, &rxLen, rxBuf);

      frame.id           = (uint32_t)rxId;
      frame.len          = rxLen;
      frame.timestamp_ms = (uint32_t)millis();
      memcpy(frame.data, rxBuf, rxLen);

      // Push to queue (don't block if full — drop frame, stay real-time)
      xQueueSend(canQueue, &frame, 0);
    }

    vTaskDelay(pdMS_TO_TICKS(1));  // yield 1ms — stay responsive
  }
}