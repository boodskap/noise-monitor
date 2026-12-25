// Stands in for the real microphone.h: a room whose loudness the test sets. The numbers a real
// microphone would send go through the real calculation.
#pragma once
#include "Arduino.h"
#include "loudness.h"

extern float fakeRoomDb;  // a tone of 1000 Hz
extern bool fakeMicrophoneFitted;
extern int fakeListens;

class Microphone {
 public:
  Microphone(uint8_t, uint8_t, uint8_t) {}
  void begin() {}
  bool listen(loudness::Level& out) {
    static loudness::Meter meter;
    meter.reset();
    fakeListens++;
    const double peak = pow(10, (fakeRoomDb - 120) / 20) * 8388607;
    for (uint32_t i = 0; !meter.done(); i++) meter.add(fakeMicrophoneFitted ? lround(peak * sin(2 * M_PI * 1000 * i / 31250.0)) : 0);
    delay(1185);
    return meter.result(out);
  }
};
