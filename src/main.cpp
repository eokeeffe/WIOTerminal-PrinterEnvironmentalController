#include <Arduino.h>
#include <TFT_eSPI.h> // Library for Wio Terminal Screen
#include <Wire.h>
#include <PMS.h>
#include <Adafruit_SGP30.h>
#include <Bme280.h>
#include <FlashStorage_SAMD.h>
#include "Free_Fonts.h" // Include the header file attached to this sketch
#include "millisDelay.h"

#define BASELINE_SAVE_INTERVAL_MS (10UL * 60UL * 1000UL) // 10 minutes
#define FLASH_MAGIC 0x53475030UL // 'SGP0'

// ----- Flash storage structure -----
struct FlashData {
  uint32_t magic;
  uint16_t baseline_eCO2;
  uint16_t baseline_TVOC;
  uint8_t manualRH;
  uint8_t flags; // bit0: humidityModeManual
};
FlashStorage(flashdata, FlashData);
// -----------------------------------

// Particulate Matter Sensor
PMS pms(Serial1);
PMS::DATA data;

// VOC sensor
Adafruit_SGP30 sgp;
// temperatue and humidity sensor
Bme280TwoWire bme;

// icon header files
#include "heater_icon.h"
#include "filter_icon.h"
#include "icon_humidity.h"
#include "icon_temperature.h"
#include "light_icon.h"
#include "toxic_icons.h"


// Use hardware SPI
TFT_eSPI tft = TFT_eSPI();

String output;

unsigned long update_time = 5000;
unsigned long update_time2 = 10000;
millisDelay sensor_updater; // the delay object
millisDelay sensor_updater2; // the delay object

bool buttonA = false, 
     buttonB = false, 
     buttonC = false;

char upper_button_row = 30;
char keyA_location = 0;
char keyB_location = 80;
char keyC_location = 160;

// Pin Mappings for relays
char relay_fan = BCM13;
char relay_light = BCM19;
char relay_heater = BCM26;

bool fan_override = false;
bool updated = false;
String temperature="00.00";
float temperature_float=0.00;
String humidity="00.00";
float humidity_float=0.00;

char led_counter = 0;

char pm1[3],pm25[3],pm10[3];

// VOC base estimation
char voc[5];
uint16_t TVOC=0;
uint16_t TVOC_base=0, eCO2_base=0;
uint8_t baseline_counter=0;
uint8_t baseline_set = 2;

uint32_t getAbsoluteHumidity(float temperature, float humidity) {
  /* return absolute humidity [mg/m^3] with approximation formula
  * @param temperature [°C]
  * @param humidity [%RH]
  */
    // approximation formula from Sensirion SGP30 Driver Integration chapter 3.15
    const float absoluteHumidity = 216.7f * ((humidity / 100.0f) * 6.112f * exp((17.62f * temperature) / (243.12f + temperature)) / (273.15f + temperature)); // [g/m^3]
    const uint32_t absoluteHumidityScaled = static_cast<uint32_t>(1000.0f * absoluteHumidity); // [mg/m^3]
    return absoluteHumidityScaled;
}

void buttonC_handler() {
  /**C button handler, handles the manual turning on of the air filtration system.
   * 
   */
  buttonC = not(buttonC);
  //tft.fillRect(160, 0, 95, 30, TFT_BLACK);

  if(buttonC){
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyA_location, upper_button_row, filter_on_bits, filter_on_width, filter_on_height, TFT_GREEN);
    digitalWrite(relay_fan, LOW);
    fan_override = true;
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyA_location, upper_button_row, filter_on_bits, filter_on_width, filter_on_height, TFT_WHITE);
    digitalWrite(relay_fan, HIGH);
    fan_override = false;
  }
}

void buttonB_handler() {
  /**
   * B Button handler, mapped to the light relay. 
   */
  buttonB = not(buttonB);
  //tft.fillRect(160, 0, 95, 30, TFT_BLACK);

  if(buttonB){
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyB_location, upper_button_row, light_icon_bits, light_icon_width, light_icon_height, TFT_YELLOW);
    digitalWrite(relay_light, LOW);
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyB_location, upper_button_row, light_icon_bits, light_icon_width, light_icon_height, TFT_WHITE);
    digitalWrite(relay_light, HIGH);
  }
}

