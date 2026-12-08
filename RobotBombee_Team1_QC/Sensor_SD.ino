// =======================
// INISIALISASI I2C & MICROSD
// =======================
void inisialisasiSensorDanSD() {
  Wire.begin(21, 22);
  mlxSiap = mlx.begin();
  rtcSiap = rtc.begin();

  if (SD.begin(SD_CS)) {
    sdSiap = true;
    if (!SD.exists(namaFile)) {
      File file = SD.open(namaFile, FILE_WRITE);
      if (file) {
        file.println("Tanggal,Waktu,Suhu_Lingkungan_C,Suhu_Objek_C,Status");
        file.close();
      }
    }
  } else {
    sdSiap = false;
  }
}

// =======================
// PEMBACAAN SENSOR & LOG OTOMATIS (>= 45 C)
// =======================
void prosesSensorDanSD() {
  if (rtcSiap) {
    DateTime now = rtc.now();
    char tgl[12], wkt[10];
    sprintf(tgl, "%04d-%02d-%02d", now.year(), now.month(), now.day());
    sprintf(wkt, "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    tanggalSekarang  = String(tgl);
    waktuSekarangStr = String(wkt);
  }

  if (!mlxSiap) {
    mlxSiap = mlx.begin();
    return;
  }

  double amb = mlx.readAmbientTempC();
  double obj = mlx.readObjectTempC();

  if (isnan(amb) || isnan(obj)) return;
  suhuLingkungan = amb;
  suhuObjek      = obj;

  if (suhuObjek >= BATAS_TITIK_PANAS) {
    titikPanasAktif    = true;
    waktuTerakhirPanas = waktuSekarangStr + " (" + String(suhuObjek, 1) + "C)";

    if (sdSiap) {
      File file = SD.open(namaFile, FILE_APPEND);
      if (file) {
        file.print(tanggalSekarang);
        file.print(",");
        file.print(waktuSekarangStr);
        file.print(",");
        file.print(suhuLingkungan, 2);
        file.print(",");
        file.print(suhuObjek, 2);
        file.println(",TITIK PANAS (>=45C)");
        file.close();
        jumlahLogPanas++;
      }
    }

    // Picu Core 0 untuk mengirim {"hotspot":true} ke server panitia
    mintaKirimHotspot = true;
  } else {
    titikPanasAktif = false;
  }
}