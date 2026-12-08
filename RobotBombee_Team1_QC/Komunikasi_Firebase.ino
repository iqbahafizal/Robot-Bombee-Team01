// =======================
// HELPER PARSING JSON RINGAN
// =======================
String ambilNilaiJsonString(const String& json, const String& key) {
  int idx = json.indexOf(key);
  if (idx == -1) return "";
  idx += key.length();
  int endIdx = json.indexOf("\"", idx);
  if (endIdx == -1) return "";
  return json.substring(idx, endIdx);
}

int ambilNilaiJsonInt(const String& json, const String& key, int nilaiDefault) {
  int idx = json.indexOf(key);
  if (idx == -1) return nilaiDefault;
  idx += key.length();
  while (idx < (int)json.length() && json[idx] == ' ') idx++;
  int endIdx = idx;
  while (endIdx < (int)json.length() && (isDigit(json[endIdx]) || json[endIdx] == '-')) {
    endIdx++;
  }
  if (endIdx == idx) return nilaiDefault;
  return json.substring(idx, endIdx).toInt();
}

unsigned long ambilNilaiJsonULong(const String& json, const String& key, unsigned long nilaiDefault) {
  int idx = json.indexOf(key);
  if (idx == -1) return nilaiDefault;
  idx += key.length();
  while (idx < (int)json.length() && json[idx] == ' ') idx++;
  int endIdx = idx;
  while (endIdx < (int)json.length() && isDigit(json[endIdx])) {
    endIdx++;
  }
  if (endIdx == idx) return nilaiDefault;
  return strtoul(json.substring(idx, endIdx).c_str(), NULL, 10);
}

// =======================
// PROSES DATA PUSH DARI FIREBASE STREAM
// =======================
void terapkanDataKontrolStream(const String& barisData) {
  if (barisData.indexOf("\"data\":null") != -1) {
    cmdArah = 'S';
    return;
  }

  String goStr      = ambilNilaiJsonString(barisData, "\"go\":\"");
  int spd           = ambilNilaiJsonInt(barisData, "\"speed\":", cmdKecepatan);
  int cap           = ambilNilaiJsonInt(barisData, "\"capit\":", cmdPosCapit);
  int len           = ambilNilaiJsonInt(barisData, "\"lengan\":", cmdPosLengan);
  unsigned long seq = ambilNilaiJsonULong(barisData, "\"seq\":", cmdSeq);

  cmdKecepatan = constrain(spd, 0, 255);
  cmdPosCapit  = constrain(cap, 0, 180);
  cmdPosLengan = constrain(len, 0, 180);

  if (goStr.length() > 0) {
    char arahBaru = goStr[0];
    if (arahBaru == 'S') {
      cmdArah = 'S';
      cmdSeq  = seq;
    } else if (seq != lastSeqDiterapkan || cmdArah != arahBaru) {
      cmdArah               = arahBaru;
      cmdSeq                = seq;
      lastSeqDiterapkan     = seq;
      waktuPerintahTerakhir = millis();
    }
  } else if (seq != lastSeqDiterapkan) {
    // Perintah perubahan sudut capit/lengan saja
    cmdSeq            = seq;
    lastSeqDiterapkan = seq;
  }
}

