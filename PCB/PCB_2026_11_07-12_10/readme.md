# PCB verzió 2026.11.07 és 2026.12.01 és 2026.12.10
- A 2026.12.10 verzióból kikerült az LCD kijelző Power Select kapcsolója. Azokon a lapokon ahol ez még meg van, ne használd a 3.3V -os lehetőséget mert akkor nem kapcsol be a MOSFET és nem kapja meg az alaplap a tápellátást !!!   
Az LCD kijelző a továbbiakban mindig a +5V-ot kap, de ehhez a jumpert össze kell zárni. Ha azt tepasztalod főképpen ILI kijelzőkön, hogy szétesik a kép vagy a szín, akkor ezen a jumperen keresztül tudsz 2 darab diódát (például 1N4007) sorba kötni a tápellátásba és így az LCD tápja 1.2 Voltot esik, az LCD 3.8 Voltot kap és jobban tűri a 80MHz-es jeleket.
- A 2026.12.01 verzió kiegészült a D1 dióda (BAT54) és az R12 (10K) ellenállással, ami az SD kártyaolvasó stabilitását javítja abban az esetben, ha közös MISO vezetéket használ a kijelző SPI touch paneljével. Az alkatészek beforrasztása minden esetben ajánlott. A D1 dióda elhagyása az SD csatlakozó SPI_MISO jelének szakadását jelenti! Vigyázz a beszerzésnél a megfelelő típus kiválasztására, mert a BAT54 és a BAT54A ellentétes polaritásúak.
- Megjelent a Bluetooth modul csatlakozási lehetősége. A bluetooth modul típusa: FSC-BT1058. A program a modul használatát a megfelelő szoftverbeállításokkal támogatja, lásd a myoptions.h fájlban.  
<img src="../../images/FSC-BT1058.png" alt="FSC-BT1058.png" height="400"><br><br> 
- Tesztelés céllal kiépítésre került az ESP32N16R8 USB csatlakozója.
- Az USB csatlakozó D+ GPIO 19, D- GPIO 20 közösen használja a rotary ENCODER_2_S2 GPIO 20 és ENCODER_2_S1 GPIO 19 jeleit! Ha az USB csatlakozó nincs használatban, ez nem okoz problémát. Az ENCODER_2 használata esetén a platformIO.ini fájlban le kell tíltani az USB használatát.  
```cpp
    -DARDUINO_USB_MODE=0
    -DARDUINO_USB_CDC_ON_BOOT=0
``` 

- A GPIO 15 a R18 előtét ellenálláson keresztül kapcsolja az LTV-817S-A optocsatolót. Az optócsatoló kapcsolja a AO3401A MOSFET gate-jét R16 és R17 ellenállásokkal kialakított áramkörön keresztül. A MOSFET kapcsolja az alaplap +5V ágát és a hozzá kapcsolódó LD1117AS-3.3V feszültségstabilizátort. Kivétel az ESP32 modul, mert az közvetlenül a sorkapocslól kapja a +5V-ot, így az ESP32 modul mindig kap tápfeszültséget és alvó üzemmódban is működik. Az ENCODER_1 és IR modul az ESP modul 3.3V-ját használja így az ébresztés az ENCODER_1 gombjával vagy távirányító POWE gombjának létszeri megnyomásával történhet. Alvó üzemmódban minden más áramkör kikapcsol.

## -- Ismeretető --

