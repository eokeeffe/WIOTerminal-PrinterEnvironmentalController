#include <Arduino.h>
#include <TFT_eSPI.h> // Library for Wio Terminal Screen
#include <Wire.h>
#include <PMS.h>
#include "Free_Fonts.h" // Include the header file attached to this sketch
#include "millisDelay.h"

// Particulate Matter Sensor
PMS pms(Serial1);
PMS::DATA data;

// Helper functions declarations
void checkIaqSensorStatus(void);
void errLeds(void);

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

unsigned long update_time = 3000;
millisDelay sensor_updater; // the delay object

bool buttonA = false, 
     buttonB = false, 
     buttonC = false;

char upper_button_row = 30;
char keyA_location = 0;
char keyB_location = 80;
char keyC_location = 160;

// Pin Mappings for relays
char relay_fan = BCM17;
char relay_heater = BCM27;
char relay_light = BCM22;

bool updated = false;
String temperature="00.00";
String humidity="00.00";
String voc="00.00";

char pm1[3],pm25[3],pm10[3];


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
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyA_location, upper_button_row, filter_on_bits, filter_on_width, filter_on_height, TFT_WHITE);
    digitalWrite(relay_fan, HIGH);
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
    updated=true;
  }
}

void read_voc(){

}


void setup(void) {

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

    // fill in the initial values for the sensor readings, these will be updated in the loop
    tft.drawString(temperature.c_str(), 60, 110, 4);
    tft.drawString(humidity.c_str(), 220, 110, 4);
    tft.drawString(voc.c_str(), 60, 190, 4);
    tft.drawString(pm1, 220, 180, 2);
    tft.drawString(pm25, 220, 200, 2);
    tft.drawString(pm10, 220, 220, 2);

    // start the serial for the PMS 5003 sensor
    Serial1.begin(9600); 

    // start the update watchdog timer
    sensor_updater.start(update_time);
    Serial.println("Setup Complete.");
}

void loop() {

    if (sensor_updater.justFinished()) {
      // read the particulare matter sensor and update the screen
      read_pms();
      // read the voc sensor and update the screen
      //read_voc();
      sensor_updater.repeat(); // repeat
    }

    if(updated){

      tft.drawString(temperature.c_str(), 60, 110, 4);
      tft.drawString(humidity.c_str(), 220, 110, 4);
      tft.drawString(voc.c_str(), 60, 190, 4);
      tft.drawString(pm1, 220, 180, 2);
      tft.drawString(pm25, 220, 200, 2);
      tft.drawString(pm10, 220, 220, 2);

      updated = false;
    }

    //while(1);
    delay(1000);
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