/*
 * TecladoBLE - Teclado Bluetooth con pagina web integrada
 * ========================================================
 * El ESP32 se comporta como teclado + mouse Bluetooth (BLE HID)
 * y a la vez crea un punto de acceso WiFi con portal cautivo.
 * Al conectarse al WiFi, el celular abre automaticamente la
 * pagina del teclado (teclado visual, touchpad y diapositivas).
 *
 * Placa:      ESP32 Dev Module
 * Particion:  "Huge APP (3MB No OTA/1MB SPIFFS)" (Tools > Partition Scheme)
 *
 * Librerias necesarias (ver README.md):
 *   - ESP32-BLE-Combo   https://github.com/blackketter/ESP32-BLE-Combo
 *   - WebSockets (Markus Sattler) - desde el Gestor de Librerias
 */

#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <BleCombo.h>
#include <esp_bt.h>
#include "pagina_web.h"

// ---------- Configuracion ----------
const char* NOMBRE_BLE   = "Teclado ESP32";
const char* AP_SSID      = "Teclado-BLE";
const char* AP_PASSWORD  = "teclado123";   // minimo 8 caracteres ("" = red abierta)
const byte  PUERTO_DNS   = 53;
const int   PUERTO_WS    = 81;
const unsigned long INTERVALO_ESTADO_MS = 1000;

const IPAddress IP_AP(192, 168, 4, 1);
const IPAddress MASCARA(255, 255, 255, 0);

DNSServer        servidorDNS;
WebServer        servidorWeb(80);
WebSocketsServer webSocket(PUERTO_WS);

bool          estadoBleAnterior = false;
unsigned long ultimoEstado      = 0;
String        bufferSerie       = "";
SemaphoreHandle_t candadoTeclas = NULL;  // evita comandos simultaneos WiFi/serie

// ---------- Mapeo de teclas especiales ----------
uint8_t teclaEspecial(const String& nombre) {
  if (nombre == "ENTER")     return KEY_RETURN;
  if (nombre == "BACKSPACE") return KEY_BACKSPACE;
  if (nombre == "TAB")       return KEY_TAB;
  if (nombre == "ESC")       return KEY_ESC;
  if (nombre == "SPACE")     return ' ';
  if (nombre == "DELETE")    return KEY_DELETE;
  if (nombre == "INSERT")    return KEY_INSERT;
  if (nombre == "HOME")      return KEY_HOME;
  if (nombre == "END")       return KEY_END;
  if (nombre == "PGUP")      return KEY_PAGE_UP;
  if (nombre == "PGDN")      return KEY_PAGE_DOWN;
  if (nombre == "UP")        return KEY_UP_ARROW;
  if (nombre == "DOWN")      return KEY_DOWN_ARROW;
  if (nombre == "LEFT")      return KEY_LEFT_ARROW;
  if (nombre == "RIGHT")     return KEY_RIGHT_ARROW;
  if (nombre == "CAPS")      return KEY_CAPS_LOCK;
  if (nombre == "WIN")       return KEY_LEFT_GUI;
  if (nombre == "F1")  return KEY_F1;
  if (nombre == "F2")  return KEY_F2;
  if (nombre == "F3")  return KEY_F3;
  if (nombre == "F4")  return KEY_F4;
  if (nombre == "F5")  return KEY_F5;
  if (nombre == "F6")  return KEY_F6;
  if (nombre == "F7")  return KEY_F7;
  if (nombre == "F8")  return KEY_F8;
  if (nombre == "F9")  return KEY_F9;
  if (nombre == "F10") return KEY_F10;
  if (nombre == "F11") return KEY_F11;
  if (nombre == "F12") return KEY_F12;
  return 0;
}

uint8_t teclaModificadora(const String& nombre) {
  if (nombre == "CTRL")  return KEY_LEFT_CTRL;
  if (nombre == "SHIFT") return KEY_LEFT_SHIFT;
  if (nombre == "ALT")   return KEY_LEFT_ALT;
  if (nombre == "WIN")   return KEY_LEFT_GUI;
  return 0;
}

bool enviarTeclaMedia(const String& nombre) {
  if (nombre == "VOL_UP")   { Keyboard.write(KEY_MEDIA_VOLUME_UP);   return true; }
  if (nombre == "VOL_DOWN") { Keyboard.write(KEY_MEDIA_VOLUME_DOWN); return true; }
  if (nombre == "MUTE")     { Keyboard.write(KEY_MEDIA_MUTE);        return true; }
  if (nombre == "PLAY")     { Keyboard.write(KEY_MEDIA_PLAY_PAUSE);  return true; }
  return false;
}