// =======================
// TASK FIREBASE DI CORE 0 (REAL-TIME SSE STREAM + TELEMETRI)
// =======================
void taskFirebaseCore0(void* parameter) {
  // Pisahkan host dan path dari firebaseTimURL
  String hostFirebase = "";
  String pathControl  = "/control.json";
  String fullUrl      = String(firebaseTimURL);

  if (fullUrl.startsWith("https://")) {
    fullUrl = fullUrl.substring(8);
  } else if (fullUrl.startsWith("http://")) {
    fullUrl = fullUrl.substring(7);
  }

  int slashIdx = fullUrl.indexOf('/');
  if (slashIdx != -1) {
    hostFirebase = fullUrl.substring(0, slashIdx);
    String basePath = fullUrl.substring(slashIdx);
    if (basePath.endsWith("/")) basePath.remove(basePath.length() - 1);
    pathControl = basePath + "/control.json";
  } else {
    hostFirebase = fullUrl;
  }

  WiFiClientSecure clientStream;
  WiFiClientSecure clientPost;
  clientStream.setInsecure();
  clientPost.setInsecure();

  HTTPClient httpPost;
  httpPost.setReuse(true);

  String urlTelemetry = String(firebaseTimURL) + "/telemetry.json?print=silent";
  String urlPanitia   = String(firebasePanitiaURL);

  String bufferBaris = "";
  unsigned long terakhirAktivitasStream = 0;
  unsigned long terakhirCobaStream      = 0;
  unsigned long terakhirKirimTelemetri  = 0;
  unsigned long terakhirKirimHotspot    = 0;

  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      // 1. BUKA / PERTAHANKAN KONEKSI FIREBASE REAL-TIME STREAMING (PUSH)
      if (!clientStream.connected() || (millis() - terakhirAktivitasStream > 45000)) {
        if (millis() - terakhirCobaStream >= 1000) {
          terakhirCobaStream = millis();
          clientStream.stop();
          bufferBaris = "";

          if (clientStream.connect(hostFirebase.c_str(), 443)) {
            clientStream.setNoDelay(true);
            clientStream.print(String("GET ") + pathControl + " HTTP/1.1\r\n" +
                               "Host: " + hostFirebase + "\r\n" +
                               "Accept: text/event-stream\r\n" +
                               "Cache-Control: no-cache\r\n" +
                               "Connection: keep-alive\r\n\r\n");
            terakhirAktivitasStream = millis();
            Serial.println("Firebase Real-Time Stream terhubung!");
          }
        }
      }

      // 2. BACA DATA PUSH DARI FIREBASE SECARA NON-BLOCKING
      while (clientStream.connected() && clientStream.available()) {
        char c = clientStream.read();
        terakhirAktivitasStream = millis();

        if (c == '\n') {
          bufferBaris.trim();
          if (bufferBaris.startsWith("data:")) {
            String jsonPart = bufferBaris.substring(5);
            jsonPart.trim();
            if (jsonPart.length() > 2) {
              terapkanDataKontrolStream(jsonPart);
            }
          }
          bufferBaris = "";
        } else if (c != '\r') {
          if (bufferBaris.length() < 512) {
            bufferBaris += c;
          }
        }
      }

      // 3. KIRIM {"hotspot":true} KE SERVER PANITIA SAAT >= 45 C
      if (mintaKirimHotspot && (millis() - terakhirKirimHotspot >= 4000)) {
        mintaKirimHotspot    = false;
        terakhirKirimHotspot = millis();

        if (httpPost.begin(clientPost, urlPanitia)) {
          httpPost.setTimeout(2000);
          httpPost.addHeader("Content-Type", "application/json");
          String data = "{\"hotspot\":true}";
          int httpResponseCode = httpPost.PATCH(data);
          if (httpResponseCode > 0) {
            Serial.print("HTTP Response Panitia: ");
            Serial.println(httpResponseCode);
          }
          httpPost.end();
        }
      }

      // 4. KIRIM TELEMETRI SUHU & RTC KE FIREBASE TIM TIAP 2 DETIK
      if (millis() - terakhirKirimTelemetri >= 2000) {
        terakhirKirimTelemetri = millis();
        if (httpPost.begin(clientPost, urlTelemetry)) {
          httpPost.setTimeout(2000);
          httpPost.addHeader("Content-Type", "application/json");
          String json = "{";
          json += "\"date\":\"" + tanggalSekarang + "\",";
          json += "\"time\":\"" + waktuSekarangStr + "\",";
          json += "\"obj\":" + String(suhuObjek, 2) + ",";
          json += "\"amb\":" + String(suhuLingkungan, 2) + ",";
          json += "\"hotspot\":" + String(titikPanasAktif ? "true" : "false") + ",";
          json += "\"sd_ok\":" + String(sdSiap ? "true" : "false") + ",";
          json += "\"count\":" + String(jumlahLogPanas) + ",";
          json += "\"last_hot\":\"" + waktuTerakhirPanas + "\"";
          json += "}";
          httpPost.PATCH(json);
          httpPost.end();
        }
      }
    } else {
      clientStream.stop();
    }

    // Jeda super singkat 5 ms agar pembacaan push stream berlangsung seketika
    vTaskDelay(5 / portTICK_PERIOD_MS);
  }
}

// =======================
// INISIALISASI WIFIMANAGER & TASK CORE 0
// =======================
void inisialisasiWiFiDanFirebase() {
  pinMode(TOMBOL_RESET_WIFI, INPUT_PULLUP);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);

  WiFiManager wm;
  wm.setConnectTimeout(6);
  wm.setConfigPortalTimeout(180);
  Serial.println("Menghubungkan WiFi via WiFiManager...");

  if (!wm.autoConnect("Bombee_Team01_Setup")) {
    Serial.println("Timeout portal WiFi, restart...");
    delay(1000);
    ESP.restart();
  }

  Serial.print("Terhubung ke WiFi: ");
  Serial.println(WiFi.SSID());

  xTaskCreatePinnedToCore(
    taskFirebaseCore0,
    "TaskFirebase",
    12288,
    NULL,
    2,
    NULL,
    0
  );
}

// =======================
// TOMBOL BOOT (TAHAN 3 DETIK UNTUK GANTI HOTSPOT)
// =======================
void cekTombolResetWiFi() {
  if (digitalRead(TOMBOL_RESET_WIFI) == LOW) {
    if (waktuTekanBoot == 0) {
      waktuTekanBoot = millis();
    } else if (millis() - waktuTekanBoot >= 3000) {
      berhenti();
      Serial.println("Reset pengaturan WiFiManager...");
      WiFiManager wm;
      wm.resetSettings();
      delay(500);
      ESP.restart();
    }
  } else {
    waktuTekanBoot = 0;
  }
}