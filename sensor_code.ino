#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

const int SD_CS = 10;
const int TRIG_PIN = 6;
const int ECHO_PIN = 7;
const uint16_t LOG_HZ = 50;
const uint32_t LOG_PERIOD_MS = 1000UL / LOG_HZ;
const uint32_t FLUSH_EVERY_MS = 1000;

File logFile;
Adafruit_MPU6050 mpu;

uint32_t lastLogMs = 0;
uint32_t lastFlushMs = 0;

float readDistanceMeters() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duration == 0) return NAN;

  return (duration * 0.000343f) / 2.0f;
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Wire.begin();

  if (!mpu.begin()) {
    while (1) {}
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  if (!SD.begin(SD_CS)) {
    while (1) {}
  }

  logFile = SD.open("log.csv", FILE_WRITE);
  if (!logFile) {
    while (1) {}
  }

  if (logFile.size() == 0) {
    logFile.println("t_ms,distance_m,ax_mps2,ay_mps2,az_mps2,gx_rps,gy_rps,gz_rps");
    logFile.flush();
  }

  lastLogMs = millis();
  lastFlushMs = lastLogMs;
}

void loop() {
  uint32_t now = millis();

  if (now - lastLogMs >= LOG_PERIOD_MS) {
    lastLogMs += LOG_PERIOD_MS;

    float d = readDistanceMeters();

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    logFile.print(now);
    logFile.print(',');

    if (isnan(d)) logFile.print("NaN");
    else logFile.print(d, 6);
    logFile.print(',');

    logFile.print(a.acceleration.x, 6);
    logFile.print(',');
    logFile.print(a.acceleration.y, 6);
    logFile.print(',');
    logFile.print(a.acceleration.z, 6);
    logFile.print(',');
    logFile.print(g.gyro.x, 6);
    logFile.print(',');
    logFile.print(g.gyro.y, 6);
    logFile.print(',');
    logFile.println(g.gyro.z, 6);

    Serial.print(now);
    Serial.print(',');
    if (isnan(d)) Serial.print("NaN");
    else Serial.print(d, 6);
    Serial.print(',');
    Serial.print(a.acceleration.x, 6);
    Serial.print(',');
    Serial.print(a.acceleration.y, 6);
    Serial.print(',');
    Serial.print(a.acceleration.z, 6);
    Serial.print(',');
    Serial.print(g.gyro.x, 6);
    Serial.print(',');
    Serial.print(g.gyro.y, 6);
    Serial.print(',');
    Serial.println(g.gyro.z, 6);
  }

  if (now - lastFlushMs >= FLUSH_EVERY_MS) {
    lastFlushMs = now;
    logFile.flush();
  }
}
