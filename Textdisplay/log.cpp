#include "log.h"
#include <stdarg.h>

namespace logbook {
namespace {
#if CONFIG_IDF_TARGET_ESP32S2
constexpr int LINES = 24, LENGTH = 112;   // wenig Arbeitsspeicher
#else
constexpr int LINES = 40, LENGTH = 112;
#endif
char            (*lines)[LENGTH] = nullptr;   // vom Heap, der feste Speicher des ESP32-S2 ist fast voll
int               next = 0, count = 0;
SemaphoreHandle_t mutex = nullptr;
}  // namespace

void begin() {
  mutex = xSemaphoreCreateMutex();
  lines = static_cast<char(*)[LENGTH]>(malloc(LINES * LENGTH));
}

void add(const char* format, ...) {
  char line[LENGTH];
  const size_t n = snprintf(line, sizeof(line), "+%lu s  ", (unsigned long)(millis() / 1000));
  va_list args;
  va_start(args, format);
  vsnprintf(line + n, sizeof(line) - n, format, args);
  va_end(args);
  if (lines) {
    xSemaphoreTake(mutex, portMAX_DELAY);
    strcpy(lines[next], line);
    next = (next + 1) % LINES;
    if (count < LINES) count++;
    xSemaphoreGive(mutex);
  }
  Serial.println(line);
}

String text() {
  String out;
  out.reserve(LINES * 60);
  xSemaphoreTake(mutex, portMAX_DELAY);
  for (int i = 0; i < count; i++) {
    out += lines[(next - count + i + LINES) % LINES];
    out += '\n';
  }
  xSemaphoreGive(mutex);
  return out;
}
}  // namespace logbook
