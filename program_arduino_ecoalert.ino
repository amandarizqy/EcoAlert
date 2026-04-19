#include <Wire.h>
#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// -------- PIN SENSOR --------
#define HUJAN_PIN A0
#define SOIL_PIN  A1
#define BUZZER_PIN 8

// -------- PIN LORA --------
#define LORA_SS    10
#define LORA_RST   9
#define LORA_DIO0  2

Adafruit_MPU6050 mpu;

// -------- NILAI OFFSET AWAL --------
float offsetAX = 10.8; 
float offsetAY = 40.0;
float offsetAZ = -1.2;
float offsetGX = -0.16;
float offsetGY = 0.12;
float offsetGZ = -0.01;

unsigned long lastSend = 0;
const long interval = 5000; 

void setup() {
  Serial.begin(9600);
  while (!Serial);

  pinMode(HUJAN_PIN, INPUT);
  pinMode(SOIL_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Test Buzzer saat startup
  digitalWrite(BUZZER_PIN, HIGH);
  delay(200);
  digitalWrite(BUZZER_PIN, LOW);

  if (!mpu.begin()) {
    Serial.println("MPU6050 tidak terdeteksi!");
    while (1);
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_2_G); 
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa gagal start!");
    while (1);
  }
  Serial.println("Sistem Transceiver Siap...");
}

void loop() {
  unsigned long now = millis();

  // 1. BAGIAN PENGIRIMAN (Setiap 5 Detik)
  if (now - lastSend > interval) {
    lastSend = now;

    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    // Hitung Getaran
    float devAX = a.acceleration.x - offsetAX;
    float devAY = a.acceleration.y - offsetAY;
    float devAZ = a.acceleration.z - offsetAZ;
    float getarAcc = sqrt(pow(devAX, 2) + pow(devAY, 2) + pow(devAZ, 2));

    // Klasifikasi Data
    int kGetar = (getarAcc < 0.5) ? 2 : (getarAcc <= 2.0 ? 1 : 0);
    int hujanValue = analogRead(HUJAN_PIN);
    int soilValue  = analogRead(SOIL_PIN);
    int kCuaca = (hujanValue < 400) ? 0 : (hujanValue <= 800 ? 1 : 2);
    int kTanah = (soilValue < 400) ? 0 : (soilValue <= 700 ? 1 : 2);

    // Kirim ke LoRa
    String dataKirim = String(kCuaca) + "," + String(kGetar) + "," + String(kTanah);
    Serial.print("Kirim Data: "); Serial.println(dataKirim);

    LoRa.beginPacket();
    LoRa.print(dataKirim);
    LoRa.endPacket();
  }

  // 2. BAGIAN PENERIMAAN (Mengecek balasan dari ESP32 setiap saat)
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }

    Serial.print("Balasan dari ESP32: ");
    Serial.println(incoming);

    // Cek apakah data mengandung kata "KODE:"
    int posKode = incoming.indexOf("KODE:");
    if (posKode != -1) {
      String sKondisi = incoming.substring(posKode + 5);
      int kondisi = sKondisi.toInt();

      Serial.print("Kondisi Terdeteksi: "); Serial.println(kondisi);

      // Logika Buzzer berdasarkan Nilai Kondisi:
      // 0 = BAHAYA (Buzzer bunyi terus)
      // 1 = SIAGA (Buzzer putus-putus cepat)
      // 2 = WASPADA (Buzzer putus-putus lambat)
      // 3 = AMAN (Buzzer mati)
      
      if (kondisi == 0) {
        digitalWrite(BUZZER_PIN, HIGH); 
      } 
      else if (kondisi == 1) {
        // Bunyi Siaga
        digitalWrite(BUZZER_PIN, HIGH); delay(100);
        digitalWrite(BUZZER_PIN, LOW);
      }
      else if (kondisi == 2) {
        // Bunyi Waspada
        digitalWrite(BUZZER_PIN, HIGH); delay(500);
        digitalWrite(BUZZER_PIN, LOW);
      }
      else if (kondisi == 3) {
        digitalWrite(BUZZER_PIN, LOW);
      }
    }
  }
}