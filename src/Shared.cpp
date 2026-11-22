
#include "Shared.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>

namespace Shared {
// Main task only
VehicleState vehicle;
SensorData sensors;

// Cross-task single values (volatile = always read from memory, never cached):
volatile uint8_t radioTrack = 0;
volatile bool appAlive = false;
volatile bool underglowOn = false;

static Settings _settings;
static uint32_t _settingsVersion = 0;
static SemaphoreHandle_t _mutex  = nullptr; // protects _settings and _settingsVersion
static QueueHandle_t _audioQ = nullptr; // main -> periph audio commands

static constexpr uint8_t AUDIO_QUEUE_LEN = 8;

void begin() {
  _mutex  = xSemaphoreCreateMutex();
  _audioQ = xQueueCreate(AUDIO_QUEUE_LEN, sizeof(AudioCmd));
  configASSERT(_mutex != nullptr); // first call begin()
  configASSERT(_audioQ != nullptr);
}

Settings settings() {
  configASSERT(_mutex != nullptr);
  xSemaphoreTake(_mutex, portMAX_DELAY); // portMAX_DELAY from RTOS - wait till resources are available
  Settings copy = _settings;
  xSemaphoreGive(_mutex);
  return copy;
}

void setSettings(const Settings& s) {
  configASSERT(_mutex != nullptr);
  xSemaphoreTake(_mutex, portMAX_DELAY);
  _settings = s;
  _settingsVersion++;
  xSemaphoreGive(_mutex);
}

uint32_t settingsVersion() {
  configASSERT(_mutex != nullptr);
  xSemaphoreTake(_mutex, portMAX_DELAY);
  const uint32_t v = _settingsVersion;
  xSemaphoreGive(_mutex);
  return v;
}

bool pushAudio(const AudioCmd& c) {
  configASSERT(_audioQ != nullptr);
  return xQueueSend(_audioQ, &c, 0) == pdTRUE; // true in RTOS
}

bool popAudio(AudioCmd& c) {
  configASSERT(_audioQ != nullptr);
  return xQueueReceive(_audioQ, &c, 0) == pdTRUE;
}

}