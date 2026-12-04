# Sistem Deteksi Kebocoran Gas dengan ESP32

Proyek ini berisi beberapa sketch Arduino untuk membaca keluaran digital (D0) sensor MQ-2 menggunakan ESP32. Saat gas terdeteksi, sistem menyalakan buzzer dan LED serta memperbarui status pada OLED. Tersedia versi mandiri, integrasi Blynk, dan pengiriman telemetry ke backend FastAPI.

> **Peringatan keselamatan:** proyek ini merupakan prototipe edukasi, bukan alat keselamatan atau detektor gas bersertifikat. Jangan mengandalkannya sebagai pengganti detektor gas komersial. Uji perangkat secara aman dan pastikan alarm serta sensor bekerja sesuai spesifikasi modul yang digunakan.

## Isi proyek

| Sketch | Kegunaan |
|---|---|
| [Deteksi_Gas_Manual/Deteksi_Gas_Manual.ino](Deteksi_Gas_Manual/Deteksi_Gas_Manual.ino) | Pemantauan lokal melalui buzzer, LED, OLED, dan Serial Monitor; tidak memerlukan Wi-Fi. |
| [Deteksi_Gas_Blynk/deteksi_gas_blynk/deteksi_gas_blynk.ino](Deteksi_Gas_Blynk/deteksi_gas_blynk/deteksi_gas_blynk.ino) | Versi Blynk dasar; memperbarui status saat terjadi perubahan dan mengirim event ketika gas terdeteksi. |
| [Deteksi_Gas_Blynk/deteksi_gas_blynk_final/deteksi_gas_blynk_final.ino](Deteksi_Gas_Blynk/deteksi_gas_blynk_final.ino) | Versi Blynk dengan pemanasan sensor 5 detik dan pengiriman status berkala setiap 1 detik. |
| [Deteksi_Gas_Dashboard/Deteksi_Gas_Dashboard.ino](Deteksi_Gas_Dashboard/Deteksi_Gas_Dashboard.ino) | Mengirim telemetry JSON ke endpoint HTTP backend FastAPI setiap 2 detik dan mencoba menyambungkan kembali Wi-Fi. |

Gunakan **satu sketch saja** dalam satu waktu. Buka file `.ino` yang ingin digunakan di Arduino IDE, lalu pilih board ESP32 yang sesuai.

## Perangkat keras dan wiring

| Perangkat | Pin ESP32 |
|---|---:|
| MQ-2 D0 | GPIO 15 |
| Buzzer | GPIO 2 |
| LED | GPIO 4 |
| OLED SDA | GPIO 23 |
| OLED SCL | GPIO 22 |
| OLED alamat I2C | `0x3C` |

Sketch menganggap keluaran D0 **LOW berarti gas terdeteksi** dan **HIGH berarti aman**. Periksa logika keluaran modul Anda dan sesuaikan `GAS_DETECTED_STATE` bila berbeda. OLED yang digunakan dikonfigurasi sebagai SSD1306 128×32. Pastikan tegangan, polaritas, dan rangkaian tiap modul sesuai dengan spesifikasi perangkat keras.

## Perangkat lunak

- Arduino IDE dengan dukungan board **ESP32**.
- Library `Adafruit GFX Library` dan `Adafruit SSD1306` untuk semua sketch.
- Library `Blynk` untuk kedua sketch Blynk.
- Library `WiFi` dan `HTTPClient` disediakan oleh core ESP32 untuk sketch Dashboard.

## Konfigurasi

### Versi manual

Tidak membutuhkan konfigurasi jaringan. Setelah upload, buka Serial Monitor dengan baud rate **115200** untuk melihat nilai D0 dan status deteksi.

### Versi Blynk

1. Buat template dan device Blynk, kemudian atur kredensial template, auth token, nama jaringan Wi-Fi, dan password pada sketch yang dipilih.
2. Buat datastream virtual **V0** untuk status gas: `1` berarti terdeteksi dan `0` berarti aman.
3. Untuk notifikasi pada event, buat event dengan kode **`awas`** di Blynk Console.
4. Upload sketch dan buka Serial Monitor pada **115200 baud**.

Sketch Blynk final mengirim ulang status V0 tiap detik. Sketch Blynk dasar hanya mengirim status saat perangkat mulai dan saat status berubah.

### Versi Dashboard / FastAPI

Atur `WIFI_SSID`, `WIFI_PASSWORD`, `API_URL`, dan `DEVICE_ID` sesuai jaringan serta backend Anda. `API_URL` harus dapat dijangkau dari jaringan ESP32 dan menerima HTTP POST dengan JSON. Bentuk payload yang dikirim:

```json
{
  "device_id": "GAS-001",
  "sensor": "MQ-2",
  "value": 0,
  "gas_status": 0
}
```

Nilai `value` dan `gas_status` adalah **status digital biner** (`0` aman, `1` gas terdeteksi), bukan nilai ADC atau konsentrasi gas dalam ppm. Endpoint bawaan di sketch merupakan contoh konfigurasi dan perlu disesuaikan dengan alamat server Anda.

## Cara kerja

1. ESP32 menginisialisasi pin, OLED, dan koneksi jaringan jika diperlukan.
2. Sketch menunggu pemanasan MQ-2 (5 detik pada versi manual, Blynk final, dan Dashboard; versi Blynk dasar tidak memiliki jeda pemanasan khusus).
3. GPIO 15 dibaca sebagai masukan digital. Status berubah hanya ketika nilai sensor berpindah antara kondisi aman dan terdeteksi.
4. Ketika gas terdeteksi, buzzer dan LED dinyalakan dan OLED menampilkan **BAHAYA!**. Saat aman, keduanya dimatikan dan OLED menampilkan **AMAN**.
5. Sketch Blynk memperbarui V0 dan versi final mengirim event Blynk ketika status berubah menjadi terdeteksi. Sketch Dashboard mengirim telemetry HTTP secara berkala.

Modul MQ-2 memerlukan waktu pemanasan dan kalibrasi sesuai petunjuk produsennya. Ambang deteksi digital biasanya ditentukan oleh pengaturan pada modul; sketch ini tidak membaca pin analog A0 dan tidak menghitung ppm.

## Catatan kredensial

Beberapa sketch memiliki kredensial Wi-Fi atau Blynk yang ditulis langsung di dalam source code. Jangan membagikan atau mengunggah kredensial tersebut ke repository publik. Ganti kredensial dengan milik Anda sendiri; jika kredensial yang pernah tertanam sudah terekspos, cabut atau rotasi kredensial itu. Sebelum membagikan proyek, hapus nilai rahasia dari file dan riwayat commit yang akan dipublikasikan.