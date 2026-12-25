// What the noise monitor works out from the microphone's numbers: how loud it is, as a person hears
// it, and whether it has been loud for long. It uses no Arduino code, so it can also be tested on a
// computer. Sound goes in number by number and only sums are kept, so nothing here can be played back.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace loudness {

constexpr uint32_t kMinute = 60000;

// The microphone is read over SPI: 2,000,000 bits a second, 64 for each moment in time.
constexpr float kRateHz = 31250;
constexpr size_t kFrameBytes = 8;

// Its maker states that a tone of 94 dB peaks 26 dB below the largest number, so that one is 120 dB.
constexpr float kFullScale = 8388608;  // 2^23
constexpr float kFullScaleDb = 120;

// The number in one frame of the left channel: the first bit is empty, and 24 bits follow.
inline int32_t decodeFrame(const uint8_t f[kFrameBytes]) {
  const uint32_t word = static_cast<uint32_t>(f[0]) << 24 | static_cast<uint32_t>(f[1]) << 16 | static_cast<uint32_t>(f[2]) << 8 | f[3];
  return static_cast<int32_t>(word << 1) >> 8;
}

// The A curve of IEC 61672: ears hear deep and very high tones less well. Six simple filters in a
// row, four that hold back deep tones and two that hold back high ones.
class AWeighting {
 public:
  AWeighting() {
    const float corners[4] = {20.599f, 20.599f, 107.653f, 737.862f};
    for (int i = 0; i < 4; i++) keep_[i] = expf(-kTurn * corners[i] / kRateHz);
    fall_ = expf(-kTurn * 12194.2f / kRateHz);
  }
  void reset() { *this = AWeighting(); }

  float next(float x) {
    for (int i = 0; i < 4; i++) {
      const float y = keep_[i] * out_[i] + (1 + keep_[i]) / 2 * (x - in_[i]);
      in_[i] = x;
      out_[i] = y;
      x = y;
    }
    for (int i = 0; i < 2; i++) {
      // The small share of the last input makes up for the limited sampling rate.
      const float y = fall_ * low_[i] + (1 - fall_) / (1 + kMix) * (x + kMix * lowIn_[i]);
      lowIn_[i] = x;
      low_[i] = y;
      x = y;
    }
    return x * kGain;
  }

 private:
  static constexpr float kTurn = 6.2831853f;
  static constexpr float kMix = 0.1f;
  static constexpr float kGain = 1.2571f;  // makes it 1 at 1000 Hz
  float keep_[4], fall_;
  float in_[4] = {}, out_[4] = {}, low_[2] = {}, lowIn_[2] = {};
};

inline float toDb(float energy) { return energy > 0 ? 10 * log10f(energy) : -99; }
inline float toEnergy(float db) { return powf(10, db / 10); }

struct Level {
  float average;  // over the whole second, in dB(A)
  float loudest;  // its loudest eighth of a second
};

// Measures one second of sound, after the filters have settled for an eighth of a second.
class Meter {
 public:
  static constexpr uint32_t kStep = 3906;  // an eighth of a second
  static constexpr uint32_t kSteps = 8;

  void reset() { *this = Meter(); }
  bool done() const { return steps_ > kSteps; }

  void add(int32_t raw) {
    if (done()) return;
    if (count_ == 0 && steps_ == 0) first_ = raw;
    if (raw != first_) alive_ = true;
    const float x = filter_.next(raw / kFullScale);
    sum_ += x * x;
    if (++count_ < kStep) return;
    if (steps_ > 0) {  // the first one only lets the filters settle
      total_ += sum_;
      if (sum_ > most_) most_ = sum_;
    }
    sum_ = 0;
    count_ = 0;
    steps_++;
  }

  // False if this can't be a working microphone: even in silence it has some noise of its own.
  bool result(Level& out) const {
    if (!done() || !alive_) return false;
    // A tone's average square is half that of its peak, which is what kFullScaleDb is about.
    out.average = toDb(2 * total_ / (kStep * kSteps)) + kFullScaleDb;
    out.loudest = toDb(2 * most_ / kStep) + kFullScaleDb;
    return out.average > 10;
  }

 private:
  AWeighting filter_;
  float sum_ = 0, total_ = 0, most_ = 0;
  uint32_t count_ = 0, steps_ = 0;
  int32_t first_ = 0;
  bool alive_ = false;
};

// Puts the seconds between two reports together. Loudness is averaged as energy, as sound level
// meters do, so a few loud moments count for more than many quiet ones.
class Summary {
 public:
  void add(const Level& level) {
    energy_ += toEnergy(level.average);
    count_++;
    if (count_ == 1 || level.loudest > loudest_) loudest_ = level.loudest;
  }
  void clear() { *this = Summary(); }
  bool empty() const { return count_ == 0; }
  float average() const { return toDb(energy_ / count_); }
  float loudest() const { return loudest_; }

 private:
  float energy_ = 0, loudest_ = 0;
  uint32_t count_ = 0;
};

// Counts loud time up and quiet time down at the same pace. A slammed door is forgotten, and a
// pause between two songs does not start it afresh.
class LoudClock {
 public:
  // now is millis(), needed is how long it may be loud.
  void hear(float db, uint32_t now, float limit, uint32_t needed) {
    if (started_) {
      uint32_t passed = now - heardAt_;
      if (passed > kLongestStep) passed = kLongestStep;  // do not guess about a gap
      if (loud_) loudMs_ += passed;
      else loudMs_ = loudMs_ > passed ? loudMs_ - passed : 0;
    }
    if (loudMs_ > needed) loudMs_ = needed;
    if (loudMs_ >= needed) alarm_ = true;
    else if (loudMs_ <= needed / 2) alarm_ = false;
    started_ = true;
    heardAt_ = now;
    loud_ = db > limit;
  }
  bool alarm() const { return alarm_; }

 private:
  static constexpr uint32_t kLongestStep = 2 * kMinute;
  bool started_ = false, loud_ = false, alarm_ = false;
  uint32_t heardAt_ = 0, loudMs_ = 0;
};

}  // namespace loudness