// ---------- Acciones ----------
void escribirTexto(const String& texto) {
  if (Keyboard.isConnected()) Keyboard.print(texto);
}

void pulsarTecla(const String& nombre) {
  if (!Keyboard.isConnected()) return;
  if (enviarTeclaMedia(nombre)) return;
  uint8_t tecla = teclaEspecial(nombre);
  if (tecla != 0) Keyboard.write(tecla);
}

// Formato: "CTRL+SHIFT:c"  (modificadores separados por '+', luego ':' y la tecla)
void enviarCombinacion(const String& datos) {
  if (!Keyboard.isConnected()) return;
  int sep = datos.indexOf(':');
  if (sep < 0) return;
  String mods  = datos.substring(0, sep);
  String tecla = datos.substring(sep + 1);

  int inicio = 0;
  while (inicio < (int)mods.length()) {
    int fin = mods.indexOf('+', inicio);
    if (fin < 0) fin = mods.length();
    uint8_t mod = teclaModificadora(mods.substring(inicio, fin));
    if (mod != 0) Keyboard.press(mod);
    inicio = fin + 1;
  }

  uint8_t especial = teclaEspecial(tecla);
  if (especial != 0)            Keyboard.press(especial);
  else if (tecla.length() == 1) Keyboard.press(tecla[0]);

  delay(10);
  Keyboard.releaseAll();
}

// Formato: "dx:dy"  (la conexion BLE la gestiona el objeto Keyboard)
void moverMouse(const String& datos) {
  if (!Keyboard.isConnected()) return;
  int sep = datos.indexOf(':');
  if (sep < 0) return;
  int dx = datos.substring(0, sep).toInt();
  int dy = datos.substring(sep + 1).toInt();
  Mouse.move(dx, dy);
}

void clickMouse(const String& boton) {
  if (!Keyboard.isConnected()) return;
  if (boton == "l")      Mouse.click(MOUSE_LEFT);
  else if (boton == "r") Mouse.click(MOUSE_RIGHT);
  else if (boton == "m") Mouse.click(MOUSE_MIDDLE);
}

void desplazarRueda(const String& datos) {
  if (!Keyboard.isConnected()) return;
  Mouse.move(0, 0, datos.toInt());
}

// Mantener/soltar boton (para arrastrar con doble toque en el touchpad)
void presionarBotonMouse(const String& boton) {
  if (!Keyboard.isConnected()) return;
  Mouse.press(boton == "r" ? MOUSE_RIGHT : MOUSE_LEFT);
}

void soltarBotonMouse(const String& boton) {
  if (!Keyboard.isConnected()) return;
  Mouse.release(boton == "r" ? MOUSE_RIGHT : MOUSE_LEFT);
}

// ---------- Comandos (llegan por WebSocket o por el puerto serie) ----------
void procesarMensaje(const String& mensaje) {
  int sep = mensaje.indexOf(':');
  if (sep < 0) return;
  String tipo  = mensaje.substring(0, sep);
  String datos = mensaje.substring(sep + 1);

  xSemaphoreTake(candadoTeclas, portMAX_DELAY);
  if (tipo == "t")        escribirTexto(datos);      // texto literal
  else if (tipo == "k")   pulsarTecla(datos);        // tecla especial
  else if (tipo == "c")   enviarCombinacion(datos);  // combinacion (CTRL+..:x)
  else if (tipo == "m")   moverMouse(datos);         // mover mouse dx:dy
  else if (tipo == "clk") clickMouse(datos);         // click l/r/m
  else if (tipo == "s")   desplazarRueda(datos);     // scroll
  else if (tipo == "mp")  presionarBotonMouse(datos); // mantener boton
  else if (tipo == "mr")  soltarBotonMouse(datos);    // soltar boton
  xSemaphoreGive(candadoTeclas);
}

// Lee comandos linea por linea desde el puerto serie (pagina TecladoSerial.html)
// OJO: sin trim() — los espacios del texto son parte del comando ("t: ").
void atenderPuertoSerie() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      if (bufferSerie.length() > 0) procesarMensaje(bufferSerie);
      bufferSerie = "";
    } else if (c != '\r' && bufferSerie.length() < 300) {
      bufferSerie += c;
    }
  }
}

