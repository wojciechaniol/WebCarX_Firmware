#include "Periph.h"
#include "Config.h"
#include "Underglow.h"
#include "Audio.h"
#include "Storage.h"
#include "Logger.h"

namespace {

void periphTask(void*) {
  Underglow::begin();  // first, so the strip is dark right after power-on
  Audio::begin();      // takes a few seconds (DFPlayer reset)

  for (;;) {
    Underglow::update();
    Audio::update();
    Storage::update();
    vTaskDelay(pdMS_TO_TICKS(PERIPH_TASK_PERIOD_MS));
  }
}

}

namespace Periph {

void begin() {
  const BaseType_t ok = xTaskCreatePinnedToCore(periphTask, "periph", PERIPH_TASK_STACK,
                                                nullptr, PERIPH_TASK_PRIO, nullptr,
                                                PERIPH_TASK_CORE);
  if (ok != pdPASS) Logger::add("Periph: cannot start task!");
}

}
