# Teclado BLE con página web (ESP32)

El ESP32 funciona como **teclado y mouse Bluetooth** y a la vez crea una **red WiFi con portal cautivo**: al conectar el celular a la red, se abre automáticamente la página con el teclado visual, el touchpad y los controles de diapositivas.

## Cómo se usa

1. Alimenta el ESP32 (USB o batería).
2. En tu PC / tablet / TV: empareja el Bluetooth **"Teclado ESP32"**.
3. En tu celular: conéctate a la red WiFi **"Teclado-BLE"** (clave: `teclado123`).
4. El celular mostrará "Iniciar sesión en la red" y abrirá la página automáticamente.
   Si no se abre sola, entra a `http://192.168.4.1`.
5. Todo lo que escribas o toques en la página se envía al dispositivo Bluetooth.

## Pestañas de la página

- **⌨ Teclado** — teclado visual completo (letras, números, F1–F12, flechas, Ctrl/Alt/Shift para combinaciones como Ctrl+C) y un campo de *escritura rápida* que usa el teclado nativo del celular.
- **🖱 Touchpad** — desliza el dedo para mover el cursor, toca para hacer clic, botones de clic izquierdo/derecho y barra lateral de scroll.
- **📽 Diapositivas** — iniciar (F5), siguiente/anterior, pantalla en negro, salir, volumen y play/pausa.
- **⚡ Scripts** — automatización de teclas con lenguaje tipo DuckyScript (`STRING`, `DELAY`, `ENTER`, `GUI r`, `CTRL c`, `REPEAT`…). Útil para macros, demos y tareas repetitivas. **Uso responsable: solo en equipos propios o con autorización.**

## Versión 2: página local por cable USB (sin WiFi)

Además de la página WiFi, existe `../TecladoSerial.html`: una página que se abre
directamente en **Chrome o Edge** en el PC y se conecta al **puerto COM** del ESP32
por USB (Web Serial). Todos los comandos — teclado, touchpad y diapositivas —
viajan por el cable y el ESP32 los reenvía por Bluetooth al dispositivo.

1. Conecta el ESP32 por USB al PC.
2. Abre `TecladoSerial.html` con doble clic (Chrome o Edge; Firefox no soporta Web Serial).
3. Pulsa **«Conectar COM»** y elige el puerto del ESP32 (ej. COM9).
4. Listo: los dos puntos de estado (COM y Bluetooth) se ponen verdes.

Nota: el puerto COM solo admite un programa a la vez — cierra el Monitor Serie
del IDE antes de conectar la página (y desconecta la página antes de reflashear).
Las dos vías (WiFi y serial) funcionan al mismo tiempo.

## Compilación (Arduino IDE)

1. Instala el soporte de placas **esp32** (Espressif) desde el Gestor de placas.
2. Instala las librerías:
   - **ESP32-BLE-Combo**: descarga el ZIP de <https://github.com/blackketter/ESP32-BLE-Combo> y usa *Programa → Incluir librería → Añadir librería .ZIP*.
   - **WebSockets** (de Markus Sattler): desde el Gestor de librerías.
3. Selecciona la placa **ESP32 Dev Module**.
4. En *Herramientas → Partition Scheme* elige **Huge APP (3MB No OTA/1MB SPIFFS)** — necesario porque BLE + WiFi juntos ocupan mucho espacio.
5. Compila y sube.

## Configuración

Al inicio de `TecladoBLE.ino` puedes cambiar:

| Constante | Valor por defecto | Descripción |
|---|---|---|
| `NOMBRE_BLE` | `Teclado ESP32` | Nombre Bluetooth que ve el dispositivo |
| `AP_SSID` | `Teclado-BLE` | Nombre de la red WiFi |
| `AP_PASSWORD` | `teclado123` | Clave WiFi (mínimo 8 caracteres, `""` = abierta) |

## Notas

- El indicador **Bluetooth** en la página se pone verde cuando el ESP32 está emparejado con el dispositivo.
- Las teclas se envían con distribución de teclado **US** (limitación de la librería BLE); en un equipo configurado en español algunos símbolos pueden variar y la **ñ** no está disponible.
- Si el portal no se abre automáticamente en iPhone, abre Safari y entra a cualquier página http.
