# ESP32 & ADXL345 Real-Time 4-Band FFT Vibration Analyzer

ESP32 ve ADXL345 ivmeölçer kullanarak mekanik titreşimleri ve yüzeyden iletilen ses dalgalarını gerçek zamanlı analiz eden, 4 bantlı kademeli (Bar-Graph) PWM LED spektrum analizörü.

## Özellikler
- **Donanım Kesmeli (ISR) 800 Hz Örnekleme:** ESP32 Hardware Timer ile 1250 µs sabit periyotta düşük jitter'lı veri toplama.
- **Yüksek Hızlı I2C:** 400 kHz Fast-Mode I2C ile sadece Z ekseni (`0x36`–`0x37`) üzerinden 2 byte'lık hızlı okuma.
- **Otomatik Başlangıç Kalibrasyonu:** Açılışta 100 örnek ortalaması alarak X, Y, Z ofset register'larını (`0x1E`–`0x20`) otomatik sıfırlar.
- **Sinyal İşleme Zinciri:** $N=128$ örnekli FFT ($\Delta f = 6.25\text{ Hz}$), DC Removal, Hamming pencereleme, gürültü kapısı (Noise Gate) ve EMA yumuşatma filtresi.
- **Kademeli (Bar-Graph) PWM Gösterge:** En baskın frekans bandını seçer, o banda kadar olan LED'leri gamma düzeltmeli PWM ile yakar.

## Donanım ve Pin Bağlantıları

| Bileşen | Pin | ESP32 GPIO | Açıklama |
| :--- | :--- | :--- | :--- |
| **ADXL345** | VCC / GND | 3.3V / GND | Güç hattı |
| **ADXL345** | SDA / SCL | GPIO 21 / 22 | 400 kHz I2C |
| **LED 1 (Bant 1)** | Anot (270 Ω) | GPIO 32 | 6 – 25 Hz (Bin 1–4) |
| **LED 2 (Bant 2)** | Anot (270 Ω) | GPIO 33 | 31 – 94 Hz (Bin 5–15) |
| **LED 3 (Bant 3)** | Anot (270 Ω) | GPIO 25 | 100 – 200 Hz (Bin 16–32) |
| **LED 4 (Bant 4)** | Anot (270 Ω) | GPIO 26 | 206 – 394 Hz (Bin 33–63) |

## Gereksinimler
- **Kart:** ESP32 DevKit (Arduino-ESP32 Core v3.x)
- **Kütüphane:** `arduinoFFT` (v2.x — Enrique Condes)
- **Seri Monitör:** `115200 baud`

## Kurulum ve Çalıştırma
1. Arduino IDE Library Manager üzerinden `arduinoFFT` (v2.x) kütüphanesini kurun.
2. `src/main.ino` dosyasını ESP32'ye yükleyin.
3. Açılışta sensörü düz ve sabit bir yüzeyde tutun (otomatik kalibrasyon ~250 ms sürer, ardından 4 LED PWM tarama testi yapar).
4. Seri Monitör'ü `115200` baud hızında açarak anlık bant şiddetlerini ve baskın tepe frekansını izleyin.
