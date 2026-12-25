// Noise monitor: Seeed XIAO nRF52840 + Wio-SX1262 + a ZTS6672 or ICS-43434 microphone board. Every half minute
// it listens for one second and works out how loud it is. It reports the average and the loudest
// moment, and warns when it has been loud for long. Sound is never kept or sent, only loudness.
// Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "loudness.h"
#include "microphone.h"
#include "sensor_node.h"

constexpr uint8_t PIN_SELECT = D0;  // the board's WS, also called LRCL
constexpr uint8_t PIN_CLOCK = D6;   // SCK or BCLK
constexpr uint8_t PIN_DATA = D7;    // SD or DOUT

constexpr uint8_t FAULT_AFTER = 3;  // failed tries in a row, so that one bad moment is no fault

Microphone microphone(PIN_CLOCK, PIN_SELECT, PIN_DATA);
loudness::Summary summary;  // since the last report that arrived
loudness::LoudClock loud;
uint8_t failures = 0;
bool triedOnce = false;
uint32_t triedAt = 0;
bool measuredAlarm = false, measuredFault = false;  // what the report that is on its way says
bool toldAlarm = false, toldFault = false;          // what the last report that arrived said

float loudLimit() {
  const int32_t db = setting(sensorlink::kThreshold);
  return db < 40 ? 40 : db > 110 ? 110 : db;
}

void listen() {
  loudness::Level level;
  const bool heard = microphone.listen(level);
  triedAt = millis();
  triedOnce = true;
  if (!heard) {
    if (failures < FAULT_AFTER) failures++;
    return;
  }
  failures = 0;
  const float offset = setting(sensorlink::kOffset) / 10.0f;
  level.average += offset;
  level.loudest += offset;
  summary.add(level);
  loud.hear(level.average, triedAt, loudLimit(), setting(sensorlink::kAlarmDelayMin) * loudness::kMinute);
}

bool faulty() { return failures >= FAULT_AFTER; }

// ---------- What sensor_node.h asks for ----------

void prepareSensor() { microphone.begin(); }

// Asked every two seconds while the sensor sleeps.
bool reportNow() {
  if (!triedOnce || millis() - triedAt >= LISTEN_EVERY_MS) {
    if (readBatteryMv() < BATTERY_STOP_MV) triedAt = millis();  // look again later
    else listen();
  }
  return loud.alarm() != toldAlarm || faulty() != toldFault;
}

void measure(sensorlink::Report& report, float) {
  listen();
  if (!summary.empty() && failures == 0) {
    // The receiver takes the first value as the main one.
    report.values.add(sensorlink::kNoise, lroundf(summary.average() * 10));
    report.values.add(sensorlink::kNoisePeak, lroundf(summary.loudest() * 10));
  }
  measuredAlarm = loud.alarm();
  measuredFault = faulty();
  report.values.add(sensorlink::kAlarm, measuredAlarm);
  report.values.add(sensorlink::kSensorFault, measuredFault);
}

void reported(bool delivered) {
  if (!delivered) return;
  toldAlarm = measuredAlarm;
  toldFault = measuredFault;
  summary.clear();
}

void setup() { beginNode(); }
void loop() { runNode(); }
