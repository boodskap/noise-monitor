// Runs the sketch itself in a pretend room. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "noise_monitor.ino"

static int failures_ = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures_++; } } while (0)

uint32_t fakeMs = 0;
uint16_t fakeBatteryMv = 4000;
float fakeRoomDb = 45;
bool fakeMicrophoneFitted = true;
int fakeListens = 0;

static int earlyReports = 0;
static bool receiverThere = true;
static sensorlink::Report round() {
  sensorlink::Report r;
  measure(r, 25);
  reported(receiverThere);
  return r;
}
// Sleeps as sensor_node.h does. The report of an early wake is sent at once.
static void sleepMinutes(uint32_t minutes) {
  const uint32_t start = millis();
  while (millis() - start < minutes * 60000) {
    if (reportNow()) {
      earlyReports++;
      round();
    }
    delay(2000);
  }
}
static int32_t value(const sensorlink::Report& r, uint8_t code) { return r.values.get(code, -9999); }
static bool near(int32_t a, int32_t b) { return a >= b - 2 && a <= b + 2; }

int main() {
  setup();
  sensorlink::Report r = round();
  CHECK(r.values.list[0].code == sensorlink::kNoise);  // the main value comes first
  CHECK(near(value(r, sensorlink::kNoise), 450) && near(value(r, sensorlink::kNoisePeak), 450));
  CHECK(value(r, sensorlink::kAlarm) == 0 && value(r, sensorlink::kSensorFault) == 0);
  // Only loudness leaves the unit: four numbers
  CHECK(r.values.count == 4);

  // It listens about twice a minute, for a second
  fakeListens = 0;
  sleepMinutes(60);
  CHECK(fakeListens >= 105 && fakeListens <= 120 && earlyReports == 0);

  // One loud minute between two reports shows in both numbers, and only once
  round();
  fakeRoomDb = 90;
  sleepMinutes(1);
  fakeRoomDb = 45;
  sleepMinutes(14);
  r = round();
  CHECK(value(r, sensorlink::kNoise) > 750 && value(r, sensorlink::kNoise) < 800 && near(value(r, sensorlink::kNoisePeak), 900));
  r = round();
  CHECK(near(value(r, sensorlink::kNoise), 450) && near(value(r, sensorlink::kNoisePeak), 450));
  CHECK(earlyReports == 0);

  // A report that got lost is made up for by the next
  fakeRoomDb = 90;
  sleepMinutes(1);
  fakeRoomDb = 45;
  receiverThere = false;
  round();
  receiverThere = true;
  CHECK(near(value(round(), sensorlink::kNoisePeak), 900));

  // Loud for ten minutes: told at once, and once more when it is over
  earlyReports = 0;
  fakeRoomDb = 82;
  sleepMinutes(8);
  CHECK(earlyReports == 0);
  receiverThere = false;
  sleepMinutes(4);
  CHECK(earlyReports > 1);  // it tries again until it is heard
  receiverThere = true;
  sleepMinutes(1);
  earlyReports = 0;
  sleepMinutes(30);
  CHECK(earlyReports == 0 && value(round(), sensorlink::kAlarm) == 1);
  fakeRoomDb = 45;
  sleepMinutes(12);
  CHECK(earlyReports == 1 && value(round(), sensorlink::kAlarm) == 0);

  // A wire comes off: after three failed tries it says so, and gives no numbers
  earlyReports = 0;
  fakeMicrophoneFitted = false;
  sleepMinutes(3);
  CHECK(earlyReports == 1);
  r = round();
  CHECK(value(r, sensorlink::kSensorFault) == 1 && !r.values.find(sensorlink::kNoise) && !r.values.find(sensorlink::kNoisePeak));
  fakeMicrophoneFitted = true;
  sleepMinutes(1);
  CHECK(earlyReports == 2 && value(round(), sensorlink::kSensorFault) == 0);

  // An empty battery is left alone
  fakeBatteryMv = 3200;
  sleepMinutes(2);
  fakeListens = 0;
  sleepMinutes(60);
  CHECK(fakeListens == 0);

  std::printf(failures_ ? "%d checks failed\n" : "Sketch: all checks passed\n", failures_);
  return failures_ ? EXIT_FAILURE : EXIT_SUCCESS;
}