- **PCB mérete:** 98 × 100 mm
- Kapcsolási rajz PNG formátumban letölthető: [pcb_wiring_diagram_2026_11_07.png](../../PCB/PCB_2026_11_07/pcb_wiring_diagram_2026_11_07.png)  
- Kapcsolási rajz PNG formátumban letölthető: [pcb_wiring_diagram_2026_12_01.png](../../PCB/PCB_2026_12_01/pcb_wiring_diagram_2026_12_01.png)  
- Kapcsolási rajz PDF formátumban letölthető: [pcb_wiring_diagram_2026_12_10.pdf](../../PCB/PCB_2026_12_10/pcb_wiring_diagram_2026_12_10.pdf)  
- **R1-R2** az I2C busz SCL és SCA felhúzóellenállásai. 4.7kΩ (Capacitive touch és RTC modul DS3231 használja.)   
- **R3** az I2C TOUCH -> INT GPIO 17 felhúzóellenállása. 4.7kΩ
- **R4** az I2C TOUCH -> RST GPIO 7 felhúzóellenállása. 4.7kΩ   
- **R5** A POWER LED előtét ellenállása 1kΩ    
- **R6** GPIO 48 RGB kimenet LED STRIP előtét ellenállása 1kΩ. Ez az érték a további illesztésektől függően változhat!
- **R7** GPIO 11 MOSI soros lezáró ellenállása (forrásoldali lezárás) 33Ω. Segít csökkenteni a jel visszaverődését és a zajt.
- **R8** GPIO 12 SCK soros lezáró ellenállása (forrásoldali lezárás) 33Ω. Segít csökkenteni a jel visszaverődését és a zajt.
- **R9** GPIO 18 CS  SPI_TOUCH soros lezáró ellenállása (forrásoldali lezárás) 33Ω. Segít csökkenteni a jel visszaverődését és a zajt.
- **R10** GPIO 10 CS SPI_DISPLAY soros lezáró ellenállása (forrásoldali lezárás) 33Ω. Segít csökkenteni a jel visszaverődését és a zajt.
- **R11** GPIO 3 CS SPI_SD_CARD soros lezáró ellenállása (forrásoldali lezárás) 33Ω. Segít csökkenteni a jel visszaverődését és a zajt.
- **R12** Az SPI_SD_CARD MISO jelének felhúzóellenállása 10kΩ. Segít stabilizálni a jelet, különösen akkor, ha a MISO vezetéket megosztják a kijelző SPI touch paneljével.
- **R13** Az ESP32 GPIO 0 -hoz csatlakozó felhúzóellenállás 10kΩ. A GPIO 0 -t a bootloader a boot mód kiválasztására használja. A modulon levő saját felhúzóellenállás nem mindig elegendő, ezért a PCB-n is van egy 10kΩ-os felhúzóellenállás. Elhagyása esetén tapasztalható, hogy a modul csak a második indításra kapcsol be. 
- **R14 - R15 --**  

## A PCB VIN +5V bemenetét kapcsoló A03401A MOSFET áramkör ellenállásai és működése:
- A PCB VIN +5V bemenetét egy A03401A MOSFET kapcsolja a GPIO 15 állapotának megfelelően. Így a PCB sem kap áramot az ESP alvó állapotában.
A kapcsolt +5V az alábbi eszközöket érinti:
  - PCM5102A DAC aljzat +5V
  - SPI_DISPLAY aljzat +3.3V vagy +5V (PWS_LCD)
  - POWER LED aljzat +3.3V
  - Bluetooth modul aljzat 3.3V (FSC-BT1058)
  - I2C_RTC modul aljzat +5V (DS3231)
  - USB aljzat +5V
  - SPI_SD_CARD aljzat +3.3V vagy +5V (PWS_SD)
  - Alaplapi LD1117AS-3.3 stabilizátor tápellátása +5V
- **R16** (330 Ω)   
Az optocsatoló kimenete és a MOSFET gate között van. Korlátozza a gate töltő- és kisütőáramát,
csökkenti a kapcsolási tranziens tüskéket és a rezgéseket (ringing),
védi az optocsatoló tranzisztorát a túl nagy impulzusáramoktól.
Nélküle a gate kapacitása rövid ideig nagy áramot vehetne fel.
- **R17** (47 kΩ)   
A gate-et húzza fel a +5 V-ra. Biztosítja, hogy az optocsatoló kikapcsolt állapotában a gate a source feszültségére kerüljön,
így a P-MOSFET biztosan kikapcsolt állapotban maradjon, megakadályozza a gate lebegését.    
- **R18** (680 Ω)   
Korlátozza az optocsatoló LED áramát.
- MOSFET kapcsolás működése:    
Optocsatoló LED kikapcsolva
R17 felhúzza a gate-et +5 V-ra.
Gate ≈ Source.  
MOSFET kikapcsol.   
Optocsatoló LED bekapcsolva.    
Az optocsatoló tranzisztora lehúzza a gate-et a GND felé.
A gate feszültsége kb. 0 V lesz.
A source +5 V-on van.   
A P-csatornás MOSFET bekapcsol. 

- "LED OUT" csatlakozó 3.3V-os kimenet a bekapcsoló gomb LED világításának meghajtásához. Közvetlenül az LD1117AS-33 lineáris feszültségstabilizátor 3.3V kimenetét használja. Használatával a bekapcsológomb világítása is kikapcsol az ESP alvó állapotában.    
Figyelem!!! Fontos beállítani a myoptions.h fájlban, ellenkező esetben az alaplapi áramkörök nem kapnak tápfeszültséget !!! 
```cpp
#define POWER_LED 15
```

