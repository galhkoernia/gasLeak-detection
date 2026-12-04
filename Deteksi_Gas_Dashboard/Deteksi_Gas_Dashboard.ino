#include <WiFi.h>
#include <HTTPClient.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============================================
// WIFI & FASTAPI
// ============================================

const char* WIFI_SSID = "WIFI";     // Isi Wifi Anda
const char* WIFI_PASSWORD = "PASSWORD WIFI";  // Isi Password Wifi Anda

const char* API_URL = "http://IP_DEVICE/api/v1/telemetry";  // Isi IP Device
const char* DEVICE_ID = "GAS-001";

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
// KONFIGURASI TELEMETRY
// ============================================

const unsigned long TELEMETRY_INTERVAL = 2000;
const unsigned long WIFI_RETRY_INTERVAL = 5000;

unsigned long lastTelemetryTime = 0;
unsigned long lastWifiRetryTime = 0;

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
// CONNECT WIFI
// ============================================

void connectWiFi()
{
  if (WiFi.status() == WL_CONNECTED)
    return;

  Serial.println();
  Serial.println("================================");
  Serial.println("Menghubungkan ke WiFi...");
  Serial.print("SSID : ");
  Serial.println(WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttempt = millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - startAttempt < 15000
  )
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("WiFi connected.");
    Serial.print("ESP32 IP : ");
    Serial.println(WiFi.localIP());
    Serial.print("API URL  : ");
    Serial.println(API_URL);
  }
  else
  {
    Serial.println("WiFi gagal terhubung.");
  }

  Serial.println("================================");
}

// ============================================
// KIRIM TELEMETRY KE FASTAPI
// ============================================

void kirimTelemetry()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Telemetry tidak dikirim: WiFi offline.");
    return;
  }

  // ==========================================
  // BACA STATUS TERBARU
  // ==========================================

  int sensorState = digitalRead(MQ2_SENSOR);

  if (sensorState == GAS_DETECTED_STATE)
    gasDetected = true;
  else
    gasDetected = false;

  // ==========================================
  // VALUE SEMENTARA
  // ==========================================
  //
  // AOUT BELUM DIGUNAKAN.
  //
  // 0 = AMAN
  // 1 = GAS TERDETEKSI
  //
  // Jangan dianggap sebagai ppm/ADC.
  //

  int value = gasDetected ? 1 : 0;
  int gasStatus = gasDetected ? 1 : 0;

  // ==========================================
  // JSON PAYLOAD
  // ==========================================

  String payload = "{";
  payload += "\"device_id\":\"";
  payload += DEVICE_ID;
  payload += "\",";
  payload += "\"sensor\":\"MQ-2\",";
  payload += "\"value\":";
  payload += String(value);
  payload += ",";
  payload += "\"gas_status\":";
  payload += String(gasStatus);
  payload += "}";

  Serial.println();
  Serial.println("---- TELEMETRY ----");
  Serial.print("Device     : ");
  Serial.println(DEVICE_ID);
  Serial.print("Sensor     : MQ-2");
  Serial.println();
  Serial.print("D0         : ");
  Serial.println(sensorState);
  Serial.print("Gas Status : ");
  Serial.println(gasStatus);
  Serial.print("Value      : ");
  Serial.println(value);
  Serial.print("Payload    : ");
  Serial.println(payload);

  // ==========================================
  // HTTP POST
  // ==========================================

  HTTPClient http;

  http.begin(API_URL);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(payload);

  Serial.print("HTTP Code  : ");
  Serial.println(httpResponseCode);

  if (httpResponseCode >= 200 && httpResponseCode < 300)
  {
    Serial.println("Telemetry berhasil dikirim.");
  }
  else if (httpResponseCode > 0)
  {
    Serial.println("Telemetry gagal diterima server.");
    Serial.print("Response   : ");
    Serial.println(http.getString());
  }
  else
  {
    Serial.println("HTTP request gagal.");
    Serial.print("Error      : ");
    Serial.println(http.errorToString(httpResponseCode));
  }

  http.end();

  Serial.println("-------------------");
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
  Serial.println("--------------------------------");
  Serial.println("Backend  : FastAPI");
  Serial.println("Device   : GAS-001");
  Serial.println("API      :");
  Serial.println(API_URL);
  Serial.println("================================");

  // ==========================================
  // CONNECT WIFI
  // ==========================================

  connectWiFi();

  // ==========================================
  // WARMING UP MQ-2
  // ==========================================

  Serial.println();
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

  // ==========================================
  // KIRIM STATUS AWAL
  // ==========================================

  kirimTelemetry();

  lastTelemetryTime = millis();

  Serial.println();
  Serial.println("System ready.");
  Serial.println();
}

// ============================================
// LOOP
// ============================================

void loop()
{
  // ==========================================
  // WIFI RECONNECT
  // ==========================================

  if (WiFi.status() != WL_CONNECTED)
  {
    if (millis() - lastWifiRetryTime >= WIFI_RETRY_INTERVAL)
    {
      lastWifiRetryTime = millis();

      Serial.println();
      Serial.println("WiFi terputus. Mencoba reconnect...");

      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }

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
    }

    Serial.println("================================");
    Serial.println();

    lastGasState = gasDetected;
  }

  // ==========================================
  // KIRIM TELEMETRY SETIAP 2 DETIK
  // ==========================================

  if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL)
  {
    lastTelemetryTime = millis();

    kirimTelemetry();
  }

  delay(100);
}