#include <OneWire.h>
#include <DallasTemperature.h>
#include "ArduPID.h"
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <EEPROM.h>
#include <WiFi.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <U8g2_for_Adafruit_GFX.h>

#define DEBUG false

#define TEMP_SERVICE_UUID "69154554-5d6f-4576-a443-5f9e99bf6df6"
#define TEMP_TARGET_UUID "056fd2d6-4aaa-4dfd-906f-c2b346e46bef"
#define TEMP_ACTUAL_UUID "5e4324d2-d4fc-4f58-aae2-2e58125257c2"
#define TEMP_HISTORY_UUID "775b30d1-c9c3-4a56-9ae6-25b6e52b345c"

#define EEPROM_SIZE 5
#define EEPROM_VALUE_IS_STORED 142

#define AUTH_PASSKEY_DEFAULT 424242
#define CONNECTION_TIMEOUT 60*1000

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET 1 


// display
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
U8G2_FOR_ADAFRUIT_GFX u8g2_for_adafruit_gfx;
int load_screen = 0;

// Data
union {
  float floatingpoint;
  char bytes[4];
} temp_target_union;
double tempTargetDefault = 25;
int history_index = 0;
float history[12];
unsigned long history_time[12];
bool isOverflow = false;
int s_readCount = 0;
int authPasskey = AUTH_PASSKEY_DEFAULT;
float old_temp = -100.0;

//PID
ArduPID myController;
double setpoint = 25;
double input;
double output;
double p = 0.15;
double i = 0.25;
double d = 0.05;
//DS18B20
const int oneWireBus = 2;
bool displayDetected = true;
float offset = 5.0;

//PWM
const int ledPin = 16;
const int freq = 5000;
const int resolution = 8;
const int ledChannel=0;

// Setup a oneWire and temperature sensor
OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

//Bluetooth
BLEServer *pServer;
BLEService *pService;
BLESecurity *pSecurity;
BLEAdvertising *pAdvertising;
BLECharacteristic *pCharacteristicTempTarget;
BLECharacteristic *pCharacteristicTempActual;
BLECharacteristic *pCharacteristicTempHistory;
bool is_stoped = false;

void setTempTarget(float temp)
{
   // Check if temperature setting is correct
   if(temp > 45.00f || temp <= 0.0f)
   {
#if DEBUG 
      Serial.println("Target temperature incorrect.");
#endif
      return;
   }

   storeTempTargetoFlash(temp);
   setpoint = temp;
   char floatString[20];
   sprintf(floatString,"%.2f",temp);
   pCharacteristicTempTarget->setValue(floatString);
   pCharacteristicTempTarget->notify();
}

void setTempActual(float temp)
{
   // Only update BLE value in case of a bigger difference
   if(abs(old_temp - temp) <= 0.1)
   { 
    return;
   }
   old_temp = temp;
  
   char floatString[20];
   sprintf(floatString,"%.2f",temp);
   pCharacteristicTempActual->setValue(floatString);
   pCharacteristicTempActual->notify();
}

void setTempHistory(float temp)
{
     // Only update BLE value in case of a bigger difference
     if( abs(history[history_index-1 %12] - temp) <= 0.1)
     {
      // No new value
      return;
     }
     unsigned long tmp_time = millis();
     
     history[history_index] = temp;
     history_time[history_index] = tmp_time;
     int history_index_tmp = history_index+1;
     if(history_index_tmp >= 12)
     {
      isOverflow = true;
     }
     history_index = history_index_tmp %12;

     char char_result[512];
     memset(char_result,'\0', 512);
     String result = String();
     result.concat("{\"temp\":[");
     int delay_counter = 0;
     for(int i=0;i<12;i++)
     {
       if(history[i] >= 0.0)
       {
         delay_counter++;
         char tmp_result[50];
         memset(tmp_result,'\0', sizeof(tmp_result));
         sprintf(tmp_result,"{\"t\":%d,\"c\":%.2f}",history_time[i],history[i]);
         result.concat(tmp_result);
    
         if(i >= 11)
          continue;
  
         if(history[i+1] >= 0.0)
         {
           result.concat(',');
         }
         
       }
     }
     result.concat("],");

     int start_index = history_index;
     if(isOverflow == false)
     {
      start_index = 0;
     }
     char tmp_result[50];
     memset(tmp_result,'\0', sizeof(tmp_result));
     sprintf(tmp_result,"\"start_index\": %d}",start_index);
     result.concat(tmp_result);
     
     result.toCharArray(char_result,512); 

     pCharacteristicTempHistory->setValue(char_result); 
     pCharacteristicTempHistory->notify();
     delay(delay_counter*50); // Waiting until data is send
}