## Forgó jeleadó - rotary encoder EC11 modul bekötése:
<img src="../../images/rotary_encoder_modul.png" alt="rotary_encoder_modul.png" height="400"><br><br>   

Ha a rotary encoderen nincs beépítve a felhúzóellenállás , tapasztalatom szerint elegendő bekapcsolni a belső felhúzóellenállásokat a myoptions.h fájlban.
```cpp
/*----- Encoder 1 esetén -----*/
#define ENC_INTERNALPULLUP	true

/*----- Encoder 2 esetén -----*/
#define ENC2_INTERNALPULLUP	true
```

Az encoderek használata esetén a `myoptions.h` fájlban definiálni kell őket:    
```cpp
/*----- ENCODER 1 ------*/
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
```
- Ha nem EC11 rotary enkódereket használsz, hanem a nagyobb (EC12) rotary jeladókat ,akkor a `myoptions.h` fájlban engedélyezni kell a fél lépéses működést is:
```cpp
 /*----- Encoder 1 esetén -----*/
#define ENC_HALFQUARD	true

/*----- Encoder 2 esetén -----*/
#define ENC2_HALFQUARD	true
```

## Érintő képernyő 
### SPI buszt használó XPT2046 chip esetén (resistive) 
- Csatlakozó foglalat -> SPI_TOUCH  
A T.CK, T.CS, T-MISO, T.MOSI érintkezők az LCD modulon az érintőképernyő SPI vezetékei. Használat esetén mindegyiket be kell kötni.
Az I2C touch sorai legyenek kikommentelve! Amennyiben nem akarsz használni érintő kijelzőt és nem kötöd be ezeket, úgy a myoptions.h fájlban kommenteld ki a sor elejére helyezett // jellel az ide vonatkozó definíciókat. Ellenkező esetben mindig a hangerő képernyő jelenhet meg.  

```cpp
/*----- Touch SPI -----*/
#define TS_MODEL TS_MODEL_XPT2046
#define TS_CS    18
```

### I2C buszt használó FT6X36 chip esetén (capacitive) 
- Csatlakozó foglalat -> I2C_TOUCH
- A myoptions.h fájlban kell engedélyezni ezt a funkciót. 
- Az SPI touch sorai legyenek kikommentelve!

```cpp
/*----- Touch I2C -----*/
#define TS_MODEL TS_MODEL_FT6X36
// #define TS_MODEL TS_MODEL_AXS15231B

#define TS_SCL     9
#define TS_RST     7
#define TS_SDA     8
#define TS_INT    17 
``` 
- További beállítások a WEB UI felületen érhetőek el a program futása közben.
  - flip touch
  - X toutch mirroring
  - Y touch mirroring     

## SD kártya
- Csatlakozó foglalat -> SPI_SD_CARD
- Használata esetén a myoptions.h fájlban be kell kapcsolni a definíciókat.
- A PWS_SD power select jumperen össze kell zárni az +3.3V-ot vagy az 5V-ot a SD olvasó modul tápellátásához megfelelően. 
```cpp
/*----- SD CARD -----*/
 #define SDC_CS     3
 #define SD_SPIPINS 12, 13, 11, SDC_CS  // SCK, MISO, MOSI, CS
 #define SDSPISPEED 10000000
```
- Ajánlott SD kártya olvasó HW-125 modul használata.  
<br><br>
<img src="../../images/SD_HW-125_top.png" alt="SD_HW-125_top" height="400"><br><br>  
<img src="../../images/SD_HW-125_bottom.png" alt="SD_HW-125_bottom" height="400"><br><br>  

## RTC óramodul
- Csatlakozó foglalat: I2C_DS3231   
 Az I2C csatlakozó alkalmas közvetlenül óramodul RTC DS3231 fogadására. Használata esetén a myoptions.h fájlban be kell kapcsolni a definíciókat. Az óramodul elhagyása esetén a kijelző órája induláskor 00:00:00 időt mutat, amig a netről nem tudja lekérdezni a pontos időt.
```cpp
/*----- CLOCK MODUL RTC DS3132 -----*/
#define RTC_SDA			     8
#define RTC_SCL			     9
#define RTC_MODULE DS3231
```
## Power-select jumperek       
A PWS_LCD power select jumper csak tesztelési céllal került fel. Amennyiben a modul tartalmaz saját 3.3V -os stabilizátor IC -t, úgy lehet választani az 5V -os táplálást.
- Kijelzőknél a 3.3V használata javasolt. 4"-os ILI9488 kijelzőnél az 5V -os záróagat érdemes lehet összekötni 2 darab 1N4007 dióda sorbakötésével, így a kijelző 3,8 Voltot kap és erősebb képe lesz tapasztalatom szerint. Az 5 Voltos táplálás instabil működést okozhat.

