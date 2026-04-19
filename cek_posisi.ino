#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;

void setup(void) {
  Serial.begin(115200);

  // Inisialisasi MPU6050
  if (!mpu.begin()) {
    Serial.println("Gagal menemukan chip MPU6050!");
    while (1) {
      delay(10);
    }
  }

  Serial.println("MPU6050 Siap!");

  // Konfigurasi Rentang Sensor (Opsional)
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  delay(100);
}

void loop() {
  /* Ambil data sensor terbaru */
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  /* Cetak hasil ke Serial Monitor */
  Serial.print("Accel X:");
  Serial.print(a.acceleration.x);
  Serial.print(", Y:");
  Serial.print(a.acceleration.y);
  Serial.print(", Z:");
  Serial.print(a.acceleration.z);
  Serial.print(" m/s^2");

  Serial.print(" | Gyro X:");
  Serial.print(g.gyro.x);
  Serial.print(", Y:");
  Serial.print(g.gyro.y);
  Serial.print(", Z:");
  Serial.print(g.gyro.z);
  Serial.print(" rad/s");

  Serial.print(" | Temp:");
  Serial.print(temp.temperature);
  Serial.println(" degC");

  delay(500); // Jeda 0,5 detik antar pembacaan
}