void buttonA_handler() {
  /**
   * A Button handler, mapped t the relay heater. Not connected right now, but will be used to turn on a heater in the future. 
   */
  buttonA = not(buttonA);
  //tft.fillRect(160, 0, 95, 30, TFT_BLACK);

  if(buttonA){
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyC_location, upper_button_row, heater_icon_bits, heater_icon_width, heater_icon_height, TFT_RED);
    digitalWrite(relay_heater, LOW);
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyC_location, upper_button_row, heater_icon_bits, heater_icon_width, heater_icon_height, TFT_WHITE);
    digitalWrite(relay_heater, HIGH);
  }
}

void read_pms(){
  /**
   * Read the plantower 5003 particulate matter sensor and update the screen with the latest values.
   * The sensor is connected to the Serial1 port of the Wio Terminal, pin 8 and 10
   * 
   * System is 5V tolerant. Use 5V and GND on Wio
   */
  if (pms.read(data)) {
    snprintf(pm1 , sizeof(pm1), "%02d", data.PM_AE_UG_1_0);
    snprintf(pm25 , sizeof(pm25), "%02d", data.PM_AE_UG_2_5);
    snprintf(pm10 , sizeof(pm10), "%02d", data.PM_AE_UG_10_0);

    Serial.print("PM 1.0: ");Serial.println(pm1);
    Serial.print("PM 2.5: ");Serial.println(pm25);
    Serial.print("PM 10.0: ");Serial.println(pm10);
  }
}

void read_voc(){
  if (!sgp.IAQmeasure()) {
    Serial.println("Measurement failed");
    //return;
  }
  Serial.print("TVOC "); Serial.print(sgp.TVOC); Serial.print(" ppb\t");
  Serial.print("eCO2 "); Serial.print(sgp.eCO2); Serial.println(" ppm");

  TVOC = sgp.TVOC;
  snprintf(voc , sizeof(voc), "%04d", TVOC);

  if (!sgp.IAQmeasureRaw()) {
    Serial.println("Raw Measurement failed");
    //return;
  }
  Serial.print("Raw H2 "); Serial.print(sgp.rawH2); Serial.print(" \t");
  Serial.print("Raw Ethanol "); Serial.print(sgp.rawEthanol); Serial.println("");
}

void setup_sgp30_bme280(){
  temperature = String(bme.getTemperature());
  humidity = String(bme.getHumidity());
  uint32_t absoluteHumidity = getAbsoluteHumidity(bme.getTemperature(), bme.getHumidity());
  sgp.setHumidity(absoluteHumidity);
}

void read_bme280(){
  temperature_float = bme.getTemperature();
  humidity_float = bme.getHumidity();
  temperature = String(temperature_float, 2);
  humidity = String(humidity_float, 2);

  Serial.print(temperature_float);Serial.print("°C | ");Serial.print(humidity_float);Serial.println("%");
  Serial.print(temperature);Serial.print("°C | ");Serial.print(humidity);Serial.println("%");
}

void create_baseline(){
  uint16_t TVOC_temp=0, eCO2_temp=0;
  
  if (! sgp.getIAQBaseline(&eCO2_temp, &TVOC_temp)) {
    Serial.println("Failed to get baseline readings");
    return;
  }
  Serial.print("****Baseline values: eCO2: 0x"); Serial.print(eCO2_temp, HEX);
  Serial.print(" & TVOC: 0x"); Serial.println(TVOC_temp, HEX);

  // cumulative average of the TVOC and eC02
  TVOC_base = (TVOC_temp+(baseline_counter*TVOC_base)) / (baseline_counter+1);
  eCO2_base = (eCO2_temp+(baseline_counter*eCO2_base)) / (baseline_counter+1);

  baseline_counter++;
  return;
}

void check_i2c_addresses(TwoWire *theWire){
  byte error, address;
  int nDevices;

  Serial.println("Scanning...");

  nDevices = 0;
  for(address = 1; address < 127; address++ )
  {
    // The i2c_scanner uses the return value of
    // the Write.endTransmisstion to see if
    // a device did acknowledge to the address.
    theWire->beginTransmission(address);
    error = theWire->endTransmission();

    if (error == 0)
    {
      Serial.print("I2C device found at address 0x");
      if (address<16){Serial.print("0");}
      Serial.print(address,HEX);
      Serial.println("  !");

      nDevices++;
    }
    else if (error==4)
    {
      Serial.print("Unknown error at address 0x");
      if (address<16) {Serial.print("0");}
      Serial.println(address,HEX);
    }
  }
  if (nDevices == 0){
    Serial.println("No I2C devices found\n");
  }
  else{
    Serial.println("done\n");
  }
}

