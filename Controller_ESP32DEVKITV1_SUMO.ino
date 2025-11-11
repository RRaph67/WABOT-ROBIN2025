
// BUG FIXEDD!!!!
// Kelompok 5 - WABOT
#include <Bluepad32.h>

// =======================
// Konfigurasi PIN MOTOR
// =======================
#define LED_INDIKATOR 2
#define MOTOR_KIRI_MAJU    5
#define MOTOR_KIRI_MUNDUR  18
#define MOTOR_KANAN_MAJU   19
#define MOTOR_KANAN_MUNDUR 21

// PWM Configuration
#define PWM_FREQUENCY 5000
#define PWM_RESOLUTION 8
#define DUTY_MAX 255
#define CH_KIRI_MAJU    0
#define CH_KIRI_MUNDUR  1
#define CH_KANAN_MAJU   2
#define CH_KANAN_MUNDUR 3

// =======================
// Variabel Global
// =======================
ControllerPtr myControllers[BP32_MAX_GAMEPADS];
int speedLevel = 200;
bool modeTorsiTinggi = true;   // Default: torsi tinggi

// =======================
// FUNGSI MOTOR
// =======================
void berhenti() {
  ledcWrite(CH_KIRI_MAJU, 0);
  ledcWrite(CH_KIRI_MUNDUR, 0);
  ledcWrite(CH_KANAN_MAJU, 0);
  ledcWrite(CH_KANAN_MUNDUR, 0);
}

void maju() {
  ledcWrite(CH_KIRI_MAJU, speedLevel);
  ledcWrite(CH_KIRI_MUNDUR, 0);
  ledcWrite(CH_KANAN_MAJU, speedLevel);
  ledcWrite(CH_KANAN_MUNDUR, 0);
  Serial.println("MAJU");
}

void mundur() {
  ledcWrite(CH_KIRI_MAJU, 0);
  ledcWrite(CH_KIRI_MUNDUR, speedLevel);
  ledcWrite(CH_KANAN_MAJU, 0);
  ledcWrite(CH_KANAN_MUNDUR, speedLevel);
  Serial.println("MUNDUR");
}

void belokKiri() {
  ledcWrite(CH_KIRI_MAJU, 0);
  ledcWrite(CH_KIRI_MUNDUR, speedLevel);
  ledcWrite(CH_KANAN_MAJU, speedLevel);
  ledcWrite(CH_KANAN_MUNDUR, 0);
  Serial.println("BELOK Kiri (fix2)");

}

void belokKanan() {
  ledcWrite(CH_KIRI_MAJU, speedLevel);
  ledcWrite(CH_KIRI_MUNDUR, 0);
  ledcWrite(CH_KANAN_MAJU, 0);
  ledcWrite(CH_KANAN_MUNDUR, speedLevel);
  Serial.println("BELOK Kanan (fix2)");
}

// =======================
// CALLBACK BLUEPAD32
// =======================
void onConnectedController(ControllerPtr ctl) {
  Serial.println("Kontroler Terhubung!");
  digitalWrite(LED_INDIKATOR, HIGH);

  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (myControllers[i] == nullptr) {
      myControllers[i] = ctl;
      break;
    }
  }

  ControllerProperties p = ctl->getProperties();
  Serial.printf("Controller: %s VID:0x%04x PID:0x%04x\n",
                ctl->getModelName().c_str(), p.vendor_id, p.product_id);
}

void onDisconnectedController(ControllerPtr ctl) {
  Serial.println("Kontroler Terputus!");
  digitalWrite(LED_INDIKATOR, LOW);

  for (int i = 0; i < BP32_MAX_GAMEPADS; i++) {
    if (myControllers[i] == ctl) {
      myControllers[i] = nullptr;
      break;
    }
  }
}

// =======================
// PEMROSESAN INPUT
// =======================
void processGamepad(ControllerPtr ctl) {
  bool tombolA = ctl->a();      // Tombol A → Maju Torsi
  bool tombolB = ctl->b();      // Tombol B → Mundur
  bool tombolY = ctl->y();      // Tombol Y → Maju RPM tinggi
  uint8_t arah = ctl->dpad();   // DPAD → Belok

  // Tombol L1 / R1 untuk ubah kecepatan manual
  if (ctl->l1()) {
    speedLevel = min(speedLevel + 10, DUTY_MAX);
    Serial.printf("Speed Up: %d\n", speedLevel);
  }
  if (ctl->r1()) {
    speedLevel = max(speedLevel - 10, 0);
    Serial.printf("Speed Down: %d\n", speedLevel);
  }

  // ==== KENDALI GERAK ====
  if (tombolA) {
    modeTorsiTinggi = true;
    speedLevel = 150;
    Serial.println("MODE: MAJU TORSI TINGGI (kecepatan rendah, tenaga besar)");
    ctl->setColorLED(255, 128, 0); // Oranye
    maju();
  }
  else if (tombolY) {
    modeTorsiTinggi = false;
    speedLevel = 255;
    Serial.println("MODE: MAJU RPM TINGGI (kecepatan tinggi, torsi kecil)");
    ctl->setColorLED(0, 0, 255);   // Biru
    maju();
  }
  else if (tombolB) {
    mundur();
  }
  else if (arah & DPAD_LEFT) {
    belokKiri();
  }
  else if (arah & DPAD_RIGHT) {
    belokKanan();
  }
  else {
    berhenti();
  }
}

// =======================
// LOOP BLUEPAD32
// =======================
void processControllers() {
  for (auto ctl : myControllers) {
    if (ctl && ctl->isConnected() && ctl->hasData() && ctl->isGamepad()) {
      processGamepad(ctl);
    }
  }
}

// =======================
// SETUP
// =======================
void setup() {
  Serial.begin(115200);
  pinMode(LED_INDIKATOR, OUTPUT);
  digitalWrite(LED_INDIKATOR, LOW);

  // PWM Setup
  ledcSetup(CH_KIRI_MAJU, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcSetup(CH_KIRI_MUNDUR, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcSetup(CH_KANAN_MAJU, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcSetup(CH_KANAN_MUNDUR, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcAttachPin(MOTOR_KIRI_MAJU, CH_KIRI_MAJU);
  ledcAttachPin(MOTOR_KIRI_MUNDUR, CH_KIRI_MUNDUR);
  ledcAttachPin(MOTOR_KANAN_MAJU, CH_KANAN_MAJU);
  ledcAttachPin(MOTOR_KANAN_MUNDUR, CH_KANAN_MUNDUR);
  berhenti();

  // Bluepad32 Init
  BP32.setup(&onConnectedController, &onDisconnectedController);
  BP32.forgetBluetoothKeys();

  const uint8_t* addr = BP32.localBdAddress();
  Serial.printf("Alamat Bluetooth ESP32: %02X:%02X:%02X:%02X:%02X:%02X\n",
                addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
  Serial.println("Menunggu koneksi gamepad...");
}

// =======================
// LOOP UTAMA
// =======================
void loop() {
  bool dataUpdated = BP32.update();
  if (dataUpdated) processControllers();
  delay(50);
}