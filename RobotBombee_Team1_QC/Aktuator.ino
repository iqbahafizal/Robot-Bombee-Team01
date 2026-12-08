// =======================
// INISIALISASI SERVO & MOTOR
// =======================
void inisialisasiAktuator() {
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  servoAngkat.setPeriodHertz(50);
  servoCapit.setPeriodHertz(50);
  servoAngkat.attach(SERVO_ANGKAT_PIN, 500, 2400);
  servoCapit.attach(SERVO_CAPIT_PIN, 500, 2400);
  servoAngkat.write(posLenganSaatIni);
  servoCapit.write(posCapitSaatIni);

  pinMode(ARAH_KIRI_1, OUTPUT);
  pinMode(ARAH_KIRI_2, OUTPUT);
  pinMode(ARAH_KANAN_1, OUTPUT);
  pinMode(ARAH_KANAN_2, OUTPUT);

  ledcAttach(PWM_MOTOR_KIRI, 1000, 8);
  ledcAttach(PWM_MOTOR_KANAN, 1000, 8);
  berhenti();
}

// =======================
// FUNGSI PENGGERAK MOTOR RODA
// =======================
void motorKiri(int kecepatan) {
  kecepatan = constrain(kecepatan, -255, 255);
  if (kecepatan == 0) {
    digitalWrite(ARAH_KIRI_1, LOW);
    digitalWrite(ARAH_KIRI_2, LOW);
    ledcWrite(PWM_MOTOR_KIRI, 0);
    return;
  }
  bool maju = kecepatan > 0;
  if (BALIK_MOTOR_KIRI) maju = !maju;
  digitalWrite(ARAH_KIRI_1, maju ? HIGH : LOW);
  digitalWrite(ARAH_KIRI_2, maju ? LOW : HIGH);
  ledcWrite(PWM_MOTOR_KIRI, abs(kecepatan));
}

void motorKanan(int kecepatan) {
  kecepatan = constrain(kecepatan, -255, 255);
  if (kecepatan == 0) {
    digitalWrite(ARAH_KANAN_1, LOW);
    digitalWrite(ARAH_KANAN_2, LOW);
    ledcWrite(PWM_MOTOR_KANAN, 0);
    return;
  }
  bool maju = kecepatan > 0;
  if (BALIK_MOTOR_KANAN) maju = !maju;
  digitalWrite(ARAH_KANAN_1, maju ? HIGH : LOW);
  digitalWrite(ARAH_KANAN_2, maju ? LOW : HIGH);
  ledcWrite(PWM_MOTOR_KANAN, abs(kecepatan));
}

void aturMotor(int kiri, int kanan) {
  motorKiri(kiri);
  motorKanan(kanan);
}

void berhenti() {
  aturMotor(0, 0);
  motorSedangJalan = false;
}

// =======================
// EKSEKUSI KONTROL & PENGAMAN AUTO-STOP
// =======================
void jalankanKontrolAktuator() {
  char arah = cmdArah;
  int kec   = cmdKecepatan;

  if (arah == 'S') {
    if (motorSedangJalan) berhenti();
  } else {
    if (millis() - waktuPerintahTerakhir > timeoutAutoStop) {
      cmdArah = 'S';
      berhenti();
    } else {
      motorSedangJalan = true;
      if (arah == 'F')      aturMotor(kec, kec);
      else if (arah == 'B') aturMotor(-kec, -kec);
      else if (arah == 'L') aturMotor(kec, -kec);
      else if (arah == 'R') aturMotor(-kec, kec);
    }
  }

  int targetCapit = cmdPosCapit;
  if (targetCapit != posCapitSaatIni) {
    posCapitSaatIni = targetCapit;
    servoCapit.write(posCapitSaatIni);
  }

  int targetLengan = cmdPosLengan;
  if (targetLengan != posLenganSaatIni) {
    posLenganSaatIni = targetLengan;
    servoAngkat.write(posLenganSaatIni);
  }
}