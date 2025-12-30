#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <vector>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

#define BUTTON_SCAN 0
#define BUTTON_SELECT 2

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

struct BLEDeviceInfo 
{
  String name;
  String address;
  int rssi;
};

std::vector<BLEDeviceInfo> devices;

BLEScan* pBLEScan;
bool scanning = false;
bool tracking = false;
int selectedIndex = 0;
String trackedAddress = "";

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks 
{
  void onResult(BLEAdvertisedDevice advertisedDevice) 
  {
    BLEDeviceInfo info;
    info.name = advertisedDevice.getName().c_str();
    if (info.name.length() == 0) info.name = "Unknown";
    info.address = advertisedDevice.getAddress().toString().c_str();
    info.rssi = advertisedDevice.getRSSI();

    devices.push_back(info);
  }
};

void drawDeviceList() 
{
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.setTextColor(SSD1306_WHITE);

  display.println("Select Device:");
  for (int i = 0; i < devices.size() && i < 4; i++) 
  {
    if (i == selectedIndex) display.print("> ");
    else display.print("  ");
    display.println(devices[i].name);
  }
  display.display();
}

void drawTrackingScreen(String name, String addr, int rssi) 
{
  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.println("Tracking:");
  display.println(name);
  display.println(addr);
  if (rssi == -999) 
  {
    display.println("Device not found");
  } 
  else 
  {
    display.print("RSSI: ");
    display.print(rssi);
    display.println(" dBm");
  }
  display.display();
}

void setup() 
{
  Serial.begin(115200);
  pinMode(BUTTON_SCAN, INPUT_PULLUP);
  pinMode(BUTTON_SELECT, INPUT_PULLUP);

  pinMode(3, OUTPUT); 
  digitalWrite(3, LOW);
  delay(100);  

  pinMode(14, OUTPUT);   
  digitalWrite(14, HIGH);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) 
  {
    Serial.println(F("OLED init failed"));
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("BLE Proximity Tracker");
  display.println("Press Scan Button");
  display.display();

  BLEDevice::init("");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks(), false);
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
}

void loop() 
{
  static unsigned long lastDebounce = 0;

  if (!scanning && !tracking && digitalRead(BUTTON_SCAN) == LOW && millis() - lastDebounce > 300) 
  {
    lastDebounce = millis();
    devices.clear();
    selectedIndex = 0;
    scanning = true;

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Scanning...");
    display.display();

    BLEScanResults* results = pBLEScan->start(5, false);
    pBLEScan->clearResults();
    scanning = false;

    if (devices.size() == 0) 
    {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("No devices found");
      display.display();
      delay(2000);
    } 
    else 
    {
      drawDeviceList();
    }
  }

  if (!scanning && !tracking && devices.size() > 0 && digitalRead(BUTTON_SELECT) == LOW && millis() - lastDebounce > 300) 
  {
    lastDebounce = millis();
    selectedIndex++;
    if (selectedIndex >= devices.size()) selectedIndex = 0;
    drawDeviceList();
  }

  if (!scanning && !tracking && digitalRead(BUTTON_SCAN) == LOW && millis() - lastDebounce > 300 && devices.size() > 0) 
  {
    lastDebounce = millis();
    trackedAddress = devices[selectedIndex].address;
    tracking = true;
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Tracking...");
    display.display();
  }

  if (tracking) 
  {
    BLEScanResults* results = pBLEScan->start(3, false);
    int rssi = -999;
    for (int i = 0; i < results->getCount(); i++) 
    {
      BLEAdvertisedDevice dev = results->getDevice(i);
      if (String(dev.getAddress().toString()) == trackedAddress) 
      {
        rssi = dev.getRSSI();
        break;
      }
    }

    drawTrackingScreen(devices[selectedIndex].name, trackedAddress, rssi);
    pBLEScan->clearResults();
    delay(1000);
  }
}
