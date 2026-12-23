// clang-format off
/* https://github.com/VaraiTamas/VTomRadio.git
   Használat előtt olvasd el!!! - Read the before use !!!
   https://github.com/VaraiTamas/VTomRadio/blob/main/README.md !!!

  - A sor elején a // jel inaktívvá teszi a parancsot ezért a fordító nem veszi figyelembe! 
    Ezzel tudod beállítani a te hardveredmek megfelelő összeállítást.
  - The // sign at the beginning of the line makes the command inactive, so the compiler ignores it! 
    This allows you to set the appropriate configuration for your hardware.
*/

#pragma once

#ifndef ARDUINO_ESP32S3_DEV
    #define ARDUINO_ESP32S3_DEV
#endif

// #define HEAP_DBG
// #define BT_DEBUG  // Bluetooth diagnostics; INFO needs CORE_DEBUG_LEVEL >= 3, UART tracing >= 4
// #define BT_AT_DBG // Print every AT line to the serial monitor as BT_TX--> / BT_RX-->, independent of BT_DEBUG
// #define AUDIO_TIMING_LOG  // Report I2S timing and task wake delays without changing other audio logs.

/* Itt tudod beállítani a program nyelvét
   You can set the program language here.
   Supported languages: HU NL PL RU EN GR SK DE UA ES CZ MK */
#define LANGUAGE HU

/* -- Névnapok megjelenítése -- Display name days --
Supported languages: HU, PL, NL, GR, DE, CZ, SK, EN, MK (UA Local/namedays/namedays_UA.h is not filled in.) */
#define NAMEDAYS_FILE HU

#define USE_BUILTIN_LED false /* The RGB LED does not turn on.. */

/*----- Arduino OTA Support -----*/
 #define USE_OTA true                    /* Enable OTA updates from Arduino IDE */
// #define OTA_PASS "myotapassword12345"   /* OTA password for secure updates */

/*----- HTTP Authentication -----*/
// #define HTTP_USER ""               /* HTTP basic authentication username */
// #define HTTP_PASS ""               /* HTTP basic authentication password */

/*----- LCD DISPLAY -----*/
//#define DSP_MODEL DSP_ILI9341    // 320x240
#define DSP_MODEL DSP_ILI9488      // 480x320
//#define DSP_MODEL DSP_ST7789     // 320x240
//#define DSP_MODEL DSP_ST7796     // 480x320



/*----- LovyanGFX SPI bus speed -----*/
/* Instabil kijelző esetén használd csak. A használható értékek 24, 26, 28, 30, 32, 36 MHz */
/* Unstable display, use . Usable values ​​are 24, 26, 28, 30, 32, 36 MHz */
 //#  define LGFX_LCD_FREQ_WRITE 24000000             // original: 40000000
 #  define LGFX_LCD_FREQ_READ  10000000             // original: 16000000
 #  define LGFX_TOUCH_SPI_FREQ   800000             // original: 2500000


/*----- SCREEN ROTATION -----*/
//#define DEFAULT_SCREEN_ROTATION 3  /* 0-3 */

/*----- DISPLAY PIN SETS -----*/
#define TFT_DC         16
#define TFT_CS         10
#define TFT_RST        -1
#define BRIGHTNESS_PIN 14
#define BRIGHTNESS_PWM_FREQ 5000
/*
   GPIO 11 - MOSI
   GPIO 12 - SCK
   GPIO 13 - MISO  // Ne csatlakoztasd a kijelzőhöz!!! - Do not connect to the LCD display!!!
*/

/*----- Touch SPI -----*/
#define TS_MODEL TS_MODEL_XPT2046
#define TS_CS    18

/*----- Touch I2C -----*/
// #define TS_MODEL TS_MODEL_FT6X36
// #define TS_MODEL TS_MODEL_AXS15231B

// #define TS_SCL     9
// #define TS_RST     7
// #define TS_SDA     8
// #define TS_INT    17 


/*----- PCM5102A  DAC -----*/
#define I2S_DOUT 5
#define I2S_BCLK 6
#define I2S_LRC  4
// #define I2S_MCLK 0  /* CS4344 DAC: MCLK pin (PCM5102A-nál nem szükséges / not needed for PCM5102A) */
//Szabad és MCLK-ra alkalmas jelöltek: GPIO 0, 7, 8, 15, 16, 17, 18, 45, 46