class TargetTempCallbacks: public BLECharacteristicCallbacks {
  
    void onWrite(BLECharacteristic *pCharacteristic) 
    {
      String val = pCharacteristic->getValue();
      if (val.length() > 0) 
      {
#if DEBUG 
        Serial.println("Get temp value:"+val);
#endif
        setTempTarget(val.toFloat());
      }
    }
};

float loadTempTargetFromFlash()
{
   if(EEPROM_VALUE_IS_STORED == EEPROM.read(4))
   {
      for(int i=0;i<4;i++)
      {
        temp_target_union.bytes[i] = EEPROM.read(i);
      }
      return temp_target_union.floatingpoint;
   }
   
   temp_target_union.floatingpoint = tempTargetDefault;
   return temp_target_union.floatingpoint;
}

void storeTempTargetoFlash(float temp)
{
   if(temp == loadTempTargetFromFlash())
   {
#if DEBUG 
      Serial.println("Not storevalue into EEPROM because it is the same.");
#endif
      return;
   }
  
   temp_target_union.floatingpoint = temp;
  
   for(int i=0;i<4;i++)
    EEPROM.write(i,temp_target_union.bytes[i]);

   EEPROM.write(4,EEPROM_VALUE_IS_STORED);
   EEPROM.commit();
}

class MySecurityCallbacks : public BLESecurityCallbacks {

  void onAuthenticationComplete(esp_ble_auth_cmpl_t auth_cmpl) override {
#if DEBUG 
      if (auth_cmpl.success) {
          Serial.println("Authentication successful!");
      } else {
          Serial.println("Authentication failed.");
      }
#endif
  }
  
};

void updateDisplay(float actual_temp,float temp_target) {

  u8g2_for_adafruit_gfx.setFont(u8g2_font_helvR14_tf);
  display.clearDisplay();

  display.fillRect(0, 2, 60,40, INVERSE);

  // Actual temperature
  u8g2_for_adafruit_gfx.setFontMode(0);
  u8g2_for_adafruit_gfx.setForegroundColor(BLACK);  
  u8g2_for_adafruit_gfx.setBackgroundColor(WHITE);
  u8g2_for_adafruit_gfx.setCursor(10,20);
  u8g2_for_adafruit_gfx.println("Ist");
  u8g2_for_adafruit_gfx.setCursor(10,40);             
  u8g2_for_adafruit_gfx.println(actual_temp,1);

  // Target temperature
  u8g2_for_adafruit_gfx.setForegroundColor(WHITE);  
  u8g2_for_adafruit_gfx.setBackgroundColor(BLACK);
  u8g2_for_adafruit_gfx.setCursor(74,20);
  u8g2_for_adafruit_gfx.println("Soll");
  u8g2_for_adafruit_gfx.setCursor(74,40);             
  u8g2_for_adafruit_gfx.println(temp_target,1);

  // BLE Auth key
  if(is_stoped == false)
  {
    u8g2_for_adafruit_gfx.setCursor(0,60);
    u8g2_for_adafruit_gfx.println(authPasskey);
  }

  if(load_screen == 0)
  {
    display.fillRect(124, 60, 2,2, INVERSE);
  }
  if(load_screen == 1)
  {
    display.fillRect(126, 60, 2,2, INVERSE);
  }
  if(load_screen == 2)
  {
    display.fillRect(126, 62, 2,2, INVERSE); 
  }
  if(load_screen == 3)
  {
     display.fillRect(124, 62, 2,2, INVERSE);
    
  }
  load_screen++;
  load_screen = load_screen % 4;

  display.display();
}

void deactivateAdvertisingAfter(unsigned long stopAfter)
{
  if(millis() >=  stopAfter && is_stoped == false)
  {
#if DEBUG 
    Serial.println("Stop Advertising");
#endif
    BLEDevice::getAdvertising()->stop();
    is_stoped = true;
  }
}

