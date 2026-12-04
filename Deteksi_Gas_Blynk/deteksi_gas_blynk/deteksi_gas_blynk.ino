#define BLYNK_TEMPLATE_ID "ISI_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Deteksi Gas Bocor"
#define BLYNK_AUTH_TOKEN "ISI_AUTH_TOKEN"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================
// WIFI
// ============================================

char ssid[] = "WIFI";
char pass[] = "PASSWORD WIFI";

// ============================================
// PIN
// ============================================

#define MQ2_SENSOR 15
#define BUZZ 2
#define LED 4

#define OLED_SDA 23
#define OLED_SCL 22

// ============================================
// OLED
// ============================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// ============================================
// VARIABLE
// ============================================

bool gasDetected = false;
bool lastGasState = false;

// ============================================
// OLED DISPLAY
// ============================================

void tampilkanOLED(bool gas)
{
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);

  if (gas)
    display.println("DETEKSI GAS");
  else
    display.println("MONITORING GAS");

  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 14);

  if (gas)
    display.println("BAHAYA!");
  else
    display.println("AMAN");

  display.display();
}

// ============================================
// SETUP
// ============================================

void setup()
{
  Serial.begin(115200);

  pinMode(MQ2_SENSOR, INPUT);
  pinMode(BUZZ, OUTPUT);
  pinMode(LED, OUTPUT);

  // Kondisi awal
  digitalWrite(BUZZ, LOW);
  digitalWrite(LED, LOW);

  // ==========================================
  // OLED
  // ==========================================

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS))
  {
    Serial.println("OLED tidak ditemukan!");

    while (true)
    {
      delay(1000);
    }
  }

  // Tampilan awal
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("DETEKSI GAS");

  display.setCursor(0, 14);
  display.println("Initializing...");

  display.display();

  delay(2000);

  // ==========================================
  // BLYNK
  // ==========================================

  Serial.println("Menghubungkan ke Blynk...");

  Blynk.begin(
    BLYNK_AUTH_TOKEN,
    ssid,
    pass
  );

  Serial.println("Blynk connected.");

  // ==========================================
  // BACA KONDISI AWAL MQ-2
  // ==========================================

  int initialState = digitalRead(MQ2_SENSOR);

  if (initialState == LOW)
    gasDetected = true;
  else
    gasDetected = false;

  lastGasState = gasDetected;

  // ==========================================
  // STATUS AWAL
  // ==========================================

  if (gasDetected)
  {
    digitalWrite(BUZZ, HIGH);
    digitalWrite(LED, HIGH);

    tampilkanOLED(true);

    Serial.println("STATUS AWAL: GAS TERDETEKSI");

    // Blynk
    Blynk.virtualWrite(V0, 1);
  }
  else
  {
    digitalWrite(BUZZ, LOW);
    digitalWrite(LED, LOW);

    tampilkanOLED(false);

    Serial.println("STATUS AWAL: AMAN");

    // Blynk
    Blynk.virtualWrite(V0, 0);
  }

  Serial.println("System ready.");
}

// ============================================
// LOOP
// ============================================

void loop()
{
  // Menjaga koneksi Blynk
  Blynk.run();

  int sensorState = digitalRead(MQ2_SENSOR);

  // MQ-2:
  // LOW  = gas terdeteksi
  // HIGH = aman

  if (sensorState == LOW)
    gasDetected = true;
  else
    gasDetected = false;

  // ==========================================
  // HANYA AKSI SAAT STATUS BERUBAH
  // ==========================================

  if (gasDetected != lastGasState)
  {
    if (gasDetected)
    {
      digitalWrite(BUZZ, HIGH);
      digitalWrite(LED, HIGH);

      Serial.println("====================");
      Serial.println("GAS TERDETEKSI!");
      Serial.println("STATUS : BAHAYA");
      Serial.println("====================");

      tampilkanOLED(true);

      // ======================================
      // KIRIM STATUS KE BLYNK
      // V0 = 1 → GAS TERDETEKSI
      // ======================================

      Blynk.virtualWrite(V0, 1);

      // ======================================
      // KIRIM NOTIFIKASI EVENT BLYNK
      // ======================================

      Blynk.logEvent(
        "awas",
        "Gas Bocor Terdeteksi, waspada!"
      );
    }
    else
    {
      digitalWrite(BUZZ, LOW);
      digitalWrite(LED, LOW);

      Serial.println("====================");
      Serial.println("GAS TIDAK TERDETEKSI");
      Serial.println("STATUS : AMAN");
      Serial.println("====================");

      tampilkanOLED(false);

      // ======================================
      // KIRIM STATUS KE BLYNK
      // V0 = 0 → AMAN
      // ======================================

      Blynk.virtualWrite(V0, 0);
    }

    lastGasState = gasDetected;
  }

  delay(100);
}