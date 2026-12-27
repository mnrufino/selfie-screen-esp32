// Disparo por Bluetooth: a placa aparece no Android como um controle de midia
// e aperta "volume +", que tira a foto na maioria dos apps de camera.
#pragma once
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

class Disparo {
  NimBLEServer *_srv = nullptr;
  NimBLECharacteristic *_in = nullptr;

 public:
  void begin(const char *nome) {
    static uint8_t mapa[] = {
        0x05, 0x0C,  // Usage Page (Consumer)
        0x09, 0x01,  // Usage (Consumer Control)
        0xA1, 0x01,  // Collection (Application)
        0x85, 0x01,  //   Report ID 1
        0x15, 0x00, 0x25, 0x01,
        0x75, 0x01, 0x95, 0x02,
        0x09, 0xE9,  //   Volume +
        0x09, 0xEA,  //   Volume -
        0x81, 0x02,  //   Input (Data, Var, Abs)
        0x95, 0x06,
        0x81, 0x03,  //   Preenchimento
        0xC0};
    NimBLEDevice::init(nome);
    NimBLEDevice::setSecurityAuth(true, false, true);
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
    _srv = NimBLEDevice::createServer();
    _srv->advertiseOnDisconnect(true);
    auto *hid = new NimBLEHIDDevice(_srv);
    hid->setManufacturer("Selfie Screen");
    hid->setPnp(0x02, 0xE502, 0xA111, 0x0100);
    hid->setHidInfo(0x00, 0x02);
    hid->setReportMap(mapa, sizeof(mapa));
    _in = hid->getInputReport(1);
    hid->setBatteryLevel(100);
    _srv->start();
    auto *adv = NimBLEDevice::getAdvertising();
    adv->setAppearance(0x0180);  // controle remoto generico
    adv->addServiceUUID(hid->getHidService()->getUUID());
    adv->enableScanResponse(true);
    adv->setName(nome);
    adv->start();
  }

  bool conectado() { return _srv && _srv->getConnectedCount() > 0; }

  bool foto() {
    if (!conectado()) return false;
    uint8_t v = 0x01;
    _in->setValue(&v, 1);
    bool ok = _in->notify();
    delay(60);
    v = 0x00;  // sempre solta a tecla
    _in->setValue(&v, 1);
    return _in->notify() && ok;
  }
};