## Távirányító bekötése:    

- Az IR LED a GPIO 2 -öt használja, mert a távirányítóval való ébresztéshez RTC képes GPIO -ra van szükség.
### Infravörös vevő power szűrő   
<img src="../../images/IR_power_filter.png" alt="IR_power_filter" height="300"><br><br>  
Ha vezetékkel van kivezetve az IR led a tápvezeték összeszed zajokat a környező vezetékek mágneses tere miatt, ezért stabilizálni kell a +5 Voltot a GND hez képest. Ez bevált gyakorlat a háztartási gépeknél is mint például TV vagy klíma.   
A zajt tanításnál lehet észrevenni, mert a távirányító megnyomása nélkül jelennek meg hexadecimális számok, vagy nem tudod ugyanazt a számot generálni egy gomb nyomkodásával.  
Az infravörös led tápjára párhuzamosan kell kötni egy 10μF elektrolit és egy 100nF kerámia kondenzátort, közel az infravevőhöz. 

## Az ESP32-S3-DevKitC 1 N16R8 fejlesztőmodul lábkiosztása.      
<img src="../../images//esp32-S3-DevKitC-1-original-pinout-low.jpg" alt="esp32-S3-DevKitC-1-original-pinout-low" height="400"><br><br>   

- Az SPI lábak ellenőrzéséhez itt találod a board-variánsokat:  
  https://github.com/espressif/arduino-esp32/tree/master/variants

- Fordítási konfigurációk:  
  https://github.com/sivar2311/ESP32-S3-PlatformIO-Flash-and-PSRAM-configurations
   

## PCB képek:

- A rögzítő furatok és a kűlső méretek nem változtak.   
<br><br>


![PCB front](pcb_top.png)<br><br>
![PCB back](pcb_bottom.png)<br><br> 
![PCB assembly drawing](pcb_assembly_drawing.png)<br><br>

## Alkatrészek:
| Alkatrész neve    | Érték | Típus    | Megjegyzés |
|-------------------|-------|----------|-------------|
| R1 - R4           | 4,7k  | SMD 1206 ||
| R5 - R6           | 1k    | SMD 1206 ||
| R7 - R11          | 33    | SMD 1206 ||
| R12               | 10k    | SMD 1206 |Csak a 2026.12.01 PCB-hez!|
| R14 - R15         | ---   | ---      ||
| R16               | 330   | SMD 1206 ||
| R17               | 47k   | SMD 1206 ||
| R18               | 680   | SMD 1206 ||
| C1                | 220uF/10V | 2,54 ||
| C2                | Kondenzátor 100nF kerámia | SMD 1206 ||
| C3                | 10uF/10V | 2,54 ||
| C4                | Kondenzátor 100nF kerámia | SMD 1206 ||
| C5                | Kondenzátor 100nF kerámia | SMD 1206 || 
| D1                | BAT54 Shottky diode| SOT-23 | Csak a 2026.12.01 PCB-hez!|
| LD1117AS33TR POS.V-REG. | 3.3V 1.2A Low-Drop.(1.15V) | SOT-223       ||
| AO3401A | P-MOSFET SMD 30V (3.8A) | SOT-23 ||
| LTV817STA1 | Optocsatoló 5kV tranzisztor kimenet 35V 50mA 80KHz 4p. SMD ||
| Csatlakozók| JST-XH | 2,54 ||  

## A PCB -hez tartozó teljes "myoptions.h" tartalom.
```cpp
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


```
### Ha támogatni szeretnéd a munkámat itt meghívhatsz egy kávéra!!!     
<a href="https://buymeacoffee.com/vtom">
    <img src="../../images/buymeacoffee.png" width="200">
</a>

### Ez a PCB verzió legyártható a [jlcpcb.com](https://jlcpcb.com/?from=AMOSWLDYVIS) oldalon a [yoradio_gerber.zip](../../PCB/PCB_2026_11_07-12_10/PCB_2026.12.10_gerber.zip)   fájl feltöltésével. 
### A legfrissebb verzióhoz a megfelelő gerber fájlokat a [PCB_2026_11_07-12_10](../../PCB/PCB_2026_11_07-12_10/PCB_2026.11.07-12.10_gerber.zip) könyvtárban találod.
