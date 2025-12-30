#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-abcd-1234-abcd-1234567890ab"

class MyCallbacks : public BLECharacteristicCallbacks
{
  void onWrite(BLECharacteristic *pCharacteristic)
  {
    String value = pCharacteristic->getValue();
    if (value.length() > 0)
    {
      Serial.print("Recieved over BLE: ");
      for (int i=0;i<value.length();i++)
      {
        Serial.print(value[i]);
      }
      Serial.println();
    }
  }
};

void setup()
{
  Serial.begin(115200);
  Serial.println("Start up maad bidappa...");

  BLEDevice::init("Definitely-not-a-virus");
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_WRITE
  );

  pCharacteristic->setValue("Cheen Tapak Dum Dum");
  pCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->start();
  Serial.println("Advertising start ho gaya...");
}

void loop()
{
  //hello darkness my old friend...
}