// shared.h
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

// ── CAN FRAME ──────────────────────────────────────────────────
struct CANFrame {
  uint32_t id;
  uint8_t  data[8];
  uint8_t  len;
  uint32_t timestamp_ms;
};

// ── IDS CONFIG ─────────────────────────────────────────────────
#define FLOOD_WINDOW_MS   1000
#define FLOOD_THRESHOLD   30
#define REPLAY_THRESHOLD  5
#define MAX_TRACKED_IDS   20

// ── ID TRACKER ─────────────────────────────────────────────────
struct IDTracker {
  uint32_t id;
  uint8_t  lastData[8];
  uint8_t  lastLen;
  int      repeatCount;
  uint32_t lastSeen;
};

// ── DISPLAY STATE (mutex-guarded) ──────────────────────────────
struct DisplayState {
  uint32_t lastID;
  uint8_t  lastData[8];
  uint8_t  lastLen;
  uint32_t packetCount;
  uint32_t alertCount;
  uint32_t floodRate;
  char     alertMsg[64];
  bool     alertActive;
  uint32_t alertTime;
};

// ── HANDLES (defined in NodeB_IDS.ino) ────────────────────────
extern QueueHandle_t    canQueue;
extern SemaphoreHandle_t oledMutex;
extern DisplayState     dispState;