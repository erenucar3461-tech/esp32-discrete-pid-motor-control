# Gömülü Sistemler: ESP32 Tabanlı Ayrık Zamanlı DC Motor PID Kontrolü

Bu projede, sabit örnekleme periyodunda ($T_s = 10\text{ ms}$ / 100 Hz) çalışan **ayrık zamanlı ($z$-domeni) PID hız kontrolcüsü** gömülü C++ (PlatformIO / Arduino Framework) diliyle **ESP32** mikrodenetleyicisi üzerinde gerçeklenmiştir.

## Mimari ve Öne Çıkan Özellikler
* **Deterministik Kontrol Döngüsü:** $100\text{ Hz}$ frekansında sabit zaman adımı ile ayrık P, I ve D terimlerinin hesaplanması.
* **Anti-Windup Koruması:** İntegral teriminin sınırlandırılması (clamping) ile aktüatör doyumunun (saturation) ve aşırı aşımın (overshoot) önlenmesi.
* **Çift Çalışma Modu (`HIL_SIMULATION_MODE`):**
  * **HIL Doğrulama Modu (`1`):** Fiziksel motor bağlantısı öncesinde kontrol algoritmasının gerçek zamanlı olarak ESP32 üzerinde ayrıklaştırılmış 1. derece DC motor modeli ($K=1.2, \tau=0.25\text{ s}$) ile doğrulanması.
  * **Fiziksel Donanım Modu (`0`):** Harici donanım kesmeleri (`IRAM_ATTR`) ile artımlı enkoder (quadrature encoder) okuma ve $20\text{ kHz}$ `ledc` PWM çıkışı ile motor sürücü kontrolü.

## Donanım Pin Bağlantıları (Fiziksel Mod)
* **Enkoder Kanal A / B:** `GPIO 34` / `GPIO 35` (Harici Kesme)
* **PWM Çıkışı:** `GPIO 25` ($20\text{ kHz}$, 8-bit çözünürlük)
* **Yön Kontrolü (`IN1` / `IN2`):** `GPIO 26` / `GPIO 27`

## Proje Yapısı
* `main.cpp`: Ayrık PID algoritması, kesme alt programları (ISR) ve HIL motor dinamiği modeli.
* `platformio.ini`: ESP32 kart ve seri haberleşme (`115200 baud`) yapılandırma dosyası.
