/*
 * ESP32 BLE Echo
 * ---------------
 * Anuncia un dispositivo BLE con el nombre "esp32BLE".
 * Al recibir un mensaje (escrito por un cliente BLE en la característica RX),
 * lo imprime por el Monitor Serie y lo devuelve ("echo") al cliente mediante
 * notificación por la característica TX.
 *
 * Usa el perfil "Nordic UART Service" (NUS), compatible con apps genéricas
 * como "Serial Bluetooth Terminal" (Android) o "nRF Connect".
 *
 * Placa: ESP32 (Arduino core para ESP32)
 */

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Nombre del dispositivo Bluetooth
#define DEVICE_NAME "esp32BLE"

// UUIDs del servicio Nordic UART (estándar, compatible con muchas apps BLE)
#define SERVICE_UUID           "6E400001-B5A3-F393-E9A0-E9E50E24DCA1"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E9A0-E9E50E24DCA1" // el cliente escribe aquí
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E9A0-E9E50E24DCA1" // el ESP32 notifica aquí

BLEServer *pServer = nullptr;
BLECharacteristic *pTxCharacteristic = nullptr;
bool deviceConnected = false;

// --- Callbacks de conexión/desconexión ---
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    deviceConnected = true;
    Serial.println("Cliente conectado.");
  }

  void onDisconnect(BLEServer *pServer) override {
    deviceConnected = false;
    Serial.println("Cliente desconectado. Reanudando advertising...");
    // Vuelve a anunciarse para permitir una nueva conexión
    delay(200);
    pServer->startAdvertising();
  }
};

// --- Callback al recibir datos en la característica RX ---
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    std::string value = pCharacteristic->getValue();

    if (value.length() > 0) {
      Serial.print("Recibido: ");
      Serial.println(value.c_str());

      // Echo: se devuelve el mismo mensaje al cliente por notificación
      if (deviceConnected && pTxCharacteristic != nullptr) {
        pTxCharacteristic->setValue((uint8_t *)value.c_str(), value.length());
        pTxCharacteristic->notify();
      }
    }
  }
};

void setup() {
  Serial.begin(115200);
  Serial.println("Iniciando BLE...");

  BLEDevice::init(DEVICE_NAME);

  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Característica TX: el ESP32 notifica mensajes al cliente
  pTxCharacteristic = pService->createCharacteristic(
      CHARACTERISTIC_UUID_TX,
      BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());

  // Característica RX: el cliente escribe mensajes al ESP32
  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
      CHARACTERISTIC_UUID_RX,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );
  pRxCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  // Inicia el advertising con el nombre del dispositivo
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();

  Serial.println("Dispositivo BLE '" DEVICE_NAME "' anunciándose. Esperando conexión...");
}

void loop() {
  // Toda la lógica ocurre en los callbacks (onConnect/onDisconnect/onWrite)
  delay(20);
}
