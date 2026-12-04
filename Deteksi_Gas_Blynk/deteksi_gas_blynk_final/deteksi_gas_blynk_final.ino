#define BLYNK_TEMPLATE_ID "TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Deteksi Kebocoran Gas"
#define BLYNK_AUTH_TOKEN "TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================
// WIFI
// ============================================

char ssid[] = "WIFFI";
char pass[] = "PASSWORD";

// ============================================
// PIN — JANGAN DIUBAH
// ============================================

#define MQ2_SENSOR 15
#define BUZZ 2
#define LED 4

#define OLED_SDA 23
#define OLED_SCL 22

// ============================================
// KONFIGURASI MQ-2
// ============================================

// LOW  = GAS TERDETEKSI
// HIGH = AMAN

#define GAS_DETECTED_STATE LOW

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
// BLYNK TIMER
// ============================================

BlynkTimer timer;

// ============================================
// VARIABLE
// ============================================

bool gasDetected = false;
bool lastGasState = false;

// ============================================
// FUNGSI OLED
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
// KIRIM STATUS KE BLYNK
// ============================================

void kirimStatusBlynk()
{
  if (gasDetected)
  {
    Blynk.virtualWrite(V0, 1);
  }
  else
  {
    Blynk.virtualWrite(V0, 0);
  }
}

// ============================================
// SETUP
// ============================================

void setup()
{
  Serial.begin(115200);

  // ==========================================
  // PIN
  // ==========================================

  pinMode(MQ2_SENSOR, INPUT);
  pinMode(BUZZ, OUTPUT);
  pinMode(LED, OUTPUT);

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

  // ==========================================
  // OLED INITIALIZING
  // ==========================================

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("DETEKSI GAS");

  display.setCursor(0, 14);
  display.println("Connecting...");

  display.display();

  // ==========================================
  // SERIAL INFO
  // ==========================================

  Serial.println();
  Serial.println("================================");
  Serial.println("       SISTEM DETEKSI GAS");
  Serial.println("================================");
  Serial.println("MQ-2 D0  : GPIO15");
  Serial.println("BUZZER   : GPIO2");
  Serial.println("LED      : GPIO4");
  Serial.println("OLED SDA : GPIO23");
  Serial.println("OLED SCL : GPIO22");
  Serial.println("================================");

  // ==========================================
  // CONNECT BLYNK
  // ==========================================

  Serial.println("Menghubungkan ke WiFi + Blynk...");

  Blynk.begin(
    BLYNK_AUTH_TOKEN,
    ssid,
    pass
  );

  Serial.println("Blynk connected.");
  Serial.println();

  // ==========================================
  // WARMING UP MQ-2
  // ==========================================

  Serial.println("MQ-2 sedang warming up...");

  delay(5000);

  // ==========================================
  // BACA KONDISI AWAL
  // ==========================================

  int initialState = digitalRead(MQ2_SENSOR);

  if (initialState == GAS_DETECTED_STATE)
  {
    gasDetected = true;
  }
  else
  {
    gasDetected = false;
  }

  lastGasState = gasDetected;

  // ==========================================
  // STATUS AWAL
  // ==========================================

  if (gasDetected)
  {
    digitalWrite(BUZZ, HIGH);
    digitalWrite(LED, HIGH);

    tampilkanOLED(true);

    Serial.println("STATUS AWAL : GAS TERDETEKSI");
  }
  else
  {
    digitalWrite(BUZZ, LOW);
    digitalWrite(LED, LOW);

    tampilkanOLED(false);

    Serial.println("STATUS AWAL : AMAN");
  }

  // Kirim status awal ke Blynk
  kirimStatusBlynk();

  Serial.println("System ready.");
  Serial.println();

  // ==========================================
  // UPDATE BLYNK SETIAP 1 DETIK
  // ==========================================

  timer.setInterval(1000L, kirimStatusBlynk);
}

// ============================================
// LOOP
// ============================================

void loop()
{
  // ==========================================
  // BLYNK
  // ==========================================

  Blynk.run();
  timer.run();

  // ==========================================
  // BACA MQ-2
  // ==========================================

  int sensorState = digitalRead(MQ2_SENSOR);

  Serial.print("MQ2 D0 = ");
  Serial.print(sensorState);

  if (sensorState == GAS_DETECTED_STATE)
  {
    Serial.println("  -> GAS TERDETEKSI");
    gasDetected = true;
  }
  else
  {
    Serial.println("  -> AMAN");
    gasDetected = false;
  }

  // ==========================================
  // JIKA STATUS BERUBAH
  // ==========================================

  if (gasDetected != lastGasState)
  {
    Serial.println();
    Serial.println("================================");

    if (gasDetected)
    {
      // -------------------------
      // GAS TERDETEKSI
      // -------------------------

      digitalWrite(BUZZ, HIGH);
      digitalWrite(LED, HIGH);

      Serial.println("      GAS TERDETEKSI!");
      Serial.println("      STATUS : BAHAYA");

      tampilkanOLED(true);

      // Blynk
      Blynk.virtualWrite(V0, 1);

      // Event Blynk
      Blynk.logEvent(
        "awas",
        "Gas Bocor Terdeteksi! Segera periksa kondisi."
      );
    }
    else
    {
      // -------------------------
      // GAS TIDAK TERDETEKSI
      // -------------------------

      digitalWrite(BUZZ, LOW);
      digitalWrite(LED, LOW);

      Serial.println("      GAS TIDAK TERDETEKSI");
      Serial.println("      STATUS : AMAN");

      tampilkanOLED(false);

      // Blynk
      Blynk.virtualWrite(V0, 0);
    }

    Serial.println("================================");
    Serial.println();

    lastGasState = gasDetected;
  }

  delay(100);
}