void setup_sgp30(){
    Serial.println("Starting VOC sensor setup...");

    uint8_t voc_test = 0;
    bool found_voc = false;
    // setup the VOC sensor
    while(voc_test<5){
      if (! sgp.begin(&Wire1, true)){
        Serial.println("sgp Sensor not found :(");
      }else{
        found_voc=true;
        Serial.println("sgp Sensor found :)");
        break;
      }
      voc_test++;
      delay(5000);
    }

    bool print_once=true;
    while(!found_voc){
      if(print_once){
        Serial.println("No VOC sensor found");
        Serial.println("Stopping system now");
        print_once=false;
      }
    }

    Serial.print("Found SGP30 serial #");
    Serial.print(sgp.serialnumber[0], HEX);
    Serial.print(sgp.serialnumber[1], HEX);
    Serial.println(sgp.serialnumber[2], HEX);
}

void setup(void) {
    // Start the I2C port 1
    Wire1.begin();//PIN_WIRE_SDA, PIN_WIRE_SCL);

    // Setup the tft screen
    tft.begin();
    tft.setRotation(3);
    // create a serial port out, default is 9600 baud, for debugging purposes
    Serial.begin(9600); // For debug
    Serial.println("Starting setup...");

    // setup the I/O for the relays and buttons, and the interrupts for the buttons
    // setup the key button pins and interrupts for the button press
    pinMode(WIO_KEY_A, INPUT_PULLUP);
    pinMode(WIO_KEY_B, INPUT_PULLUP);
    pinMode(WIO_KEY_C, INPUT_PULLUP);

    // set the pin modes for the relays, using the 5V tolerant pins on the Wio Terminal, and set them to LOW (off) by default
    pinMode(relay_fan, OUTPUT);
    pinMode(relay_light, OUTPUT);
    pinMode(relay_heater, OUTPUT);

    digitalWrite(relay_fan, HIGH);
    digitalWrite(relay_light, HIGH);
    digitalWrite(relay_heater, HIGH);

    // attach the interrupts for the top wio buttons
    attachInterrupt(digitalPinToInterrupt(WIO_KEY_A), buttonA_handler, FALLING);
    attachInterrupt(digitalPinToInterrupt(WIO_KEY_B), buttonB_handler, FALLING);
    attachInterrupt(digitalPinToInterrupt(WIO_KEY_C), buttonC_handler, FALLING);

    // setup the text for the screen
    tft.fillScreen(TFT_BLACK);
    tft.setTextSize(1);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setFreeFont(FSB18);

    // setup the initial icons for the upper buttons
    tft.drawString("Filter", 0, 2, 4);
    tft.drawXBitmap(0, 30, filter_on_bits, filter_on_width, filter_on_height, TFT_WHITE);
    
    tft.drawString("Light", 80, 2, 4);
    tft.drawXBitmap(80, 30, light_icon_bits, light_icon_width, light_icon_height, TFT_WHITE);

    tft.drawString("Heater", 160, 2, 4);
    tft.drawXBitmap(160, 30, heater_icon_bits, heater_icon_width, heater_icon_height, TFT_WHITE);

    // setup the icons for the sensor readings
    tft.drawXBitmap(0, 100, icon_therm_bits, icon_therm_width, icon_therm_height, TFT_RED);
    tft.drawXBitmap(160, 100, icon_hum_bits, icon_hum_width, icon_hum_height, TFT_BLUE);
    tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_GREEN);
    tft.drawXBitmap(160, 180, danger_icon_bits, danger_icon_width, danger_icon_height, TFT_RED, TFT_GREEN);

    snprintf(pm1 , sizeof(pm1), "%02d", 0);
    snprintf(pm25 , sizeof(pm25), "%02d", 0);
    snprintf(pm10 , sizeof(pm10), "%02d", 0);
    snprintf(voc , sizeof(voc), "%04d", 0);

    // fill in the initial values for the sensor readings, these will be updated in the loop
    tft.drawString(temperature.c_str(), 60, 110, 4);
    tft.drawString(humidity.c_str(), 220, 110, 4);
    tft.drawString(voc, 60, 190, 4);
    tft.drawString(pm1, 220, 180, 2);
    tft.drawString(pm25, 220, 200, 2);
    tft.drawString(pm10, 220, 220, 2);

    Serial.println("Setting up PWM pins");
    // setup PWM for light control
    pinMode(D0, OUTPUT);
    pinMode(D2, OUTPUT);
    pinMode(BCM11, OUTPUT);

    // start the communication with the BME280
    bme.begin(Bme280TwoWireAddress::Primary, &Wire1);
    bme.setSettings(Bme280Settings::indoor());

    // start the serial for the PMS 5003 sensor
    Serial1.begin(9600); 
    Serial.println("PMS5003 Serial Started");

    setup_sgp30();

    setup_sgp30_bme280();

    Serial.print("BME280 address: ");Serial.println(bme.getAddress());
    Serial.print("BME280 chip ID: ");Serial.println(bme.getChipId());
    
    // start the update watchdog timers
    sensor_updater.start(update_time);
    sensor_updater2.start(update_time2);
    Serial.println("Setup Complete.");
}

