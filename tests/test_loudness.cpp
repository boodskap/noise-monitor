// Checks the loudness calculation against known sounds. Runs on a computer: tests/run.sh
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

#include "../firmware/noise_monitor/loudness.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)
static bool near(double a, double b, double by) { return std::fabs(a - b) <= by; }

using namespace loudness;

// What a microphone would send for a tone, by its loudness without any weighting.
static int32_t tone(double db, double hz, uint32_t i, double offset = 0) {
  const double x = std::pow(10, (db - 120) / 20) * std::sin(2 * M_PI * hz * i / kRateHz) + offset;
  const double limited = x > 0.9999999 ? 0.9999999 : x < -1 ? -1 : x;
  return static_cast<int32_t>(std::lround(limited * 8388608.0));
}
static Level measureTone(double db, double hz, double offset = 0) {
  Meter m;
  for (uint32_t i = 0; !m.done(); i++) m.add(tone(db, hz, i, offset));
  Level l = {-1, -1};
  CHECK(m.result(l));
  return l;
}

int main() {
  // The microphone's bits: an empty one, then 24 with the sign first
  const uint8_t one[8] = {0x00, 0x00, 0x00, 0x80}, minusOne[8] = {0x7F, 0xFF, 0xFF, 0x80, 1, 2, 3, 4};
  const uint8_t largest[8] = {0x3F, 0xFF, 0xFF, 0xFF}, lowest[8] = {0x40, 0, 0, 0x7F}, stray[8] = {0x80, 0, 0, 0x80};
  CHECK(decodeFrame(one) == 1 && decodeFrame(minusOne) == -1);
  CHECK(decodeFrame(largest) == 8388607 && decodeFrame(lowest) == -8388608);
  CHECK(decodeFrame(stray) == 1);

  // 1000 Hz counts in full, from a quiet room to a very loud one
  for (int db = 35; db <= 115; db += 10) {
    const Level l = measureTone(db, 1000);
    CHECK(near(l.average, db, 0.1) && near(l.loudest, db, 0.1));
  }
  // The A curve as the standard's table gives it
  const double table[][2] = {{31.5, -39.4}, {63, -26.2}, {125, -16.1}, {250, -8.6}, {500, -3.2}, {1000, 0},
                             {2000, 1.2}, {4000, 1.0}, {8000, -1.1}, {12500, -4.3}};
  for (const auto& t : table) {
    const Level l = measureTone(100, t[0]);
    std::printf("%7.1f Hz: %6.2f dB, table %5.1f\n", t[0], l.average - 100, t[1]);
    CHECK(near(l.average - 100, t[1], t[0] > 10000 ? 1 : 0.3));
  }
  // A steady offset, which every microphone has a little of, is not a sound
  CHECK(near(measureTone(40, 1000, 0.01).average, 40, 0.2));

  // A click is in "loudest" at full height and only a little in the average
  Meter m;
  Level l;
  for (uint32_t i = 0; !m.done(); i++) {
    const uint32_t step = i / Meter::kStep;
    m.add(tone(step == 4 ? 90 : 40, 1000, i));
  }
  CHECK(m.result(l) && near(l.loudest, 90, 0.2) && near(l.average, 90 - 9.03, 0.2));
  // What came before the measured second does not count
  m.reset();
  for (uint32_t i = 0; !m.done(); i++) m.add(tone(i < 2000 ? 100 : 50, 1000, i));
  CHECK(m.result(l) && near(l.average, 50, 0.3));

  // No microphone: nothing but zeros or ones. Silence with a microphone has its own noise.
  for (const int32_t stuck : {0, -1, 8388607}) {
    m.reset();
    while (!m.done()) m.add(stuck);
    CHECK(!m.result(l));
  }
  m.reset();
  std::mt19937 random(1);
  std::normal_distribution<double> noise(0, std::pow(10, (29.0 - 120) / 20) / std::sqrt(2.0) * 8388608);
  while (!m.done()) m.add(static_cast<int32_t>(std::lround(noise(random))));
  CHECK(m.result(l) && l.average > 24 && l.average < 32);
  CHECK(!Meter().result(l));  // not finished

  // Averages are of energy: 80 dB for a tenth of the time is 70 dB
  Summary s;
  CHECK(s.empty());
  for (int i = 0; i < 100; i++) s.add({i < 10 ? 80.0f : 30.0f, i == 3 ? 91.0f : 40.0f});
  CHECK(near(s.average(), 70, 0.05) && near(s.loudest(), 91, 0.001));
  s.clear();
  CHECK(s.empty());
  // A week without a receiver
  for (int i = 0; i < 20160; i++) s.add({60, 65});
  CHECK(near(s.average(), 60, 0.05));

  // Loud for long, across the moment when millis() starts again
  LoudClock c;
  uint32_t now = 0xFFFFFFFF - 5 * kMinute;
  const uint32_t half = kMinute / 2;
  auto hear = [&](int minutes, float db) { for (int i = 0; i < minutes * 2; i++) c.hear(db, now += half, 75, 10 * kMinute); };
  hear(5, 60);
  hear(9, 80);
  CHECK(!c.alarm());
  hear(2, 80);
  CHECK(c.alarm());
  hear(2, 60);  // a pause between songs
  CHECK(c.alarm());
  hear(60, 85);
  hear(4, 60);
  CHECK(c.alarm());
  hear(3, 60);  // it does not take an hour to forget an hour
  CHECK(!c.alarm());
  // A short bang is forgotten, and a long gap counts for two minutes at most
  LoudClock d;
  d.hear(95, 0, 75, 10 * kMinute);
  d.hear(95, 60 * kMinute, 75, 10 * kMinute);
  CHECK(!d.alarm());

  std::printf(failures ? "%d checks failed\n" : "Loudness: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
