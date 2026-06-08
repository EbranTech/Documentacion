# 📚 DOCUMENTACIÓN COMPLETA DEL PROYECTO IoT
## Estación de Medición de Nivel de Agua con Conectividad GPRS/MQTT

---

## 🎯 TABLA DE CONTENIDOS

1. [Introducción al Proyecto](#1-introducción)
2. [¿Qué es IoT? Contexto General](#2-qué-es-iot)
3. [Componentes de Hardware](#3-componentes-de-hardware)
4. [Diagrama de Conexiones](#4-diagrama-de-conexiones)
5. [Tabla Maestra de Pines](#5-tabla-maestra-de-pines)
6. [Librerías Utilizadas](#6-librerías-utilizadas)
7. [Explicación Línea por Línea del Código](#7-explicación-línea-por-línea)
8. [Flujo de Funcionamiento del Programa](#8-flujo-de-funcionamiento)
9. [Protocolos de Comunicación](#9-protocolos-de-comunicación)
10. [Sistema de Niveles de Tanque](#10-sistema-de-niveles-de-tanque)
11. [Sistema de Seguridad MQTT (TLS)](#11-seguridad-mqtt-tls)
12. [Manejo de Errores y Reconexión](#12-manejo-de-errores)
13. [Ejemplos Prácticos y Salidas](#13-ejemplos-prácticos)
14. [Glosario de Términos](#14-glosario)
15. [Preguntas Frecuentes para Universitarios](#15-preguntas-frecuentes)

---

## 1. 📌 INTRODUCCIÓN AL PROYECTO

### ¿Qué hace este proyecto?

Este es un **sistema IoT (Internet de las Cosas)** que mide el **nivel de agua** en un tanque o reservorio de forma **automática y remota**. Los datos se envían a través de la **red celular (GPRS/4G)** a un servidor en Internet usando el protocolo **MQTT**.

### ¿Quién lo usa?

La empresa **CENGICANA** (central azucarera/ingenio) lo usa para monitorear tanques de agua a distancia, sin necesidad de que una persona vaya físicamente al lugar.

### ¿Por qué es importante?

| Problema | Solución IoT |
|----------|--------------|
| Ir al tanque a medir nivel | Medición automática cada 15 minutos |
| No saber el nivel de noche | Datos disponibles 24/7 en servidor |
| Anotar en libretas (errores humanos) | Datos digitales precisos |
| Sin alertas tempranas | Sistema de telemetría en tiempo real |

### Arquitectura General (Capas)

```
┌─────────────────────────────────────────┐
│   CAPA 1: PERCEPCIÓN (Sensor)           │
│   Sensor de nivel RS485 Modbus          │
└──────────────┬──────────────────────────┘
               ↓ cable RS485
┌──────────────┴──────────────────────────┐
│   CAPA 2: PROCESAMIENTO (Microcontrolador) │
│   ESP32 + Lógica de control             │
└──────────────┬──────────────────────────┘
               ↓ UART (Serial)
┌──────────────┴──────────────────────────┐
│   CAPA 3: COMUNICACIÓN (Módem Celular) │
│   SIMCOM A7672G (4G/GPRS)              │
└──────────────┬──────────────────────────┘
               ↓ Red celular
┌──────────────┴──────────────────────────┐
│   CAPA 4: TRANSPORTE (Protocolo)        │
│   MQTT sobre TLS (puerto 8883)          │
└──────────────┬──────────────────────────┘
               ↓ Internet
┌──────────────┴──────────────────────────┐
│   CAPA 5: APLICACIÓN (Servidor)         │
│   Broker MQTT + Dashboard              │
└─────────────────────────────────────────┘
```

---

## 2. 🌐 ¿QUÉ ES IoT?

**IoT (Internet of Things / Internet de las Cosas)** es la conexión de objetos físicos a Internet para que puedan enviar y recibir datos.

### Ejemplos Cotidianos de IoT:
- 🏠 **Termostato inteligente** (Nest): mide temperatura, sube datos a la nube
- ⌚ **Smartwatch**: mide ritmo cardíaco, lo envía a tu celular
- 🚗 **Auto conectado**: reporta ubicación y estado al fabricante
- 🌾 **Sensor de humedad en finca**: riega automáticamente según datos

### Las 4 Características Clave del IoT:
1. **Sensores**: capturan datos del mundo real
2. **Conectividad**: se comunican por Internet/red
3. **Procesamiento**: analizan los datos
4. **Acción**: muestran info, alertas o automatizan

---

## 3. 🔧 COMPONENTES DE HARDWARE

### 3.1 Microcontrolador ESP32

El "cerebro" del proyecto. Es un chip con:
- CPU dual-core de 240 MHz
- WiFi y Bluetooth integrados
- Múltiples puertos seriales (UART)
- Bajo consumo de energía

```
   ┌─────────────────────┐
   │      ESP32          │
   │  ┌──────────────┐   │
   │  │ CPU + WiFi   │   │
   │  │ + Bluetooth  │   │
   │  └──────────────┘   │
   │  [GPIO] [ADC] [UART]│
   └─────────────────────┘
```

### 3.2 Módem Celular SIMCOM A7672G

Módulo que se conecta a la red celular 4G para enviar datos a Internet. Usa una tarjeta SIM (como tu celular).

```
   ┌─────────────────────┐
   │      A7672G         │
   │  ┌──────────────┐   │
   │  │ GSM/4G/LTE   │   │
   │  │ + GPS (opt)  │   │
   │  └──────────────┘   │
   │  [PWRKEY] [UART]    │
   │  [SIM]   [ANTENA]   │
   └─────────────────────┘
```

### 3.3 Sensor de Nivel RS485 Modbus

Mide la distancia al agua o presión hidrostática. Se comunica por protocolo **Modbus RTU** sobre **RS485** (un estándar industrial robusto).

```
   ┌─────────────────────┐
   │  SENSOR DE NIVEL    │
   │  ┌──────────────┐   │
   │  │ Transductor  │   │
   │  │ + Conversor  │   │
   │  │ AD + RS485   │   │
   │  └──────────────┘   │
   │  [A+] [B-] [VCC]    │
   │       [GND]         │
   └─────────────────────┘
```

### 3.4 Tarjeta SIM (chip de teléfono)

Proporciona conectividad celular con un plan de datos de la operadora Claro (APN: `internet.ideasclaro`).

### 3.5 Convertidor USB-Serial (para programar el ESP32)

Necesario durante el desarrollo para cargar el código.

---

## 4. 🔌 DIAGRAMA DE CONEXIONES

### Diagrama Completo del Sistema

```
                    ┌──────────────────┐
                    │  Sensor Nivel    │
                    │  RS485           │
                    │                  │
                    │  A+ ─────────────┼──── Pin Sensor A+
                    │  B- ─────────────┼──── Pin Sensor B-
                    │  VCC ────────────┼──── 12V/24V
                    │  GND ────────────┼──── GND
                    └──────────────────┘
                           │
                  Cable trenzado RS485
                  (par diferencial A+ / B-)
                           │
                           ↓
    ┌──────────────────────────────────────────┐
    │              ESP32                       │
    │                                          │
    │  GPIO 17 (TX2) ───→ RS485 RX (A+)        │
    │  GPIO 16 (RX2) ───→ RS485 TX (B-)        │
    │                                          │
    │  GPIO 14 (PWRKEY) ──→ Módem PWRKEY       │
    │                                          │
    │  GPIO 13 (TX) ────→ Módem RX             │
    │  GPIO 12 (RX) ────→ Módem TX             │
    │                                          │
    │  GND ────────────────→ Módem GND         │
    │  3.3V / 5V ──────────→ Módem VCC        │
    └──────────────────────────────────────────┘
                    │              │
                    │              │
                    ↓              ↓
        ┌──────────────────┐  ┌──────────────────┐
        │  Módem A7672G    │  │  PC (Debug)      │
        │                  │  │                  │
        │  SIM ←─ Claro    │  │  USB-Serial      │
        │  Antena 4G       │  │  Monitor Serie   │
        │                  │  │                  │
        │  Red Celular ────┼──→ Internet         │
        └──────────────────┘  └──────────────────┘
```

### Diagrama Detallado de Cableado

```
    ┌─────────┐         UART          ┌──────────┐
    │  ESP32  │◄─────────────────────►│ A7672G   │
    │         │                       │          │
    │  GPIO13 │──── TX ──────────────►│ RX       │
    │  GPIO12 │◄─── RX ──────────────│ TX       │
    │  GPIO14 │──── PWRKEY ─────────►│ PWRKEY   │
    │  GND    │──── GND ─────────────│ GND      │
    │  5V/VIN │──── VCC ─────────────│ VCC (5V) │
    └─────────┘                       └──────────┘
    
    ┌─────────┐       RS485           ┌──────────┐
    │  ESP32  │◄─────────────────────►│ SENSOR   │
    │         │  (vía transceptor)    │          │
    │  GPIO17 │──── TX ──────────────►│ RX       │
    │  GPIO16 │◄─── RX ──────────────│ TX       │
    └─────────┘                       └──────────┘
```

---

## 5. 📋 TABLA MAESTRA DE PINES

### Cuadro Resumen de Pines Usados

| Pin ESP32 | GPIO | Función | Dirección | Conectado a | Notas |
|-----------|------|---------|-----------|-------------|-------|
| **GPIO 13** | 13 | UART TX (Serial1) | ESP → Módem | A7672G RX | Velocidad: 115200 baud |
| **GPIO 12** | 12 | UART RX (Serial1) | Módem → ESP | A7672G TX | Velocidad: 115200 baud |
| **GPIO 14** | 14 | PWRKEY | ESP → Módem | A7672G PWRKEY | Pulso para encender |
| **GPIO 17** | 17 | UART TX2 (RS485) | ESP → Sensor | Sensor RX (A+) | Velocidad: 9600 baud |
| **GPIO 16** | 16 | UART RX2 (RS485) | Sensor → ESP | Sensor TX (B-) | Velocidad: 9600 baud |

### Pin por Pin Explicado

#### 🔵 GPIO 13 (TX hacia módem)
```cpp
#define PIN_TX  13
```
- Es el pin que **ENVÍA** datos desde el ESP32 hacia el módem
- Los comandos AT (como `AT+COPS=?`) salen por aquí
- **IMPORTANTE**: cruza con el RX del módem (TX del ESP va a RX del otro)

#### 🔵 GPIO 12 (RX desde módem)
```cpp
#define PIN_RX  12
```
- Es el pin que **RECIBE** datos del módem hacia el ESP32
- Las respuestas a los comandos AT llegan por aquí
- **IMPORTANTE**: cruza con el TX del módem

#### 🔵 GPIO 14 (PWRKEY - Encendido del módem)
```cpp
#define PWRKEY  14
```
- Pin especial para **encender y apagar** el módem A7672G
- Funciona con un pulso: HIGH → LOW (esperar) → HIGH
- Es como el botón de encendido de un celular

#### 🔵 GPIO 17 (TX2 hacia sensor)
```cpp
// En: RS485.begin(9600, SERIAL_8N1, 16, 17);
```
- Envía los comandos Modbus al sensor de nivel
- Velocidad: 9600 baud (más lenta porque RS485 es más robusta)

#### 🔵 GPIO 16 (RX2 desde sensor)
- Recibe las respuestas del sensor de nivel
- Trae los datos medidos de distancia/presión

### Pines NO usados (importante)

| Pin | Por qué se deja libre |
|-----|----------------------|
| GPIO 0 | Se usa para boot mode (no conectar) |
| GPIO 2 | LED interno (evitar interferencia) |
| GPIO 6-11 | Conectados a la flash SPI (no usar) |
| GPIO 12 | ⚠️ Puede afectar el flash en boot |
| GPIO 15 | Señal de debug |

---

## 6. 📚 LIBRERÍAS UTILIZADAS

### 6.1 `<StreamDebugger.h>`

**¿Qué es?** Una utilidad para **depurar** comunicaciones seriales.

**¿Para qué sirve?** Permite "espiar" todo lo que se envía y recibe entre el ESP32 y el módem, mostrándolo en el Monitor Serie.

```cpp
#include <StreamDebugger.h>

#if DEBUG_AT
    StreamDebugger SerialAT(Serial1, Serial);
#else
    #define SerialAT Serial1
#endif

#define DEBUG_AT false
```

**Explicación detallada**:
- `StreamDebugger(Serial1, Serial)`: crea un "puente" que copia todo lo que pasa por `Serial1` (hacia el módem) y lo muestra también en `Serial` (Monitor Serie del PC).
- Si `DEBUG_AT` es `true`, verás todos los comandos AT en pantalla.
- Si es `false` (como en producción), no satura la pantalla.

**Analogía**: Es como poner un intercomunicador en una llamada para que otra persona escuche lo que se dice.

### 6.2 `"A76XX.h"`

**¿Qué es?** Librería específica para los módulos SIMCOM A76XX (incluido el A7672G que usamos).

**¿Qué hace?** Abstrae los comandos AT complejos en funciones simples como:
- `modem.init()`: inicializa el módem
- `modem.waitForRegistration()`: espera señal celular
- `modem.GPRSConnect(APN)`: conecta a internet
- `mqtt.publish(topic, mensaje)`: publica en MQTT

### 6.3 `<HardwareSerial.h>`

**¿Qué es?** Librería estándar de Arduino para usar los puertos seriales (UART) del ESP32.

**¿Para qué sirve?** El ESP32 tiene **3 puertos seriales** de hardware:
- `Serial`: GPIO 1 (TX0) y GPIO 3 (RX0) - usado para USB
- `Serial1`: cualquier GPIO - aquí usamos 13 y 12
- `Serial2`: cualquier GPIO - aquí usamos 16 y 17

```cpp
HardwareSerial RS485(2);  // Usa el Serial2
```

---

## 7. 🔍 EXPLICACIÓN LÍNEA POR LÍNEA DEL CÓDIGO

### SECCIÓN 1: Inclusión de Librerías (Líneas 1-3)

```cpp
#include <StreamDebugger.h>
#include "A76XX.h"
#include <HardwareSerial.h>
```

**¿Qué hace `#include`?**
- Es una directiva del preprocesador
- Le dice al compilador: "antes de compilar, copia el contenido de ese archivo aquí"
- `< >` busca en librerías del sistema
- `" "` busca primero en la carpeta del proyecto

**Analogía**: Es como cuando en un trabajo en equipo pides "trae la calculadora" y el equipo la trae y la incluye en la mesa de trabajo.

### SECCIÓN 2: Configuración de Depuración (Líneas 5-11)

```cpp
#define DEBUG_AT false

#if DEBUG_AT
    StreamDebugger SerialAT(Serial1, Serial);
#else
    #define SerialAT Serial1
#endif
```

**Explicación paso a paso**:

1. `#define DEBUG_AT false` → Define una constante llamada `DEBUG_AT` con valor `false`.

2. `#if DEBUG_AT` → Si DEBUG_AT es verdadero, entonces...
   - Crea un `StreamDebugger` llamado `SerialAT` que duplica todo lo que pasa por `Serial1` también al `Serial` (USB al PC).

3. `#else` → Si no, entonces...
   - `#define SerialAT Serial1` → `SerialAT` es simplemente un alias de `Serial1`.

4. El resultado: tenemos un nombre genérico `SerialAT` que **se comporta diferente según el modo**.

**¿Por qué se hace esto?**
- En desarrollo: activas el debug y ves todo
- En producción: lo desactivas para ahorrar memoria y no saturar la salida

### SECCIÓN 3: Definición de Pines (Líneas 13-15)

```cpp
#define PIN_TX  13
#define PIN_RX  12
#define PWRKEY  14
```

**¿Qué es `#define`?**
- Es una directiva para crear **constantes simbólicas**
- Antes de compilar, el preprocesador reemplaza cada ocurrencia de `PIN_TX` por `13`
- Es como un "buscar y reemplazar" automático

**¿Por qué usar nombres en vez de números?**
- Legibilidad: `digitalWrite(PWRKEY, HIGH)` es más claro que `digitalWrite(14, HIGH)`
- Mantenibilidad: si cambias el pin, solo lo cambias en un lugar

### SECCIÓN 4: Constantes de Configuración (Líneas 17-24)

```cpp
const char* APN           = "internet.ideasclaro";
const char* MQTT_HOST     = "148.113.225.209";
const int   MQTT_PORT     = 8883;
const char* MQTT_USER     = "gprs-devices";
const char* MQTT_PASS     = "Cengicana2024Gprs!";
const char* CLIENT_ID     = "cengicana-nivel-01";
const char* MQTT_TOPIC    = "gprs/device/cengicana-nivel-01/event/up";
const char* CA_CERTNAME   = "cengicana.pem";
```

**Explicación de cada constante**:

#### APN (Access Point Name) - Nombre del Punto de Acceso
- `"internet.ideasclaro"`: identifica la red de la operadora
- **Analogía**: Es como el "nombre de la WiFi" pero para redes celulares
- Cada operadora tiene su APN (Movistar, Claro, Tigo, etc.)

#### MQTT_HOST - Dirección del Servidor
- `148.113.225.209`: IP del broker MQTT
- Podría ser también un dominio como `mqtt.cengicana.com`
- Es **la dirección de la casa** a donde mandamos los datos

#### MQTT_PORT - Puerto de Conexión
- `8883`: puerto estándar para **MQTT sobre TLS** (cifrado)
- `1883`: sería MQTT sin cifrar (inseguro)
- **Analogía**: Es como el "departamento" dentro del edificio

#### Credenciales MQTT
- `MQTT_USER` y `MQTT_PASS`: usuario y contraseña para autenticarse en el broker
- Es como usuario/contraseña de un correo electrónico

#### CLIENT_ID - Identificador Único
- `"cengicana-nivel-01"`: identifica este dispositivo específico
- **Importante**: cada dispositivo IoT debe tener un ID único
- Como el número de serie de un producto

#### MQTT_TOPIC - Tema/Canal de Publicación
- `"gprs/device/cengicana-nivel-01/event/up"`: canal donde publicamos
- Estructura jerárquica como carpetas: `gprs/dispositivo/ID/evento/dirección`
- **Analogía**: Como un hashtag en Twitter o un canal de Slack

#### CA_CERTNAME - Certificado Raíz
- `"cengicana.pem"`: archivo con el certificado que valida al servidor
- Es como el "sello de autenticidad" que verifica que el servidor es legítimo

### SECCIÓN 5: Intervalos de Tiempo (Líneas 26-27)

```cpp
#define INTERVALO_MS      900000UL
#define KEEPALIVE_MS       60000UL
```

**¿Qué es `UL` al final?**
- `UL` significa **U**nsigned **L**ong (entero largo sin signo)
- Tipo de dato: 32 bits, solo positivos, rango 0 a 4,294,967,295

**¿Cuánto es 900000UL?**
- 900,000 milisegundos = 900 segundos = **15 minutos**
- Es cada cuánto se lee el sensor y se publica

**¿Cuánto es 60000UL?**
- 60,000 milisegundos = 60 segundos = **1 minuto**
- Es cada cuánto se verifica que la conexión MQTT siga viva

**Tabla de conversión**:
| Milisegundos | Segundos | Minutos |
|--------------|----------|---------|
| 1,000 ms | 1 s | - |
| 60,000 ms | 60 s | 1 min |
| 900,000 ms | 900 s | 15 min |
| 3,600,000 ms | 3,600 s | 60 min |

### SECCIÓN 6: Configuración del Puerto RS485 (Líneas 29-30)

```cpp
HardwareSerial RS485(2);
byte query[] = {0x01, 0x03, 0x00, 0x04, 0x00, 0x01, 0xC5, 0xCB};
```

#### HardwareSerial RS485(2)
- Crea un objeto para usar el **puerto serial 2** del ESP32
- El parámetro `2` significa "Serial2" (puerto número 2)

#### El array `query` - Comando Modbus
```
{0x01, 0x03, 0x00, 0x04, 0x00, 0x01, 0xC5, 0xCB}
```

**Desglose byte por byte**:

| Posición | Hex | Significado |
|----------|-----|-------------|
| 0 | `0x01` | **Dirección del esclavo** (slave address = 1) |
| 1 | `0x03` | **Código de función** (Read Holding Registers) |
| 2 | `0x00` | Byte alto de dirección de registro |
| 3 | `0x04` | Byte bajo → Registro **4** (0x0004) |
| 4 | `0x00` | Byte alto de cantidad |
| 5 | `0x01` | Byte bajo → Leer **1** registro (0x0001) |
| 6 | `0xC5` | Byte alto de **CRC** |
| 7 | `0xCB` | Byte bajo de CRC → `0xC5CB` |

**¿Qué hace este comando?**
- "Esclavo 1, dame el valor del registro 4 (1 solo registro)"
- Es como decir: "Oye sensor número 1, pásame el dato guardado en la posición 4"

**¿Qué es CRC?**
- **C**yclic **R**edundancy **C**heck (Verificación de Redundancia Cíclica)
- Es un código de detección de errores
- Si el mensaje se corrompe en el camino, el CRC no coincidirá y sabremos que hay error

### SECCIÓN 7: Objetos Globales (Líneas 32-33)

```cpp
A76XX modem(SerialAT);
A76XXMQTTClient mqtt(modem, CLIENT_ID, true);
```

**Analogía con POO (Programación Orientada a Objetos)**:

```cpp
A76XX modem(SerialAT);
//  ↑        ↑
//  Clase    Nombre del objeto
//           (como un "perro" llamado "Firulais")
//
//  (SerialAT) = con qué se comunica
```

```cpp
A76XXMQTTClient mqtt(modem, CLIENT_ID, true);
//                   │       │          │
//                   │       │          └── ¿Usar TLS? (true=sí)
//                   │       └─── ID único
//                   └─── Necesita un módem para funcionar
```

**Variables de control de tiempo (líneas 35-36)**:

```cpp
unsigned long ultimaLectura = 0;
unsigned long ultimoKeepalive = 0;
```

- Guardan el **momento en milisegundos** de la última acción
- Se comparan con `millis()` actual para saber si ya pasó el tiempo

---

## 8. 🔄 FUNCIONES PRINCIPALES (ANÁLISIS DETALLADO)

### 8.1 Función `leerNivel()` (Líneas 38-53)

Esta función se comunica con el sensor de nivel por Modbus y devuelve el valor medido.

```cpp
float leerNivel() {
  while (RS485.available()) RS485.read();
  RS485.write(query, sizeof(query));
  RS485.flush();
  unsigned long t = millis();
  while (RS485.available() < 7 && millis() - t < 500);
  if (RS485.available() >= 7) {
    byte resp[7];
    RS485.readBytes(resp, 7);
    if (resp[0] == 0x01 && resp[1] == 0x03 && resp[2] == 0x02) {
      int16_t raw = (resp[3] << 8) | resp[4];
      return raw / 10.0;
    }
  }
  return -1.0;
}
```

**Análisis paso a paso**:

#### Paso 1: Limpiar el buffer (línea 39)
```cpp
while (RS485.available()) RS485.read();
```
- **`available()`**: ¿Hay datos en el buffer? Devuelve número de bytes
- **`read()`**: Lee un byte del buffer
- **¿Por qué?** Limpia basura que haya quedado de comunicaciones anteriores
- **Analogía**: Antes de hablar con alguien, te aclaras la garganta

#### Paso 2: Enviar el comando Modbus (línea 40)
```cpp
RS485.write(query, sizeof(query));
```
- **`write(array, tamaño)`**: envía los bytes del array `query`
- **`sizeof(query)`**: obtiene el tamaño del array (8 bytes)
- El sensor recibe: "dame el registro 4, soy el esclavo 1"

#### Paso 3: Esperar a que se envíe (línea 41)
```cpp
RS485.flush();
```
- **`flush()`**: espera a que TODOS los datos se hayan enviado físicamente
- No es lo mismo que limpiar el buffer (eso es una confusión común)
- **Analogía**: Esperar a que la carta llegue al buzón antes de irte

#### Paso 4: Esperar respuesta (línea 43)
```cpp
unsigned long t = millis();
while (RS485.available() < 7 && millis() - t < 500);
```
- Guarda el tiempo actual en `t`
- Bucle que espera mientras:
  - Haya menos de 7 bytes recibidos, **Y**
  - No hayan pasado 500 ms (timeout)
- **Analogía**: Esperar la respuesta a tu pregunta, pero máximo medio minuto

#### Paso 5: Verificar y procesar respuesta (líneas 44-51)
```cpp
if (RS485.available() >= 7) {
  byte resp[7];
  RS485.readBytes(resp, 7);
  if (resp[0] == 0x01 && resp[1] == 0x03 && resp[2] == 0x02) {
    int16_t raw = (resp[3] << 8) | resp[4];
    return raw / 10.0;
  }
}
```

**Estructura esperada de la respuesta** (7 bytes):
```
┌────────┬────────┬────────┬────────┬────────┬────────┬────────┐
│  0x01  │  0x03  │  0x02  │ High   │  Low   │  CRCH  │  CRCL  │
│  Dir   │ Func   │  #reg  │ byte   │ byte   │        │        │
└────────┴────────┴────────┴────────┴────────┴────────┴────────┘
```

- **`resp[0] == 0x01`**: Verifica que venga del esclavo 1
- **`resp[1] == 0x03`**: Verifica que sea la función de lectura
- **`resp[2] == 0x02`**: Verifica que hay 2 bytes de datos (1 registro = 2 bytes)
- **`(resp[3] << 8) | resp[4]`**: Combina los 2 bytes en un entero de 16 bits

**¿Cómo funciona `<< 8` y `|`?**

```cpp
int16_t raw = (resp[3] << 8) | resp[4];
```

Supongamos:
- `resp[3] = 0x01` (byte alto)
- `resp[4] = 0x2C` (byte bajo = 44)

Proceso:
1. `0x01 << 8` = `0x0100` (desplaza 8 bits a la izquierda)
2. `0x0100 | 0x2C` = `0x012C` (combina con OR)
3. `0x012C` en decimal = **300**

```
Binario:
  0x01 = 0000 0001
  <<8  = 0000 0001 0000 0000  (8 ceros a la derecha)
  0x2C = 0010 1100
  OR   = 0000 0001 0010 1100  = 0x012C = 300
```

- `return raw / 10.0`: divide por 10 para tener el valor en cm (con decimales)
- **Ejemplo**: `300 / 10.0 = 30.0 cm`

#### Paso 6: Valor de error (línea 52)
```cpp
return -1.0;
```
- Si algo falló, devuelve `-1.0` como señal de error
- El código que llama sabe que `-1` significa "no se pudo leer"

### 8.2 Función `encenderModem()` (Líneas 55-65)

```cpp
void encenderModem() {
  Serial.println("Encendiendo A7672G...");
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, HIGH);
  delay(100);
  digitalWrite(PWRKEY, LOW);
  delay(1500);
  digitalWrite(PWRKEY, HIGH);
  Serial.println("Esperando arranque (30s)...");
  delay(30000);
}
```

**¿Qué es PWRKEY?**
- Pin que enciende/apaga el módem SIMCOM
- Funciona con una **secuencia de pulsos específica**:
  1. HIGH (encender lógica)
  2. LOW durante al menos 1 segundo
  3. HIGH (el módem detecta esto y arranca)
  4. Esperar a que termine de arrancar (hasta 30 segundos)

**Análisis del pulso**:
```
PWRKEY:  ___┌──┐________________________________________
               100ms   1500ms              HIGH indefinido
HIGH     ────┘  └─────────────────────────────────────────
            100ms  LOW durante 1500ms     HIGH final
```

**¿Por qué 30 segundos?**
- Los módulos celulares tardan en:
  - Conectarse a la red (10-15 s)
  - Registrar la SIM (5-10 s)
  - Inicializar el firmware (5-10 s)
- Es seguro esperar 30 s

**Analogía**: Es como el botón de encendido de una computadora de escritorio: hay que mantenerlo presionado un momento, y luego esperar a que cargue el sistema operativo.

### 8.3 Función `conectarRed()` (Líneas 67-90)

```cpp
bool conectarRed() {
  Serial.print("Iniciando modem... ");
  if (modem.init() == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Esperando red... ");
  if (modem.waitForRegistration(120000L) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Conectando GPRS... ");
  if (modem.GPRSConnect(APN) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");
  delay(3000);
  return true;
}
```

**Función de retorno `bool`**:
- Devuelve `true` si todo salió bien
- Devuelve `false` si algo falló
- Como una pregunta de sí o no

**Tres pasos críticos**:

#### Paso 1: `modem.init()`
- Envía comandos AT básicos al módem
- Verifica que responda
- Configura parámetros iniciales

#### Paso 2: `modem.waitForRegistration(120000L)`
- Espera a que la SIM se **registre en la red celular**
- Timeout: 120,000 ms = **2 minutos**
- Sin registro, no podemos hacer nada

#### Paso 3: `modem.GPRSConnect(APN)`
- Activa la **conexión de datos** (GPRS = servicio general de paquetes por radio)
- Usa el APN `"internet.ideasclaro"` de la operadora Claro
- Después de esto, el módem ya tiene "Internet"

**`delay(3000)`**: Espera 3 segundos para que la conexión se estabilice

### 8.4 Función `conectarMQTT()` (Líneas 92-115)

```cpp
bool conectarMQTT() {
  Serial.print("Configurando certificado... ");
  if (mqtt.setCaCert(CA_CERTNAME) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Iniciando cliente MQTT... ");
  if (mqtt.begin() == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Conectando al broker... ");
  if (mqtt.connect(MQTT_HOST, MQTT_PORT, true, 60,
                   MQTT_USER, MQTT_PASS, NULL, NULL, 0) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");
  return true;
}
```

**Análisis del método `mqtt.connect()`**:

```cpp
mqtt.connect(
  MQTT_HOST,    // Servidor: 148.113.225.209
  MQTT_PORT,    // Puerto: 8883 (TLS)
  true,         // ¿Limpiar sesión? true = sí
  60,           // Keepalive: 60 segundos
  MQTT_USER,    // Usuario: gprs-devices
  MQTT_PASS,    // Contraseña
  NULL,         // Will topic (tema de testamento) = ninguno
  NULL,         // Will message (mensaje de testamento) = ninguno
  0             // QoS del will = 0
);
```

**¿Qué es el "testamento" (Last Will and Testament)?**
- Es un mensaje que el broker envía automáticamente si el dispositivo se desconecta sin avisar
- Útil para detectar caídas del sistema
- Aquí no se usa (`NULL`)

### 8.5 Función `publicarNivel()` (Líneas 117-127)

```cpp
bool publicarNivel(float nivel) {
  String payload = "{\"device_id\":\"" + String(CLIENT_ID) +
                   "\",\"nivel_cm\":" + String(nivel, 1) + "}";

  if (mqtt.publish(MQTT_TOPIC, payload.c_str(), 0, 60) == false) {
    Serial.println("Error publicando");
    return false;
  }
  Serial.printf("Publicado: %s\n", payload.c_str());
  return true;
}
```

**Construcción del JSON**:

```cpp
String payload = "{\"device_id\":\"" + String(CLIENT_ID) +
                 "\",\"nivel_cm\":" + String(nivel, 1) + "}";
```

Con `CLIENT_ID = "cengicana-nivel-01"` y `nivel = 30.5`:

Resultado del JSON:
```json
{"device_id":"cengicana-nivel-01","nivel_cm":30.5}
```

**Partes del JSON**:
- `{` y `}`: indican objeto JSON
- `"device_id":`: nombre del campo 1
- `"cengicana-nivel-01"`: valor del campo 1
- `"nivel_cm":`: nombre del campo 2
- `30.5`: valor del campo 2 (número)

**Parámetros de `mqtt.publish()`**:

```cpp
mqtt.publish(
  MQTT_TOPIC,       // Tópico: gprs/device/cengicana-nivel-01/event/up
  payload.c_str(),  // Mensaje: el JSON como texto
  0,                // QoS 0: "fire and forget" (enviar y olvidar)
  60                // retain: false, pero 60... (esto es retain flag, debería ser bool)
);
```

**Niveles de QoS (Quality of Service)**:
- **QoS 0**: "Envíalo y ya" - sin confirmación
- **QoS 1**: "Al menos una vez" - puede llegar duplicado
- **QoS 2**: "Exactamente una vez" - más lento pero seguro

### 8.6 Función `setup()` (Líneas 129-151)

```cpp
void setup() {
  Serial.begin(115200);
  RS485.begin(9600, SERIAL_8N1, 16, 17);
  Serial1.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX);
  delay(1000);

  encenderModem();

  if (!conectarRed()) {
    Serial.println("Error de red — reiniciando en 30s");
    delay(30000);
    ESP.restart();
  }

  if (!conectarMQTT()) {
    Serial.println("Error MQTT — reiniciando en 30s");
    delay(30000);
    ESP.restart();
  }

  Serial.println("=== Sistema listo ===");
  ultimaLectura = millis() - INTERVALO_MS;
}
```

**`void setup()`** se ejecuta **UNA SOLA VEZ** al arrancar el ESP32.

**Análisis línea por línea**:

#### `Serial.begin(115200)`
- Inicializa el puerto USB-Serial
- Velocidad: 115200 baud (bits por segundo)
- **Baud**: unidad de velocidad de comunicación serial

#### `RS485.begin(9600, SERIAL_8N1, 16, 17)`
- Inicializa el Serial2 para RS485
- Velocidad: 9600 baud (más lenta por la robustez de RS485)
- Formato: `SERIAL_8N1` = 8 bits de datos, sin paridad, 1 bit de stop
- Pines: RX=16, TX=17

**Tabla de formatos seriales**:
| Formato | Significado |
|---------|-------------|
| 8N1 | 8 datos, sin paridad, 1 stop (el más común) |
| 8E1 | 8 datos, paridad par, 1 stop |
| 8O1 | 8 datos, paridad impar, 1 stop |
| 8N2 | 8 datos, sin paridad, 2 stop |

#### `Serial1.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX)`
- Inicializa el Serial1 para el módem
- Velocidad: 115200 baud (más rápida)
- Pines: RX=12, TX=13

#### `delay(1000)`
- Espera 1 segundo para que todo se estabilice

#### `encenderModem()`
- Llama a la función que vimos antes

#### `if (!conectarRed())` ... `ESP.restart();`
- Si falla la red, espera 30 segundos y reinicia el ESP32
- **Estrategia de recuperación**: si no se puede conectar, intenta de nuevo

#### `ultimaLectura = millis() - INTERVALO_MS;`
- Truco para que la primera lectura sea **inmediata**
- Si `ultimaLectura = 0`, la primera comparación sería: `ahora - 0 = mucho`
- Al ponerlo en `millis() - INTERVALO_MS`, simulamos que ya pasó un ciclo completo

### 8.7 Función `loop()` (Líneas 153-192) - EL CORAZÓN DEL PROGRAMA

```cpp
void loop() {
  unsigned long ahora = millis();
  ...
}
```

**`loop()` se ejecuta en bucle infinito** (millones de veces por segundo).

#### Sección A: Keepalive MQTT (Líneas 156-174)

```cpp
if (ahora - ultimoKeepalive >= KEEPALIVE_MS) {
  ultimoKeepalive = ahora;
  if (!mqtt.isConnected()) {
    ...
  }
}
```

**¿Qué es el Keepalive?**
- Cada 60 segundos, verifica si MQTT sigue conectado
- Si no lo está, intenta reconectar
- Primero solo MQTT, luego toda la red si falla

**Diagrama de decisión**:
```
¿Pasaron 60s desde último keepalive?
  ├── NO → sigue con el resto del loop
  └── SÍ →
        ¿MQTT está conectado?
        ├── SÍ → todo bien
        └── NO →
              Intentar reconectar MQTT
              ├── ÉXITO → log "Reconectado OK"
              └── FALLO → Reconectar red completa
                            ├── ÉXITO → log "Reconectado OK"
                            └── FALLO → ESP.restart()
```

#### Sección B: Lectura y publicación (Líneas 177-189)

```cpp
if (ahora - ultimaLectura >= INTERVALO_MS) {
  ultimaLectura = ahora;
  Serial.println("\n--- Ciclo de lectura ---");
  float nivel = leerNivel();
  
  if (nivel >= 0) {
    Serial.printf("Nivel: %.1f cm\n", nivel);
    publicarNivel(nivel);
  } else {
    Serial.println("Error leyendo sensor");
  }
}
```

**Análisis de `Serial.printf("Nivel: %.1f cm\n", nivel)`**:
- `printf` significa "print formatted" (imprimir con formato)
- `%.1f` significa: imprime un número float con 1 decimal
- `\n` es un salto de línea

**Ejemplo de salida**:
```
Nivel: 30.5 cm
```

**Lógica condicional**:
- `nivel >= 0`: si la lectura fue exitosa (no es -1)
- `nivel < 0`: si hubo error (valor centinela)

#### `delay(1000)` (Línea 191)
- Pausa 1 segundo
- Evita que el loop() se ejecute millones de veces por segundo consumiendo CPU
- Da tiempo a otros procesos del sistema

---

## 9. 📡 PROTOCOLOS DE COMUNICACIÓN

### 9.1 UART (Universal Asynchronous Receiver-Transmitter)

```
ESP32                         Módem/Sensor
  TX ●───────────────────────► RX
  RX ◄─────────────────────── TX
  GND ●────────────────────── GND
```

- Comunicación **asíncrona** (sin reloj compartido)
- Usa solo 2 líneas: TX (transmite) y RX (recibe)
- Más un GND común

**Conceptos clave**:
- **Baud rate**: velocidad en bits/segundo (9600, 115200, etc.)
- **Bit de start**: marca el inicio de un byte
- **Bits de datos**: típicamente 8
- **Bit de stop**: marca el final (1 o 2)

### 9.2 RS485

```
ESP32 (con transceptor)         Sensor
  TX ──► Transceptor ──► A+ ────► A+ (RX)
  RX ◄── Transceptor ◄── B- ────► B- (TX)
```

**Ventajas sobre UART directo**:
- **Diferencial**: usa 2 cables (A+ y B-) con voltajes opuestos
- **Inmunidad al ruido**: perfecto para ambientes industriales
- **Largas distancias**: hasta 1200 metros
- **Multi-dispositivo**: hasta 32 dispositivos en el mismo bus

### 9.3 Modbus RTU

**Protocolo industrial** estándar creado por Modicon en 1979.

**Estructura de un mensaje Modbus**:
```
┌──────────┬──────────┬──────────┬──────────┬──────────┐
│  Slave   │ Function │  Data    │   CRC    │  (CRC)   │
│  Addr    │  Code    │          │  High    │   Low    │
│ (1 byte) │ (1 byte) │ (N bytes)│ (1 byte) │ (1 byte) │
└──────────┴──────────┴──────────┴──────────┴──────────┘
```

**Funciones comunes**:
| Código | Función |
|--------|---------|
| 0x01 | Read Coils |
| 0x02 | Read Discrete Inputs |
| 0x03 | Read Holding Registers |
| 0x04 | Read Input Registers |
| 0x05 | Write Single Coil |
| 0x06 | Write Single Register |

### 9.4 MQTT (Message Queuing Telemetry Transport)

**Protocolo de mensajería** diseñado para IoT por IBM en 1999.

**Arquitectura**:
```
                          ┌──────────────┐
                          │   BROKER     │
                          │  (Servidor)  │
                          └──────┬───────┘
                                 │
              ┌──────────────────┼──────────────────┐
              │                  │                  │
         ┌────▼────┐        ┌────▼────┐        ┌────▼────┐
         │Publisher│        │Publisher│        │Publisher│
         │  (ESP)  │        │  (ESP)  │        │  (ESP)  │
         └─────────┘        └─────────┘        └─────────┘
              │                  │                  │
              └──── publica ────►│◄──── publica ───┘
                          "topic/agua"
                                 │
                          ┌──────▼───────┐
                          │  Subscriber  │
                          │  (Dashboard) │
                          └──────────────┘
```

**Conceptos clave**:

#### Topic (Tema)
- Cadena jerárquica separada por `/`
- Ejemplo: `gprs/device/cengicana-nivel-01/event/up`
- **Comodines**:
  - `+`: un nivel (cualquier cosa en ese nivel)
  - `#`: múltiples niveles (todo lo que sigue)

#### QoS (Quality of Service)
- **QoS 0**: "at most once" - puede no llegar
- **QoS 1**: "at least once" - puede llegar duplicado
- **QoS 2**: "exactly once" - llega exactamente una vez

#### Retain (Retener)
- El broker guarda el último mensaje de cada topic
- Los nuevos subscribers reciben ese mensaje inmediatamente

### 9.5 TLS (Transport Layer Security)

**Cifrado** de la comunicación MQTT.

```
┌────────────────────────────────────┐
│   MQTT (puerto 8883)               │
├────────────────────────────────────┤
│   TLS 1.2 / 1.3 (cifrado)         │
├────────────────────────────────────┤
│   TCP (transporte)                 │
├────────────────────────────────────┤
│   IP (red)                         │
├────────────────────────────────────┤
│   Red Celular (GPRS/4G)           │
└────────────────────────────────────┘
```

**¿Por qué TLS?**
- Sin TLS: los datos viajan "en texto claro" - cualquier intermediario los puede leer
- Con TLS: los datos van cifrados - solo emisor y receptor los entienden

**El certificado CA (`.pem`)**:
- Archivo que valida la identidad del servidor
- Como un "sello de autenticidad" oficial
- El cliente verifica que el certificado sea confiable

---

## 10. 💧 SISTEMA DE NIVELES DE TANQUE

### Representación Visual del Tanque

```
        ┌─────────────────┐  ← Borde superior (0 cm desde el borde)
        │                 │
        │                 │  ← ESPACIO VACÍO (aire)
        │                 │
        │                 │ 30 cm (nivel actual)
════════│═════════════════│════ ← Superficie del agua
        │                 │
        │                 │  ← AGUA
        │                 │
        │                 │
        │                 │
        │                 │ 100 cm (fondo)
        └─────────────────┘
```

### ¿Cómo se calcula el nivel?

**Tipo 1: Sensor de distancia ultrasónico**
- Mide el tiempo que tarda un pulso de sonido en ir y volver
- Distancia = (velocidad_sonido × tiempo) / 2
- **Nivel** = altura_tanque - distancia_medida

**Tipo 2: Sensor de presión hidrostática**
- Mide la presión del agua a esa profundidad
- Presión = densidad × gravedad × profundidad
- **Nivel** = presión / (densidad × gravedad)

**Tipo 3: Sensor de flotador con encoder**
- Mide cuánto cable se ha desenrollado
- **Nivel** = distancia_desenrollada

### En este código

El comando Modbus lee un **registro** del sensor. El sensor devuelve un valor entero de 16 bits. La fórmula `raw / 10.0` lo convierte a centímetros con un decimal.

**Ejemplo práctico**:
- Sensor devuelve `300` (crudo)
- `300 / 10.0 = 30.0` cm
- Si el tanque tiene 200 cm de alto, está al 15% de capacidad

---

## 11. 🔐 SISTEMA DE SEGURIDAD MQTT (TLS)

### El certificado `cengicana.pem`

**¿Qué contiene?**
- La clave pública del servidor MQTT
- La firma de una autoridad certificadora (CA)
- Información sobre el dominio/IP

**¿Cómo funciona TLS?**

```
1. ESP32 se conecta al broker MQTT
2. Broker envía su certificado
3. ESP32 verifica el certificado con el CA
4. Si es válido, se establece una conexión cifrada
5. Toda la comunicación va cifrada (AES-256, etc.)
```

**¿Qué pasa si el certificado no es válido?**
- La conexión falla
- El ESP32 no envía datos
- Esto previene ataques de "hombre en el medio"

**En el código**:
```cpp
const char* CA_CERTNAME = "cengicana.pem";
// ...
if (mqtt.setCaCert(CA_CERTNAME) == false) {
    Serial.println("ERROR");
    return false;
}
```

**¿Dónde se almacena el certificado?**
- Se sube al sistema de archivos del ESP32 (LittleFS o SPIFFS)
- La librería A76XX lo lee al momento de configurar TLS

---

## 12. ⚠️ MANEJO DE ERRORES Y RECONEXIÓN

### Estrategia General: "Defensive Programming"

El código está diseñado para **asumir que las cosas pueden fallar** y recuperarse automáticamente.

### Tipos de Fallos Posibles

| Fallo | Causa | Solución en el código |
|-------|-------|----------------------|
| Módem no enciende | Falla de hardware, energía | PWRKEY pulsa de nuevo |
| Sin señal celular | Zona sin cobertura, antena mala | Reintentar cada 2 min |
| No conecta GPRS | APN incorrecto, sin datos | Reintentar al fallar MQTT |
| MQTT no conecta | Broker caído, internet lento | Reintenta y reinicia si falla |
| Sensor no responde | Cable roto, sensor dañado | Devuelve -1.0, sigue intentando |
| Conexión MQTT se cae | Red inestable | Reconecta cada 60 segundos |

### Sistema de Reinicio (Watchdog)

```cpp
if (!conectarRed()) {
    Serial.println("Error de red — reiniciando en 30s");
    delay(30000);
    ESP.restart();
}
```

- Si todo falla, **reinicia el ESP32**
- Esto borra memoria y empieza de cero
- Es como el "Ctrl+Alt+Sup" de un computador

### El método `loop()` como vigilante

```
Cada 1 segundo:
  - ¿Pasaron 60 segundos desde último keepalive?
    - SÍ → verifica MQTT, reconecta si es necesario
  - ¿Pasaron 15 minutos desde última lectura?
    - SÍ → lee sensor y publica
```

### Diagrama de Estados

```
         ┌─────────┐
         │ INICIO  │
         └────┬────┘
              ↓
      ┌───────────────┐
      │  Encender     │ ←─── Falla ───→ Reintentar
      │  Módem        │
      └───────┬───────┘
              ↓ OK
      ┌───────────────┐
      │  Conectar Red │ ←─── Falla ───→ Reiniciar ESP
      │  Celular      │
      └───────┬───────┘
              ↓ OK
      ┌───────────────┐
      │  Conectar     │ ←─── Falla ───→ Reiniciar ESP
      │  MQTT         │
      └───────┬───────┘
              ↓ OK
      ┌───────────────┐
      │  EN OPERACIÓN │ ←─── Desconexión ──→ Reconectar
      │  (loop)       │
      └───────────────┘
```

---

## 13. 📤 EJEMPLOS PRÁCTICOS Y SALIDAS

### 13.1 Salida en el Monitor Serie al arrancar

```
Encendiendo A7672G...
Esperando arranque (30s)...
Iniciando modem... OK
Esperando red... OK
Conectando GPRS... OK
Configurando certificado... OK
Iniciando cliente MQTT... OK
Conectando al broker... OK
=== Sistema listo ===

--- Ciclo de lectura ---
Nivel: 45.3 cm
Publicado: {"device_id":"cengicana-nivel-01","nivel_cm":45.3}
```

### 13.2 Salida cuando hay error de lectura

```
--- Ciclo de lectura ---
Error leyendo sensor
```

### 13.3 Salida cuando MQTT se desconecta

```
MQTT desconectado — reconectando...
Configurando certificado... OK
Iniciando cliente MQTT... OK
Conectando al broker... OK
Reconectado OK
```

### 13.4 Ejemplo de JSON recibido por el broker

**Tópico**: `gprs/device/cengicana-nivel-01/event/up`

**Payload**:
```json
{
  "device_id": "cengicana-nivel-01",
  "nivel_cm": 45.3
}
```

### 13.5 Flujo Completo de un Ciclo de 15 Minutos

```
T = 0:00    Loop normal
T = 0:01    Loop normal
...
T = 1:00    Keepalive: ¿MQTT conectado? Sí
T = 1:01    Loop normal
...
T = 15:00   Ciclo de lectura:
            1. Limpiar buffer RS485
            2. Enviar comando Modbus (8 bytes)
            3. Esperar respuesta (7 bytes)
            4. Procesar respuesta
            5. Construir JSON
            6. Publicar en MQTT
            7. Log en Serial
T = 15:01   Loop normal
...
T = 16:00   Keepalive
```

### 13.6 Cálculo de Consumo de Datos

**Por mensaje**:
- JSON: `{"device_id":"cengicana-nivel-01","nivel_cm":45.3}`
- Tamaño: ~50 bytes
- Con overhead MQTT/TLS: ~200 bytes

**Por día**:
- 4 lecturas por hora × 24 horas = 96 lecturas
- 96 × 200 bytes = ~19 KB/día
- **Muy poco** - perfecto para planes de datos básicos

**Por mes**:
- 19 KB × 30 = ~570 KB/mes
- Casi 1 MB - mucho más barato que WiFi de planta

---

## 14. 📖 GLOSARIO DE TÉRMINOS

| Término | Significado |
|---------|-------------|
| **APN** | Access Point Name - nombre del punto de acceso a la red celular |
| **AT Command** | Comandos de texto que controlan módems (empiezan con "AT") |
| **Baud** | Unidad de velocidad de comunicación serial (bits/segundo) |
| **Broker MQTT** | Servidor central que recibe y distribuye mensajes MQTT |
| **CRC** | Cyclic Redundancy Check - código de detección de errores |
| **DNS** | Domain Name System - traduce nombres a IPs |
| **GPIO** | General Purpose Input/Output - pines de uso general |
| **GPRS** | General Packet Radio Service - datos por red celular 2G/3G |
| **GSM** | Global System for Mobile - estándar de celulares |
| **HTTP** | Hypertext Transfer Protocol - protocolo web |
| **IoT** | Internet of Things - Internet de las Cosas |
| **IP** | Internet Protocol - dirección única en la red |
| **JSON** | JavaScript Object Notation - formato de datos |
| **Keepalive** | Mensaje periódico para mantener una conexión viva |
| **LTE** | Long Term Evolution - 4G |
| **Modbus** | Protocolo de comunicación industrial |
| **MQTT** | Message Queuing Telemetry Transport - protocolo IoT |
| **Payload** | Carga útil - el contenido del mensaje |
| **PWRKEY** | Power Key - pin de encendido del módem |
| **QoS** | Quality of Service - nivel de garantía de entrega |
| **RS485** | Estándar de comunicación serial industrial |
| **SIM** | Subscriber Identity Module - tarjeta del celular |
| **SSL/TLS** | Secure Sockets Layer / Transport Layer Security - cifrado |
| **Topic** | Tema o canal en MQTT |
| **UART** | Universal Async Receiver Transmitter - puerto serial |
| **WiFi** | Wireless Fidelity - red inalámbrica local |

---

## 15. ❓ PREGUNTAS FRECUENTES PARA UNIVERSITARIOS

### P1: ¿Por qué usar GPRS/4G en vez de WiFi?

**WiFi**:
- Limitado a ~50 metros
- Necesita un router
- Desventaja en zonas rurales/industriales

**GPRS/4G**:
- Cobertura de varios km
- Usa la red celular (torres)
- Perfecto para lugares remotos

### P2: ¿Qué pasa si se va la luz?

- El sistema se apaga
- Al volver la luz, el ESP32 arranca y comienza `setup()` de nuevo
- Se reconectará automáticamente

### P3: ¿Por qué cada 15 minutos y no más seguido?

- **Ahorro de datos**: menos mensajes = menos costo
- **Batería**: si es solar, ahorra energía
- **Suficiente para monitoreo**: 15 min es adecuado para nivel de agua
- **Se puede cambiar**: modifica `INTERVALO_MS`

### P4: ¿Por qué MQTT y no HTTP?

| Característica | HTTP | MQTT |
|----------------|------|------|
| Overhead | Alto | Bajo |
| Conexión | Nueva cada vez | Persistente |
| Bidireccional | No (cliente-servidor) | Sí (pub-sub) |
| Ideal para IoT | No | **Sí** |

### P5: ¿Qué es `millis()`?

- Función que devuelve los **milisegundos** desde que arrancó el ESP32
- Se desborda cada ~49.7 días (vuelve a 0)
- Es como un reloj interno del sistema

### P6: ¿Por qué `float` para el nivel?

- `float` permite decimales (ej: 30.5 cm)
- Más preciso que `int` (que solo tiene enteros)
- Ocupa 4 bytes en memoria

### P7: ¿Qué significa `const`?

- `const` = constante - el valor no puede cambiar
- El compilador protege contra modificaciones accidentales
- Buena práctica de programación

### P8: ¿Qué es `static`?

- Variables que mantienen su valor entre llamadas a funciones
- En este código no se usa, pero es importante conocerlo

### P9: ¿Por qué `unsigned long` para tiempos?

- `unsigned`: solo valores positivos
- `long`: 4 bytes (32 bits) en ESP32
- Rango: 0 a 4,294,967,295 ms (~49.7 días)
- Suficiente para `millis()`

### P10: ¿Cómo modificar el intervalo de lectura?

Cambia esta línea:
```cpp
#define INTERVALO_MS  900000UL  // 15 minutos
```

Por ejemplo, cada 5 minutos:
```cpp
#define INTERVALO_MS  300000UL  // 5 minutos = 5*60*1000
```

### P11: ¿Cómo agregar más sensores?

Podrías:
1. Definir otro array `query` con otra dirección
2. Llamar a `leerNivel()` con un parámetro de dirección
3. Publicar un JSON con más campos

### P12: ¿Cómo probar sin sensor físico?

Puedes simular respuestas modificando `leerNivel()`:
```cpp
float leerNivel() {
  return random(200, 500) / 10.0;  // Simula lecturas entre 20 y 50 cm
}
```

### P13: ¿Qué pasa si el broker MQTT está caído?

- `mqtt.publish()` devuelve `false`
- Se imprime "Error publicando"
- En el próximo ciclo de keepalive (1 min) intentará reconectar
- Si no puede, eventualmente reiniciará el ESP32

### P14: ¿Cómo se actualiza el firmware remotamente (OTA)?

Este código no incluye OTA (Over-The-Air updates), pero se puede agregar. Las opciones son:
- OTA por HTTP
- OTA por MQTT
- Plataformas como ArduinoOTA

### P15: ¿Por qué el certificado está en archivo separado?

- Es más grande que el código
- Si cambia el certificado, no se recompila el firmware
- Se almacena en LittleFS/SPIFFS del ESP32
- Solo se lee cuando se necesita

---

## 🎓 RESUMEN FINAL

### Lo que has aprendido con este código

1. **IoT básico**: conectar un sensor a Internet
2. **Comunicaciones seriales**: UART, RS485, Modbus
3. **Redes celulares**: GPRS, comandos AT
4. **Protocolo MQTT**: publicación, QoS, TLS
5. **Programación embebida**: manejo de tiempo con `millis()`
6. **Manejo de errores**: reconexión, reinicio
7. **JSON**: formato estándar de datos IoT
8. **Seguridad**: certificados TLS, autenticación

### Habilidades desarrolladas

- ✅ Leer e interpretar un datasheet (sensor Modbus)
- ✅ Escribir código modular en C++
- ✅ Pensar en sistemas robustos (manejo de fallos)
- ✅ Diseñar arquitectura IoT de 5 capas
- ✅ Depurar con Monitor Serie

### Próximos pasos sugeridos

1. **Agregar pantalla LCD** para ver el nivel localmente
2. **Implementar OTA** para actualizaciones remotas
3. **Crear un dashboard** web con Node-RED o Grafana
4. **Agregar batería + panel solar** para autonomía
5. **Implementar alertas** cuando el nivel sea muy bajo
6. **Crear más sensores** en paralelo (temperatura, presión, etc.)

---

## 📞 NOTAS IMPORTANTES

### Para los universitarios:

> **"En IoT, no se trata solo de hacer que las cosas funcionen, sino que sigan funcionando en condiciones adversas: sin luz, sin internet, con calor extremo, con interferencia."**

> **"Cada línea de código que maneja un error es código que diferencia un proyecto de universidad de un producto comercial."**

> **"Lean, prueben, rompan, arreglen. La mejor forma de aprender IoT es con las manos en el código y un sensor en la mesa."**

---

**Documento elaborado para el curso de IoT - CENGICANA Station**
**Versión 1.0 - Junio 2026**