void loop() {

    if (sensor_updater.justFinished()) {
      // read temperature and humidity
      read_bme280();
      updated = true;
      // reset the sensor countdown timer
      sensor_updater.repeat(); // repeat
    }

    if (sensor_updater2.justFinished()) {
      // read the particulare matter sensor and update the screen
      read_pms();

      // read the voc sensor and update the screen
      if(baseline_counter >= baseline_set){
        read_voc();
      }else{
        create_baseline();
      }
      updated = true;
      // reset the sensor countdown timer
      sensor_updater2.repeat(); // repeat
    }

    if(updated){

      tft.drawString("     ", 60, 110, 4);
      tft.drawString("     ", 220, 110, 4);
      tft.drawString("     ", 60, 190, 4);

      tft.drawString(temperature.c_str(), 60, 110, 4);
      tft.drawString(humidity.c_str(), 220, 110, 4);
      tft.drawString(voc, 60, 190, 4);
      tft.drawString(pm1, 220, 180, 2);
      tft.drawString(pm25, 220, 200, 2);
      tft.drawString(pm10, 220, 220, 2);

      if(TVOC>=300 && TVOC<=500){
        tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_DARKGREEN);
        digitalWrite(relay_fan, LOW);
      }else if(TVOC>=500 && TVOC<=1000){
        tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_BROWN);
        digitalWrite(relay_fan, LOW);
      }else if(TVOC>=1000 && TVOC<=3000){
        tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_YELLOW);
        digitalWrite(relay_fan, LOW);
      }else if(TVOC>=3000){
        tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_RED);
        digitalWrite(relay_fan, LOW);
      }else{
        tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_GREEN);
        if(!fan_override){
          digitalWrite(relay_fan, HIGH);
        }
      }

      updated = false;
    }

    //while(1);
    delay(100);
}




// There follows a crude way of flagging that this example sketch needs fonts which
// have not been enabled in the User_Setup.h file inside the TFT_HX8357 library.
//
// These lines produce errors during compile time if settings in User_Setup are not correct
//
// The error will be "does not name a type" but ignore this and read the text between ''
// it will indicate which font or feature needs to be enabled
//
// Either delete all the following lines if you do not want warnings, or change the lines
// to suit your sketch modifications.

#ifndef LOAD_GLCD
//ERROR_Please_enable_LOAD_GLCD_in_User_Setup
#endif

#ifndef LOAD_FONT2
//ERROR_Please_enable_LOAD_FONT2_in_User_Setup!
#endif

#ifndef LOAD_FONT4
//ERROR_Please_enable_LOAD_FONT4_in_User_Setup!
#endif

#ifndef LOAD_FONT6
//ERROR_Please_enable_LOAD_FONT6_in_User_Setup!
#endif

#ifndef LOAD_FONT7
//ERROR_Please_enable_LOAD_FONT7_in_User_Setup!
#endif

#ifndef LOAD_FONT8
//ERROR_Please_enable_LOAD_FONT8_in_User_Setup!
#endif

#ifndef LOAD_GFXFF
ERROR_Please_enable_LOAD_GFXFF_in_User_Setup!
#endif