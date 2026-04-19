#include <SPI.h>
#include <LoRa.h>

#define LORA_SCK  18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_SS    5
#define LORA_RST  14
#define LORA_DIO0 26

// Variabel Global untuk menyimpan data yang diterima
int recCuaca = 2, recGetar = 2, recTanah = 2;
int nilai_lembab, nilai_cuaca, nilai_getar, kondisi;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(433E6)) {
    Serial.println("LoRa gagal dimulai!");
    while (1);
  }

  Serial.println("Transceiver ESP32 Siap...");
}

void loop() {
  int packetSize = LoRa.parsePacket();
  
  if (packetSize) {
    Serial.print("--- Data Masuk --- ");
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }

    Serial.print("Raw Data: ");
    Serial.println(incoming);

    // 1. Pecah data yang masuk
    parseDataLoRa(incoming);

    // 2. Klasifikasikan nilai
    nilai_lembab = klasifikasiTanah(recTanah);
    nilai_cuaca = klasifikasiCuaca(recCuaca);
    nilai_getar = klasifikasiGetar(recGetar);

    // 3. Tentukan Kondisi Akhir
    kondisi = klasifikasiKondisi(nilai_cuaca, nilai_getar, nilai_lembab);

    Serial.print("Status Lokasi: ");
    String statusStr = "";
    if (kondisi == 0)      statusStr = "BAHAYA";
    else if (kondisi == 1) statusStr = "SIAGA";
    else if (kondisi == 2) statusStr = "WASPADA";
    else                   statusStr = "AMAN";
    Serial.println(statusStr);

    // 4. KIRIM BALIK STATUS KE PENGIRIM (TRANSMIT BACK)
    delay(500); // Beri jeda singkat agar LoRa pengirim sudah siap menerima
    Serial.println("Mengirim balik status...");
    
    LoRa.beginPacket();
    LoRa.print("STATUS:" + statusStr + ",KODE:" + String(kondisi));
    LoRa.endPacket();
    
    Serial.println("Status terkirim balik.");
    Serial.println("------------------\n");
  }
}

void parseDataLoRa(String incoming) {
  int comma1 = incoming.indexOf(',');
  int comma2 = incoming.indexOf(',', comma1 + 1);

  if (comma1 != -1 && comma2 != -1) {
    String sCuaca = incoming.substring(0, comma1);
    String sGetar = incoming.substring(comma1 + 1, comma2);
    String sTanah = incoming.substring(comma2 + 1);

    // Mengisi variabel global
    recCuaca = sCuaca.toInt();
    recGetar = sGetar.toInt();
    recTanah = sTanah.toInt();

    Serial.println("Klasifikasi Sensor Diterima:");
    Serial.println(" > Cuaca: " + String(recCuaca));
    Serial.println(" > Getar: " + String(recGetar));
    Serial.println(" > Tanah: " + String(recTanah));
  } else {
    Serial.println("Format data tidak valid!");
  }
}

// Fungsi Klasifikasi (Menggunakan variabel lokal 'nilai' agar lebih rapi)
int klasifikasiCuaca(int nilai) {
  if (nilai == 0) return 0;      // Hujan Lebat
  else if (nilai == 1) return 1; // Hujan Ringan
  else return 2;                 // Tidak Hujan
}

int klasifikasiGetar(int nilai) {
  if (nilai == 0) return 0;      // Getar Tinggi
  else if (nilai == 1) return 1; // Getaran Ringan
  else return 2;                 // Normal
}

int klasifikasiTanah(int nilai) {
  if (nilai == 0) return 0;      // Basah
  else if (nilai == 1) return 1; // Lembab
  else return 2;                 // Kering
}

/* Return Value:
  0 = BAHAYA / BAHAYA KRITIS
  1 = SIAGA
  2 = WASPADA
  3 = AMAN
*/

int klasifikasiKondisi(int cuaca, int getar, int tanah) {
  // --- KONDISI BAHAYA (Status: BAHAYA / BAHAYA KRITIS) ---
  if ((cuaca == 0 && getar == 0 && tanah == 0) || // No 10 & 6
      (cuaca == 1 && getar == 0 && tanah == 0)   // No 7
      (cuaca == 2 && getar == 0 && tanah == 2))   
  {
    return 0; 
  }
  // --- KONDISI SIAGA (Status: SIAGA) ---
  else if ((cuaca == 1 && getar == 1 && tanah == 0) || // No 4
           (cuaca == 0 && getar == 1 && tanah == 0) || // No 5
           (cuaca == 0 && getar == 1 && tanah == 1))    // No 9
  {
    return 1;
  }
  // --- KONDISI WASPADA (Status: WASPADA) ---
  else if ((cuaca == 1 && getar == 2 && tanah == 1) || // No 3
           (cuaca == 2 && getar == 1 && tanah == 0))    // No 8
  {
    return 2;
  }
  // --- KONDISI AMAN (Status: AMAN) ---
  else if ((cuaca == 2 && getar == 2 && tanah == 2) || // No 1
           (cuaca == 2 && getar == 2 && tanah == 1))    // No 2
  {
    return 3;
  }
  // Jika kombinasi tidak terdaftar di tabel, default ke Waspada (lebih aman)
  else {
    return 2; 
  }
}
