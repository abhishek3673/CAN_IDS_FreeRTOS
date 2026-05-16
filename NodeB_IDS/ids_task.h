// ids_task.h
#pragma once
#include "shared.h"

// ── WHITELIST ──────────────────────────────────────────────────
static const uint32_t WHITELIST[] = { 0x0C0, 0x0D0, 0x110, 0x130, 0x100 };
static const int WHITELIST_SIZE   = 5;

// ── IDS STATE ──────────────────────────────────────────────────
static IDTracker  trackers[MAX_TRACKED_IDS];
static int        trackerCount   = 0;
static uint32_t   packetTotal    = 0;
static uint32_t   alertTotal     = 0;

// Flood tracking
static uint32_t   floodWindowStart = 0;
static int        floodCount       = 0;

// ── HELPERS ────────────────────────────────────────────────────
static bool isWhitelisted(uint32_t id) {
  for (int i = 0; i < WHITELIST_SIZE; i++)
    if (WHITELIST[i] == id) return true;
  return false;
}

static bool dataEq(const uint8_t* a, const uint8_t* b, int len) {
  for (int i = 0; i < len; i++)
    if (a[i] != b[i]) return false;
  return true;
}

static IDTracker* getTracker(uint32_t id) {
  for (int i = 0; i < trackerCount; i++)
    if (trackers[i].id == id) return &trackers[i];
  if (trackerCount < MAX_TRACKED_IDS) {
    trackers[trackerCount] = {id, {0}, 0, 0, 0};
    return &trackers[trackerCount++];
  }
  return nullptr;
}

static void raiseAlert(const char* msg) {
  alertTotal++;
  if (xSemaphoreTake(oledMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    dispState.alertCount  = alertTotal;
    dispState.alertActive = true;
    dispState.alertTime   = (uint32_t)millis();
    strncpy(dispState.alertMsg, msg, 63);
    xSemaphoreGive(oledMutex);
  }
  Serial.print("[ALERT] ");
  Serial.println(msg);
}

// ── IDS CHECKS ─────────────────────────────────────────────────
static void checkUnknownID(uint32_t id) {
  if (!isWhitelisted(id)) {
    char buf[50];
    snprintf(buf, sizeof(buf), "FAKE ID: 0x%03X", (unsigned int)id);
    raiseAlert(buf);
  }
}

static void checkFlood(uint32_t now_ms) {
  if (now_ms - floodWindowStart > FLOOD_WINDOW_MS) {
    floodWindowStart = now_ms;
    floodCount = 0;
  }
  floodCount++;

  if (xSemaphoreTake(oledMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    dispState.floodRate = floodCount;
    xSemaphoreGive(oledMutex);
  }

  if (floodCount > FLOOD_THRESHOLD) {
    raiseAlert("CAN FLOOD DETECTED");
  }
}

static void checkReplay(uint32_t id, const uint8_t* data, uint8_t len) {
  IDTracker* t = getTracker(id);
  if (!t) return;

  if (t->lastLen == len && dataEq(t->lastData, data, len)) {
    t->repeatCount++;
    if (t->repeatCount >= REPLAY_THRESHOLD) {
      char buf[50];
      snprintf(buf, sizeof(buf), "REPLAY: 0x%03X x%d", (unsigned int)id, t->repeatCount);
      raiseAlert(buf);
    }
  } else {
    t->repeatCount = 0;
    memcpy(t->lastData, data, len);
    t->lastLen = len;
  }
  t->lastSeen = (uint32_t)millis();
}

// ── TASK ───────────────────────────────────────────────────────
void task_ids(void* pvParameters) {
  CANFrame frame;
  Serial.println("[IDS] Task started");

  for (;;) {
    // Block until frame arrives in queue (max 100ms wait)
    if (xQueueReceive(canQueue, &frame, pdMS_TO_TICKS(100)) == pdTRUE) {
      packetTotal++;

      // Run all IDS checks
      checkUnknownID(frame.id);
      checkFlood(frame.timestamp_ms);
      checkReplay(frame.id, frame.data, frame.len);

      // Update display state (mutex guarded)
      if (xSemaphoreTake(oledMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        dispState.lastID      = frame.id;
        dispState.lastLen     = frame.len;
        dispState.packetCount = packetTotal;
        dispState.alertCount  = alertTotal;
        memcpy(dispState.lastData, frame.data, frame.len);
        xSemaphoreGive(oledMutex);
      }
    }

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}