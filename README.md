# 🎵 🔊 ESP32-C3 Audio Node — *Hasta que te conocí* 🤖⚡

<div align="center">

![Badge ESP32-C3](https://img.shields.io/badge/Microcontroller-ESP32--C3_SuperMini-blue?style=for-the-badge&logo=espressif)
![Badge WiFi](https://img.shields.io/badge/Connectivity-Local_AP_Offline-orange?style=for-the-badge&logo=wifi)
![Badge Audio](https://img.shields.io/badge/Audio-I2S_MAX98357A-brightgreen?style=for-the-badge)
![Badge UI](https://img.shields.io/badge/UI-HTML5_%2F_CSS3_%2F_JS-red?style=for-the-badge&logo=html5)

</div>

Repositorio del proyecto **ESP32-C3 Audio Node (*Hasta que te conocí*)**, un nodo de audio 100 % offline con servidor web embebido en **ESP32-C3 SuperMini**, amplificador digital **MAX98357A (I2S)** y almacenamiento interno **LittleFS**, diseñado para gestionar audios desde el celular sin depender de internet.

---

## 🌟 **Descripción del Proyecto**

Este sistema convierte tu teléfono en un panel de control local vía Wi-Fi directo (`192.168.4.1`) para administrar pistas guardadas en la memoria Flash del **ESP32-C3 SuperMini**, fijar un **audio principal** con arranque automático y *fade-in* progresivo, y reproducir archivos locales desde el celular sin gastar espacio del microcontrolador.

---

## 📸 **Galería y Evidencias del Proyecto**

### 🧩 Hardware y Módulos
| Microcontrolador | Amplificador I2S |
| :---: | :---: |
| ![ESP32-C3 SuperMini](assets/esp32_c3_supermini.jpg) | ![MAX98357A I2S Amp](assets/max98357a_amp.jpg) |

### 🖥️ Interfaz Web Embebida
| Acceso Inicial | Panel de Control Local |
| :---: | :---: |
| ![Pantalla de Bienvenida](assets/ui_welcome.png) | ![Dashboard Audio Node](assets/ui_dashboard.png) |

---

## ✨ **Características Principales**

* 📶 **Red Local Offline (IP Fija):** Access Point propio en `192.168.4.1` sin necesidad de router ni internet.
* ⭐ **Audio Principal Fijo (`Preferences / NVS`):** Mantiene guardado el archivo de arranque y lo protege frente a borrados accidentales hasta asignar otro.
* 🎚️ **Arranque Automático con *Fade-In*:** Tras 3 segundos de alimentar el equipo, inicia el audio principal subiendo el volumen de forma progresiva en 4 segundos.
* 🔁 **Modo Bucle:** Reproduce en cadena los audios almacenados en `LittleFS`.
* 📱 **Monitor Móvil (0 KB en ESP32):** Reproduce archivos locales del celular (`MP3`, `M4A`, `AAC`, `WAV`, `OGG`, `FLAC`, `OPUS`) con cola en el navegador sin ocupar memoria Flash.

---

## 🧰 **Hardware y Componentes Utilizados**

| Componente | Descripción / Modelo |
| :--- | :--- |
| 🧠 **Microcontrolador** | ESP32-C3 SuperMini (Wi-Fi integrado, 4 MB Flash) |
| 🔊 **Amplificador de Audio** | MAX98357A I2S Clase D (bornera para parlante) |
| 🔈 **Salida de Audio** | Parlante 4 Ω – 8 Ω (hasta 3 W) |
| 🔌 **Alimentación** | Puerto USB-C 5V (con condensador de desacople recomendado) |

---

## 📌 **Esquema de Conexiones (Pinout del ESP32-C3 SuperMini)**

| Pin MAX98357A | Conexión ESP32-C3 SuperMini | Función Principal |
| :---: | :--- | :--- |
| **Vin** | **5V** | Alimentación del amplificador |
| **GND** | **G** | Tierra común |
| **BCLK** | **GPIO 5** | Reloj de bit I2S |
| **LRC** | **GPIO 6** | Selección de canal / palabra I2S |
| **DIN** | **GPIO 7** | Datos de audio I2S |
| **GAIN** | Sin conectar | Ganancia base (9 dB) |
| **SD** | Sin conectar | Amplificador activo |
| **Bornera `+` / `-`** | Parlante (4 Ω – 8 Ω) | Salida directa al parlante |

---

## ⚙️ **Configuración en Arduino IDE**

* **Placa:** `ESP32C3 Dev Module`
* **USB CDC On Boot:** `Enabled`
* **Flash Mode:** `DIO`
* **Flash Size:** `4MB (32Mb)`
* **Partition Scheme:** `No OTA (2MB APP/2MB SPIFFS)`
* **Erase All Flash Before Sketch Upload:** `Disabled` *(evita borrar los audios en LittleFS al actualizar el firmware)*
* **Librería requerida:** `ESP8266Audio` (Earle F. Philhower, III)

---

## 🔐 **Configuración de Red (Asignación Manual)**

Para que cada usuario defina su propia red al compilar, deja vacías las credenciales en el sketch antes de subirlo:

```cpp
const char* AP_SSID = "";
const char* AP_PASS = ""; // Mínimo 8 caracteres para WPA2
