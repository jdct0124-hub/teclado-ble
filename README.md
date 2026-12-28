# Teclado Bluetooth y comunicación BLE con ESP32

Dos proyectos con Bluetooth Low Energy en ESP32.

| Carpeta | Qué hace |
|---|---|
| [`TecladoBLE`](TecladoBLE) | El ESP32 funciona como teclado Bluetooth para el computador o el celular, con una página web de configuración. Ver su [README](TecladoBLE/README.md). |
| [`Bluetooth`](Bluetooth) | Eco BLE: anuncia el dispositivo `esp32BLE`, recibe texto y lo devuelve. Punto de partida para cualquier comunicación BLE. |

## Eco BLE (`Bluetooth`)

Usa el **Nordic UART Service (NUS)**, el perfil estándar de "puerto serie por
Bluetooth", así que funciona con apps genéricas:

- **Serial Bluetooth Terminal** (Android)
- **nRF Connect** (Android / iOS)

| Característica | UUID | Dirección |
|---|---|---|
| Servicio | `6E400001-B5A3-F393-E9A0-E9E50E24DCA1` | — |
| RX | `6E400002-…` | El celular escribe aquí |
| TX | `6E400003-…` | El ESP32 responde por notificación |

Lo que llega se imprime también en el Monitor Serie (115200).

## Compilar

Placa ESP32 con el core oficial de Espressif; las librerías BLE vienen
incluidas.