/*----- FSC-BT1058 Bluetooth module -----*/
#define USE_BLUETOOTH
#define BT_UART_TX     45      // ESP32 TX -> modul RX
#define BT_UART_RX     46      // ESP32 RX <- modul TX
#define BT_UART_BAUD   115200
#define BT_I2S_BCK     40
#define BT_I2S_LRCK    1
#define BT_I2S_RX_DATA 41      // ESP RX  <- modul I2S_DOUT
#define BT_I2S_TX_DATA 42      // ESP TX  -> modul I2S_DIN

/*----- ENCODER 1 -----*/
#define ENC_BTNL 39 // S1
#define ENC_BTNR 38 // S2
#define ENC_BTNB 21 // KEY
//#define ENC_INTERNALPULLUP	true
//#define ENC_HALFQUARD true

/*----- ENCODER 2 -----*/
#define ENC2_BTNL 47 // S1
#define ENC2_BTNR 20 // S2
#define ENC2_BTNB 19 // KEY
//#define ENC2_INTERNALPULLUP	true
//#define ENC2_HALFQUARD       true

/*----- CLOCK MODUL RTC DS3132 -----*/
//#define RTC_MODULE DS3231
//#define RTC_SDA			     8
//#define RTC_SCL			     9


/*----- REMOTE CONTROL INFRARED RECEIVER -----*/
/*----- Alvásból ébresztéshez a GPIO 2 -őt kell használni -----*/
/*----- To wake from sleep, you must use GPIO 2 -----*/
#define IR_PIN 2

/*----- Sleep functions -----*/
/*----- Két pin állítható be az ébresztéshez: WAKE_PIN1 és WAKE_PIN2 -----*/
/*----- Így távirányítóval és egy másik gombbal is felébreszthető az eszköz. -----*/
/*----- You can now set two pins for wake-up: WAKE_PIN1 and WAKE_PIN2 -----*/
/*----- This way, you can wake up the device with a remote control and another button. -----*/
//#define BTN_MODE ENC_BTNB
#define WAKE_PIN1 IR_PIN
#define WAKE_PIN2 ENC_BTNB

/*----- SD CARD -----*/
// #define SDC_CS     3
// #define SD_SPIPINS 12, 13, 11, SDC_CS  // SCK, MISO, MOSI, CS
// #define SDSPISPEED 6000000

/*----- Ezzel a beállítással nincs görgetés az időjárás sávon. -----*/
/*----- With this setting there is no scrolling on the weather bar. -----*/
#define WEATHER_FMT_SHORT

/*----- Ezzel a beállítással a teljes időjárás jelentés megjelenik. -----*/
/*----- With this setting, the full weather report is displayed. -----*/
// #define EXT_WEATHER  true

/*----- Ezzel a beállítással a szél sebessége km/h lesz. -----*/
/*----- With this setting, the wind speed will be km/h. -----*/
 #define WIND_SPEED_IN_KMH

/*----- Az itt beállított pin vezérelheti egy audio erősítő tápellátását. Zenelejátszás közben a pin HIGH (magas) állapotban van ami meghúzza az
erősítő tápellátását kapcsoló relét. Amikor nincs zenelejátszás (STOP vagy a hangerő 0), a pin LOW (alacsony) állapotban van.
Ez a változás akkor történik, amikor a képernyővédő "while not playing" üzemmódban bekapcsol.
This pin controls the amplifier's power supply. When music is playing, the pin is set to HIGH to control the relay.
When music is not playing (stopped or volume is 0), the pin is set to LOW. This change occurs when the screensaver is running. -----*/
// #define PWR_AMP 38

/*----- Ha ez definiálva van a rádió indításakor, mindig az első csatorna lesz beállítva. -----*/
/*----- If this is defined at radio startup, the first channel will always be set. -----*/
//#define ALWAYS_START_FROM_FIRST

/*----- DLNA support -----*/
 #define USE_DLNA

 /*----- Button LED, DAC, RTC power on/off pin -----*/
#define POWER_LED 15 