void eventoWebSocket(uint8_t cliente, WStype_t tipo, uint8_t* carga, size_t longitud) {
  switch (tipo) {
    case WStype_CONNECTED: {
      String estado = Keyboard.isConnected() ? "ble:1" : "ble:0";
      webSocket.sendTXT(cliente, estado);
      break;
    }
    case WStype_TEXT:
      procesarMensaje(String((char*)carga));
      break;
    default:
      break;
  }
}

// ---------- Servidor web / portal cautivo ----------
void paginaPrincipal() {
  servidorWeb.send_P(200, "text/html", PAGINA_HTML);
}

// Cualquier otra URL (incluidas las pruebas de conectividad de
// Android/iOS/Windows) redirige a la pagina: eso dispara el aviso
// "Iniciar sesion en la red" que abre el teclado automaticamente.
void redirigirAlPortal() {
  servidorWeb.sendHeader("Location", String("http://") + IP_AP.toString() + "/", true);
  servidorWeb.send(302, "text/plain", "");
}

void configurarServidorWeb() {
  servidorWeb.on("/", paginaPrincipal);
  servidorWeb.onNotFound(redirigirAlPortal);
  servidorWeb.begin();
}

// ---------- Tarea de red (nucleo 1) ----------
// Reparto de nucleos del ESP32:
//   Nucleo 0: pilas de radio (WiFi y Bluetooth, las coloca ahi el sistema)
//   Nucleo 1: esta tarea, dedicada a servir la pagina sin interrupciones
void tareaRed(void* parametro) {
  for (;;) {
    servidorDNS.processNextRequest();
    servidorWeb.handleClient();
    webSocket.loop();

    // Avisar a las paginas (WiFi y serie) cuando cambia la conexion Bluetooth
    if (millis() - ultimoEstado >= INTERVALO_ESTADO_MS) {
      ultimoEstado = millis();
      bool conectado = Keyboard.isConnected();
      if (conectado != estadoBleAnterior) {
        estadoBleAnterior = conectado;
        String estado = conectado ? "ble:1" : "ble:0";
        webSocket.broadcastTXT(estado);
        Serial.println(estado);
      }
    }
    vTaskDelay(1);  // ceder CPU al resto del sistema
  }
}

// ---------- Programa principal ----------
void setup() {
  Serial.begin(115200);
  Serial.printf("\nMotivo del ultimo reinicio: %d\n", (int)esp_reset_reason());

  candadoTeclas = xSemaphoreCreateMutex();

  // Solo se usa BLE: liberar la RAM del Bluetooth clasico (~30 KB)
  esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);

  Keyboard.deviceName = NOMBRE_BLE;
  Keyboard.begin();
  Mouse.begin();

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IP_AP, IP_AP, MASCARA);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  // Menos potencia de transmision = menos picos de corriente (evita
  // brownout cuando WiFi y BLE transmiten a la vez) y alcance de sobra
  // para un teclado en la misma habitacion.
  WiFi.setTxPower(WIFI_POWER_11dBm);

  servidorDNS.start(PUERTO_DNS, "*", IP_AP);  // portal cautivo: todo dominio -> ESP32
  configurarServidorWeb();

  webSocket.begin();
  webSocket.onEvent(eventoWebSocket);

  xTaskCreatePinnedToCore(tareaRed, "red", 8192, NULL, 3, NULL, 1);

  Serial.println("Listo.");
  Serial.printf("Red WiFi: %s  Clave: %s\n", AP_SSID, AP_PASSWORD);
  Serial.printf("Pagina:   http://%s/\n", IP_AP.toString().c_str());
  Serial.printf("RAM libre: %u bytes\n", (unsigned)ESP.getFreeHeap());
}

void loop() {
  // Comandos entrantes por USB (pagina TecladoSerial.html)
  atenderPuertoSerie();

  // Diagnostico: RAM libre cada 30 s (la red corre en tareaRed, nucleo 1)
  static unsigned long ultimoInforme = 0;
  if (millis() - ultimoInforme >= 30000) {
    ultimoInforme = millis();
    Serial.printf("info: RAM libre %u, BLE %s\n", (unsigned)ESP.getFreeHeap(),
                  Keyboard.isConnected() ? "conectado" : "---");
  }
  vTaskDelay(pdMS_TO_TICKS(5));
}