float getTemperature(){
  sensors.requestTemperatures(); 
  float temperatureC = sensors.getTempCByIndex(0);
  temperatureC -= offset;
  return temperatureC;
}

void setPWM(float dutyCycl){
  Serial.println(dutyCycl);
  ledcWrite(ledPin,dutyCycl);
}

void setup_ble()
{
  BLEDevice::init("Sourdough");
  BLEDevice::setMTU(517);
  //Security settings
  pSecurity = new BLESecurity();
  authPasskey = random(100000,999999);
  pSecurity->setPassKey(true, authPasskey);
  pSecurity->setAuthenticationMode(true, true, true); 
  BLEDevice::setSecurityCallbacks(new MySecurityCallbacks());
  
  pServer = BLEDevice::createServer();
  pServer->advertiseOnDisconnect(true);
  pService = pServer->createService(TEMP_SERVICE_UUID);
  pSecurity->setCapability(ESP_IO_CAP_OUT);

  pCharacteristicTempActual = pService->createCharacteristic(
                                         TEMP_ACTUAL_UUID,
                                         BLECharacteristic::PROPERTY_READ|
                                         BLECharacteristic::PROPERTY_NOTIFY |
                                         BLECharacteristic::PROPERTY_INDICATE |
                                         BLECharacteristic::PROPERTY_READ_AUTHEN 
                                         );
                                         
   pCharacteristicTempActual->setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM);
   pCharacteristicTempHistory = pService->createCharacteristic(
                                         TEMP_HISTORY_UUID,
                                         BLECharacteristic::PROPERTY_READ|
                                         BLECharacteristic::PROPERTY_NOTIFY |
                                         BLECharacteristic::PROPERTY_INDICATE |
                                         BLECharacteristic::PROPERTY_READ_AUTHEN 
                                         );
   pCharacteristicTempHistory->setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM);
   pCharacteristicTempTarget = pService->createCharacteristic(
                                         TEMP_TARGET_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_WRITE |
                                         BLECharacteristic::PROPERTY_NOTIFY |
                                         BLECharacteristic::PROPERTY_INDICATE |
                                         BLECharacteristic::PROPERTY_READ_AUTHEN |
                                         BLECharacteristic::PROPERTY_WRITE_AUTHEN 
                                        );
   pCharacteristicTempTarget->setAccessPermissions(ESP_GATT_PERM_READ_ENC_MITM |ESP_GATT_PERM_WRITE_ENC_MITM);
   pCharacteristicTempTarget->setCallbacks(new TargetTempCallbacks());

   pService->start();
   pAdvertising = BLEDevice::getAdvertising();
   pAdvertising->addServiceUUID(TEMP_SERVICE_UUID);
   pAdvertising->setScanResponse(true);
   pAdvertising->setMinPreferred(0x06);
   pAdvertising->setMinPreferred(0x12);
   BLEDevice::startAdvertising();
}

void setup() {
  Serial.begin(115200);
  while(!Serial);
  sensors.begin();

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println("SSD1306 allocation failed");
    displayDetected = false;
  }

  if(displayDetected)
  {
    u8g2_for_adafruit_gfx.begin(display);  
    display.display();
  }

  WiFi.mode( WIFI_MODE_NULL );
  EEPROM.begin(EEPROM_SIZE);
  
  ledcAttachChannel(ledPin, freq, resolution,ledChannel);

  myController.begin(&input, &output, &setpoint, p, i, d);
  myController.setOutputLimits(0, 255);

  setup_ble();

  float tempTarget = loadTempTargetFromFlash();
  setTempTarget(tempTarget);
  Serial.println(authPasskey);
}

void loop() {
  deactivateAdvertisingAfter(CONNECTION_TIMEOUT);
  
  // Set PWM with temperature as input
  input = getTemperature();
  myController.compute(); // calculate the output
  setPWM(output); // Set the outpu as PWM
 
  if(displayDetected)
    updateDisplay(input,setpoint);
  
  setTempActual(input);
  setTempHistory(input);

#if DEBUG 
  Serial.print(input);
  Serial.println("ºC");
  Serial.println(output);
#endif

  for(int i=0;i<10;i++)
   {
    delay(10);
   }
}

