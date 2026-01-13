#include "SPI.h"
#include "TFT_eSPI.h"
#include "Free_Fonts.h" // Include the header file attached to this sketch

#include "millisDelay.h"

#include "bsec.h"

// icon header files
#include "heater_icon.h"
#include "filter_icon.h"
#include "icon_humidity.h"
#include "icon_temperature.h"
#include "light_icon.h"
#include "toxic_icons.h"


// Use hardware SPI
TFT_eSPI tft = TFT_eSPI();

unsigned long update_time = 3000;
millisDelay sensor_updater; // the delay object
bool buttonA = false, 
     buttonB = false, 
     buttonC = false;

char upper_button_row = 30;
char keyA_location = 0;
char keyB_location = 80;
char keyC_location = 160;


// Print the header for a display screen
void header(const char *string, uint16_t color)
{
  tft.fillScreen(color);
  tft.setTextSize(1);
  tft.setTextColor(TFT_MAGENTA, TFT_BLUE);
  tft.fillRect(0, 0, 320, 30, TFT_BLUE);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(string, 160, 2, 4); // Font 4 for fast drawing with background
}

// Draw a + mark centred on x,y
void drawDatumMarker(int x, int y)
{
  tft.drawLine(x - 5, y, x + 5, y, TFT_GREEN);
  tft.drawLine(x, y - 5, x, y + 5, TFT_GREEN);
}

void buttonC_handler() {
  buttonC = not(buttonC);
  //tft.fillRect(160, 0, 95, 30, TFT_BLACK);

  if(buttonC){
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyA_location, upper_button_row, filter_on_bits, filter_on_width, filter_on_height, TFT_GREEN);
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyA_location, upper_button_row, filter_on_bits, filter_on_width, filter_on_height, TFT_WHITE);
  }
}

void buttonB_handler() {
  buttonB = not(buttonB);
  //tft.fillRect(160, 0, 95, 30, TFT_BLACK);

  if(buttonB){
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyB_location, upper_button_row, light_icon_bits, light_icon_width, light_icon_height, TFT_YELLOW);
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyB_location, upper_button_row, light_icon_bits, light_icon_width, light_icon_height, TFT_WHITE);
  }
}

void buttonA_handler() {
  buttonA = not(buttonA);
  //tft.fillRect(160, 0, 95, 30, TFT_BLACK);

  if(buttonA){
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyC_location, upper_button_row, heater_icon_bits, heater_icon_width, heater_icon_height, TFT_RED);
  }else{
    //tft.fillRect(0, 0, 48, 48, TFT_BLACK);
    tft.drawXBitmap(keyC_location, upper_button_row, heater_icon_bits, heater_icon_width, heater_icon_height, TFT_WHITE);
  }
}

void setup(void) {

    tft.begin();
    tft.setRotation(3);

    // setup the key button pins and interrupts for the button press
    pinMode(WIO_KEY_A, INPUT_PULLUP);
    pinMode(WIO_KEY_B, INPUT_PULLUP);
    pinMode(WIO_KEY_C, INPUT_PULLUP);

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
    tft.drawXBitmap(120, 100, icon_hum_bits, icon_hum_width, icon_hum_height, TFT_BLUE);
    tft.drawXBitmap(0, 180, nontoxic_icon_bits, nontoxic_icon_width, nontoxic_icon_height, TFT_GREEN);
    tft.drawXBitmap(120, 180, danger_icon_bits, danger_icon_width, danger_icon_height, TFT_RED, TFT_GREEN);

    sensor_updater.start(update_time);
}

void loop() {

    if (sensor_updater.justFinished()) {
        sensor_updater.repeat(); // repeat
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