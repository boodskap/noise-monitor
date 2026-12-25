// Listens to a ZTS6672 or ICS-43434 microphone board for a little over a second and says how loud
// it was. Both speak the same way and have the same sensitivity.
//
// The microphone speaks I2S with 64 clocks for each moment in time, which the nRF52840's own I2S
// unit can't make. Its SPI unit can: the clock is SCK, the numbers come in on MISO, and MOSI sends
// 32 zeros and 32 ones in turn, which is the word select signal. Two buffers take turns without a
// pause between them. They hold 31 ms of sound each, are overwritten all the time, and are wiped at
// the end.
//
// Between two measurements the clock stands still, and the microphone then sleeps by itself. An
// INMP441 board also works, but takes about 0.8 mA while it waits, which empties the battery fast.
#pragma once
#include <Arduino.h>

#include "loudness.h"

class Microphone {
 public:
  Microphone(uint8_t clock, uint8_t select, uint8_t data) : clock_(clock), select_(select), data_(data) {}

  void begin() { rest(); }

  // Takes about 1.2 seconds. False if no working microphone answered.
  bool listen(loudness::Level& out) {
    static loudness::Meter meter;
    meter.reset();
    start();
    bool good = waitFor(NRF_SPIM1->EVENTS_STARTED);
    uint8_t filling = 0;
    uint32_t skip = WAKE_FRAMES;
    while (good && !meter.done()) {
      // The running transfer has its addresses, so these are for the next one.
      NRF_SPIM1->EVENTS_STARTED = 0;
      NRF_SPIM1->RXD.PTR = reinterpret_cast<uint32_t>(sound_[filling ^ 1]);
      good = waitFor(NRF_SPIM1->EVENTS_END) && waitFor(NRF_SPIM1->EVENTS_STARTED);
      NRF_SPIM1->EVENTS_END = 0;
      if (!good) break;
      const uint8_t* block = sound_[filling];
      for (size_t i = 0; i < FRAMES; i++) {
        if (skip) skip--;
        else meter.add(loudness::decodeFrame(block + i * loudness::kFrameBytes));
      }
      filling ^= 1;
    }
    stop();
    return good && meter.result(out);
  }

 private:
  static constexpr size_t FRAMES = 976;
  // The ICS-43434 starts to answer after 20 ms, the ZTS6672 after 50 ms at most. This gives them 60 ms.
  static constexpr uint32_t WAKE_FRAMES = 1875;
  static constexpr uint8_t PPI_CHANNEL = 8;

  static bool waitFor(volatile uint32_t& event) {
    const uint32_t start = millis();
    while (!event) {
      if (millis() - start > 200) return false;
      delay(2);  // the processor sleeps meanwhile
    }
    return true;
  }

  void start() {
    for (size_t i = 0; i < sizeof(words_); i++) words_[i] = i % loudness::kFrameBytes < 4 ? 0x00 : 0xFF;
    digitalWrite(clock_, LOW);
    digitalWrite(select_, LOW);
    pinMode(clock_, OUTPUT);
    pinMode(select_, OUTPUT);
    pinMode(data_, INPUT_PULLDOWN);  // a loose wire then reads as nothing but zeros

    NRF_SPIM1->PSEL.SCK = digitalPinToPinName(clock_);
    NRF_SPIM1->PSEL.MOSI = digitalPinToPinName(select_);
    NRF_SPIM1->PSEL.MISO = digitalPinToPinName(data_);
    NRF_SPIM1->FREQUENCY = SPIM_FREQUENCY_FREQUENCY_M2;
    NRF_SPIM1->CONFIG = 0;  // highest bit first, read on the rising edge
    NRF_SPIM1->ORC = 0;
    NRF_SPIM1->TXD.LIST = 0;
    NRF_SPIM1->RXD.LIST = 0;
    NRF_SPIM1->TXD.PTR = reinterpret_cast<uint32_t>(words_);
    NRF_SPIM1->TXD.MAXCNT = sizeof(words_);
    NRF_SPIM1->RXD.PTR = reinterpret_cast<uint32_t>(sound_[0]);
    NRF_SPIM1->RXD.MAXCNT = sizeof(sound_[0]);
    NRF_SPIM1->INTENCLR = 0xFFFFFFFF;
    NRF_SPIM1->SHORTS = 0;
    NRF_SPIM1->EVENTS_STARTED = 0;
    NRF_SPIM1->EVENTS_END = 0;
    NRF_SPIM1->EVENTS_STOPPED = 0;
    NRF_SPIM1->ENABLE = SPIM_ENABLE_ENABLE_Enabled;
    // Each end starts the next transfer without waiting for the program.
    NRF_PPI->CH[PPI_CHANNEL].EEP = reinterpret_cast<uint32_t>(&NRF_SPIM1->EVENTS_END);
    NRF_PPI->CH[PPI_CHANNEL].TEP = reinterpret_cast<uint32_t>(&NRF_SPIM1->TASKS_START);
    NRF_PPI->CHENSET = 1UL << PPI_CHANNEL;
    NRF_SPIM1->TASKS_START = 1;
  }

  void stop() {
    NRF_PPI->CHENCLR = 1UL << PPI_CHANNEL;
    NRF_SPIM1->TASKS_STOP = 1;
    waitFor(NRF_SPIM1->EVENTS_STOPPED);
    NRF_SPIM1->ENABLE = 0;
    NRF_SPIM1->PSEL.SCK = 0xFFFFFFFF;
    NRF_SPIM1->PSEL.MOSI = 0xFFFFFFFF;
    NRF_SPIM1->PSEL.MISO = 0xFFFFFFFF;
    memset(sound_, 0, sizeof(sound_));
    rest();
  }

  // No clock: the microphone goes to sleep. The word select pin rests high, because the radio board
  // has a 10 kOhm resistor from D0 to 3V3. Held low, it would cost 0.33 mA if D0's pin was not cut.
  void rest() {
    digitalWrite(clock_, LOW);
    digitalWrite(select_, HIGH);
    pinMode(clock_, OUTPUT);
    pinMode(select_, OUTPUT);
    pinMode(data_, INPUT_PULLDOWN);
  }

  uint8_t clock_, select_, data_;
  alignas(4) uint8_t words_[FRAMES * loudness::kFrameBytes];
  alignas(4) uint8_t sound_[2][FRAMES * loudness::kFrameBytes];
};
