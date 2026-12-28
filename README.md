# 🎵 🔊 ESP32-C3 Audio Node — *Hasta que te conocí* 🤖⚡

<div align="center">

![Badge ESP32-C3](https://img.shields.io/badge/Microcontroller-ESP32--C3_SuperMini-blue?style=for-the-badge&logo=espressif)
![Badge WiFi](https://img.shields.io/badge/Connectivity-Local_AP_Offline-orange?style=for-the-badge&logo=wifi)
![Badge Audio](https://img.shields.io/badge/Audio-I2S_MAX98357A-brightgreen?style=for-the-badge)
![Badge Storage](https://img.shields.io/badge/Storage-LittleFS-purple?style=for-the-badge)

</div>

Nodo de audio offline basado en **ESP32-C3 SuperMini** y amplificador **MAX98357A (I2S)** con reproducción automática desde **LittleFS**, persistencia en `Preferences` (NVS), servidor web local (`192.168.4.1`) y anuncio BLE con la URL de acceso.

---

## 🧰 Hardware y conexiones

| MAX98357A | ESP32-C3 SuperMini | Función |
| :--- | :--- | :--- |
| **Vin** | **5V** | Alimentación del amplificador |
| **GND** | **G** | Tierra común |
| **BCLK** | **GPIO 5** | Reloj de bit I2S |
| **LRC** | **GPIO 6** | Selección de canal / palabra I2S |
| **DIN** | **GPIO 7** | Datos digitales I2S |
| **GAIN** | Sin conectar | Ganancia base (9 dB) |
| **SD** | Sin conectar | Modo mono por defecto (no puentear a GND) |
| **Bornera `-` / `+`** | Parlante 4 Ω – 8 Ω | Salida en puente (nunca conectar a GND) |

---

## ⚙️ Configuración en Arduino IDE y LittleFS

* **Placa:** `ESP32C3 Dev Module`
* **USB CDC On Boot:** `Enabled`
* **Flash Mode:** `DIO`
* **Partition Scheme:** `No OTA (2MB APP/2MB SPIFFS)` (`no_ota.csv`, bloque LittleFS `0x210000`–`0x3f0000`, `1966080` bytes)
* **Erase All Flash Before Sketch Upload:** `Disabled` *(evita borrar los audios en LittleFS al reflashear)*
* **Librería:** `ESP8266Audio`
* **Plugin de archivos (IDE 2.x):** `arduino-littlefs-upload` (`Upload LittleFS to Pico/ESP8266/ESP32` desde `Ctrl+Shift+P`)

---

## 🔐 Configuración de red

Define tus credenciales locales antes de compilar (evita publicar claves reales en el repo):

```cpp
const char* AP_SSID = "";
const char* AP_PASS = ""; // Mínimo 8 caracteres para WPA2
```

* **URL local:** `http://192.168.4.1`
* **Rutas HTTP:** `/`, `/list`, `/play`, `/next`, `/setmain`, `/stop`, `/radio`, `/vol`, `/delete`, `/upload`

---

## 📸 Evidencias

* Componentes: `assets/componentes-electronicos.jpg`
* Montaje: `assets/montaje-electronico.jpg`
