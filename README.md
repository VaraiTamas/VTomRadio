# VTom Radio - ESP32-S3 alapú internetes rádió
<p align="left">
  <img src="images/fokep.png" alt="Projekt logo" height="320">
</p>

### A program alapja ёRadio v0.9.720 https://github.com/e2002/yoradio   
Főbb változtatások:
- LovyanGFX könyvtár használata az AdafruitGFX könyvtár helyett.
- A program TrueType fontokat használ VLW -re konvertált formátumban, élsimítással.
- LittleFS fájlrendszer használata a SPIFFS helyett.
- Kijelző és érintőképernyő meghajtó módosítása.
- Új widgetek bevezetése.
- Kibővített nyelvi támogatás és területi beállítások.
- Névnapok megjelenítése több nyelven.
- Kibővített WEB UI és új funkciók hozzáadása.
- DLNA kliens.
- FSC-BT1058 Bluetooth modul támogatás.

---
## VTom Radio
- [Telepítési tanácsok](#telepitesi-tanacsok)
- [Nyelvek, területi beállítások](#nyelvek-teruleti-beallitasok)
- [Névnapok megjelenítése](#nevnapok-megjelenitese)
- [Hangerőgörbe (Volume Curve) beállítása](#hangerogorbe-volume-curve-beallitasa)
- [PCB nyomtatott áramkör](#pcb-nyomtatott-aramkor)
- [3D nyomtatási tervek](#3d-nyomtatasi-tervek)
- [Version history](#version-history)

---
## Telepitesi tanacsok
!!! Figyelem !!!
Ez a verzió kizárólag az ESP32-S3-devkit-C1 N16R8, 44 lábú modulhoz és
- ILI9488 480x320 felbontású SPI (LCD) 
- ILI9341 320x240 felbontású SPI (LCD)
- ST7796 480x320 felbontású SPI (LCD)   
- ST7789 320x240 felbontású SPI (LCD)

kijelzőhöz készült és csak az audioI2S DAC eszközzel működik megfelelően, [PCM5102A](PCM5102A) -val tesztelve!
- A program működéséhez 16MB flash memória és 8MB PSRAM szükséges!
- Arduino Core 3.3.7 használatával tesztelve. Arduino Core 3.3.8 verzióval nem működik megfelelően !!!   

- A programhoz ajánlott a Visual Studio Code szerkesztő használata a PlatformIO plugin-nal, de az Arduino IDE-vel is működik.   
- A Visual Studio Code szerkesztő letölthető innen: https://code.visualstudio.com/    
- Telepítés után a bal oldali menüben EXTENSIONS gombra kattintva a keresőbe írd be: PlatformIO IDE és telepítsd. 
- A projektet a VTomRadio/VTomRadio/VTomRadio.code-workspace fájl megnyitásával tudod elindítani.  
- A program automatikusan letölti a szükséges könyvtárakat, de ha valamiért nem sikerülne, akkor a platformio.ini fájlban megadott könyvtárakat manuálisan is telepítheted.

- Első telepítés előtt célszerű a teljes flash memória törlése az előző verziók maradványainak eltávolítása érdekében!
```
pio run --target erase
```
- Ezután a következő parancsot kell kiadni a kód feltöltéséhez. A program egyedi partíciós táblát használ. A parancs automatikusan létrehozza a szükséges particiókat a gyökérkönyvtárban elhelyezett partitions.csv fájl alapján a 16 MB-os flash memória méretéhez igazítva és feltölti a firmware-t.
```
pio run --target upload
```
- Ezután a WEB UI elemeit, fontokat, képeket kell feltölteni a következő paranccsal.
```
pio run --target uploadfs
```
- Ezek a fájlok könyvtárankén elkülönítve itt találhatóak, ezekkel teendő nincs.
```
        VTomRadio/data/data     Lejátszási lista, jelszó, téma, beállítások, stb.
        VTomRadio/data/www      WEB UI fájlok
        VTomRadio/data/fonts    Betűtípusok
        VTomRadio/data/images   Képek   
```

- Amennyiben mindig a hangerő jelenik meg ellenőrízd a következőket:
   - Az LCD kijelzőn nem szabad bekötni a MISO_13 vezetéket, mert arra nincs szökség!
   - Ha nem használsz touch funkciót, akkor ne definiáld a myoptions.h fájlban, kommenteld ki // jellel!  
- Ha az IR (infrared) beállítása nem működik, [ olvasd el ezt!](PCB/IR/ir_power_filter.md)
- Ha nagy bitrátájú sztrimek lejátszásakor szakadozást tapasztalsz akkor [olvasd el ezt!](Lib_tools/LIB_TOOLS.md)

## Nyelvek, teruleti beallitasok:

Aprogram beépített nyelveket és területi beállításokat tartalmaz HU, PL, GR, EN, RU, NL, CZ, SK, UA, DE, ES nyelveken.   
A myoptions.h fájlban az alábbi paranccsal állíthatod be.   
```cpp
#define LANGUAGE HU
```


A myoptions.h fájlban beállított pin-ek ajánlottak a helyes működéshez. A PCB verzióktól függően több ajánlás létezik, melyek elérhetőek a PCB saját dokumentációjában.

Az ESP modulról itt olvasható:   
esp32-S3-devkit-C1 44 pins https://randomnerdtutorials.com/esp32-s3-devkitc-pinout-guide 

## Nevnapok megjelenitese:
A program képes megjeleníteni a HU, PL, NL, GR, DE, SK, CZ, UA nyelvű névnapokat.
- A myoptions.h fájlban az alábbi paranccsal állíthatod be a megjelenítendő névnapokat.   
```cpp
#define NAMEDAYS_FILE HU   
```
A névnapok tárolása az alábbi fájlokban történik.

      VTomRadio/local/namedays/namedays_HU.h
      VTomRadio/local/namedays/namedays_PL.h
      VTomRadio/local/namedays/namedays_GR.h
      VTomRadio/local/namedays/namedays_CZ.h
      VTomRadio/local/namedays/namedays_SK.h
      VTomRadio/local/namedays/namedays_DE.h
      VTomRadio/local/namedays/namedays_NL.h
      VTomRadio/local/namedays/namedays_UA.h

Ha más nyelven szeretnéd használni vedd fel velem a kapcsolatot.

A névnapok megjelenítése a WEB-es felületen kikapcsolható options/ SYSTEM-> Nameday gombbal. 
Bluetooth-bemeneten kívül a bitrate widget bekapcsolt névnap esetén vízszintes,
kikapcsolva négyzetes. Bluetooth-bemenetnél mindig vízszintes, Bluetooth-jellel
és a jelentett kodek nevével.

## Hangerogorbe (Volume Curve) beallitasa 
A program lehetőséget biztosít a hangerő 0 - 21 értékeinek személyreszabására a VOLUME CURVE funkcióval, amely lehetővé teszi minden hangerő állás személyreszabását -60 - 0 dB értékek között. A VOLUME CURVE beállítása a WEB UI-ban a hangszínszabályzó lenyitásánál a VOLUME CURVE... gombbal indítható.
Bővebben a hangerőgörbe működéséről a következő oldalon olvashatsz: [Hangerőgörbe (volume curve) működése](Doc/volcurve.md)

## PCB nyomtatott aramkor:
- A PCB nyomtatott áramkörök a VTom Radio projekthez készültek. Az összeállításhoz szükséges leírásokat, kapcsolási rajzot, alkatrészlistát és a nyomtatott áramkör tervrajzát verziótól függően a PCB mappában találod.  
 [PCB_2026_06_21](PCB/PCB_2026_06_21/readme.md)  
 [PCB_2026_11_07-12_10](PCB/PCB_2026_11_07-12_10/readme.md) (Bluetooth funkcióval!)

## 3D nyomtatasi tervek
- IPS 4.0 Inch, SPI, ILI9488 Factory TFT LCD 480*320, 14 Pin Electronic Board  
(SPI resistive touch XPT2046) https://www.aliexpress.com/item/1005006287831546.html
   - 3D nyomtatási terv --> https://www.printables.com/model/1489380-yoradio-case-for-ips-40-inch-ili9488-tft-lcd-48032
- IPS 3.5 Inch, SPI 14 pin Full View Angle 480*320 displays
   - ILI9488 480x320 felbontású SPI LCD (SPI resistive touch XPT2046) https://www.aliexpress.com/item/1005007789737257.html 
   - ST7796 480x320 felbontású SPI LCD (I2C capacitive touch FT6336) https://www.aliexpress.com/item/1005005995931721.html 
   - 3D nyomtatási terv --> https://www.printables.com/model/1621877-yoradio-case-for-ips-35-inch-spi-480320-capacitive

## Version history: 
### Ha támogatni szeretnéd a munkámat itt meghívhatsz egy kávéra!!!     
<a href="https://buymeacoffee.com/vtom">
    <img src="images/buymeacoffee.png" width="200">
</a>     

## v0.3.13
- FLAC dekódolás optimalizálása.

## v0.3.12
- LOGO font típusa beállítása a Bubblegum Sans-ra.
- A WEB UI betöltési folyamat optimalizálása.
- Képernyő felirat javítása a lejátszási listában.


## v0.3.11
- Display görgetések javítása és optimalizálása.
## v0.3.10
- Bluetooth modul támogatás az alábbi verziókra:   
  - FSC-BT1058,V2.1.0,20260603   
  - FSC-BT1058,V2.1.2,20260923
## v0.3.9
- DLNA szerver beállítások és szerverek keresése átkerült a webes felületre a myoptions.h fájlból.
- DLNA kliensés szerver közötti válaszidők javítása.
- Görög névnaplista optimalizálása ([PR#31](https://github.com/VaraiTamas/VTomRadio/pull/31)) és mozgó ünnepnapok beépítése ([PR#32](https://github.com/VaraiTamas/VTomRadio/pull/32)). (by Antreas Mpokas)
## v0.3.8   
- **Időzóna:** az óra/perc eltolás helyett POSIX TZ szabály adja meg az időzónát, így a nyári és téli időszámítás közti váltás automatikus. A webes felületen előre beállított időzónák közül lehet választani, vagy saját szabályt megadni. A régi beállítások automatikusan átkerülnek az új formátumba (konfigurációs verzió: 12). Az RTC mostantól UTC időt tárol, és induláskor ebből áll be a rendszeróra. 
- **Hangakadás ellen:** nagyobb az I²S DMA-puffer (12 helyett 20 darab). Az audiopuffer valódi mutexet használ prioritásöröklődéssel. Ha minden hangszínszabályzó-sáv 0 dB, a szűrő kimarad. Az eseménysor szálbiztos lett.
- **Magkiosztás és prioritások:** a hangdekódolás a 0-s, a kijelző és az Arduino főciklus az 1-es magon fut, azonos prioritással. Ettől a FLAC dekódolása nem lassítja a kijelzőt. A Bluetooth-továbbítás feladata külön magon fut a dekódertől.
- **WebSocket:** ha egy kliens küldési sora megtelik, a szerver lezárja annak kapcsolatát. Javítva lett a bontó üzenet (close frame) feldolgozása is.
- **Egyéb:** az SD-kártyán az .ogg és .opus fájlok is bekerülnek a lejátszási listába, és javítva lett a kiterjesztés-ellenőrzés. Bluetooth-bemenetnél ugyanaz a cím nem küld újabb webes értesítést. 
- **IR távirányító:** ismétlési késleltetés a hangerőszabályzó gombokhoz (rövid megnyomás = egy lépés) (by Maciej Bednarski)

## v0.3.7
- Képernyőkép mentésének lehetősége a webes felületen. 
## v0.3.6
- TLS pufferek a PSRAM-ban kerülnek, ha van lehetőség. https kapcsolat esetén a memóriahatékonyság javul. (by Maciej Bednarski)
- Audio task stack 6144 a 3500 helyett. Most mivel a TLS pufferek a PSRAM-ban vannak, így van lehetőség a növelésre. (by Maciej Bednarski)
- Új IR gomb IR_MUTE(azonosító: 21). Az IR rögzítőben a POWER melletti üres helyen található, így a többi gombhoz hasonlóan betanítható. (by Maciej Bednarski)
Első megnyomás: a hangerő tárolásra kerül és 0-ra állítódik. Második megnyomás: a tárolt hangerő visszaáll. A normál hangerő-változtatás (IR, kódoló, web) szintén befejezi a némítást.
A némított 0 nem kerül mentésre az EEPROM-ba, így kikapcsolás után a rádió normál hangerővel indul újra.
Némítás közben a lábléc hangerő widgetjében a hangszóró ikon át van húzva (a vol_hightéma színében), így egyértelmű, hogy némítva van, és nem csak 0 a hangerő.
- Egyes állomásszerverek nem válaszolnak, vagy hibás átirányítási ciklusba kerülnek, ami folyamatos újracsatlakozást és hangtalan lejátszást okozhat. (by Maciej Bednarski)
   - Közös, 6 próbálkozásos újracsatlakozási keret, amely a sikeres streamindításkor visszaáll.
   - A keret kimerülésekor „Állomás nem válaszol” hibaüzenet jelenik meg.
   - A fejlécvárakozás késleltetés nélküli ciklus helyett szabályozottan működik, és a kapcsolat lezárásakor azonnal megszakad.
- A CLOCK TTS egyes esetekben újraindulást okozott hiba javítása.
## v0.3.5   
- Időjárás átállítása OpenWeatherMap -ről Open-Meteo -ra    

Az OpenWeatherMap regisztrációt és API-kulcsot igényelt. Az Open-Meteo kulcs nélkül, sima HTTP-n elérhető, így a felhasználónak nem kell semmit beállítania a koordinátákon kívül.
## v0.3.4
- Bitrate widget villogás hibájának javítása.
- Wi-Fi minimum jel erősség alapértelmezett értéke -80 dBm.
- NTP -nevek feloldása javítva, így az SNTP-nek soha nincs függő DNS-lekérdezése.
## v0.3.3 (by Maciej Bednarski)
- Új frissítési képernyő megjelenítése (webes panel /webboard vagy ArduinoOTA) esetén
- RTC nélküli óra az időt a rendszerórából veszi.
- Alacsony hangpuffer figyelmeztetés: "!" a VU-mérő mellett
## v0.3.2
- Hibajavítás ahol a connectmedia.hu -ról származó sztrímek összeomlást okoztak. (by Maciej Bednarski)
- Hozzáadva a macedón nyelvi támogatás. (by Stefan Kostovski)
- Dátumformák bővítése.
- WEB mód lejátszási listája újrapróbálkozik HTTP-, hálózati-, timeout- és üres válasznál.
## v0.3.1
- Bluetooth kapcsolat saját hangerő kompenzációs beállítást kapott. Ez a funkció elérhető a Bluetooth menüben és a WEB UI -on is.
- Névnapokhoz hozzáadva EN angol és MK macedón nyelvek támogatása. (by Stefan Kostovski)
## v0.3.0   
- Új Bluetooth támogatás FSC-BT1058 modullal (by Simon Zsolt)
- Új Bluetooth szerkesztő a képernyőn és a WEB UI -on (bt.html).
- Megújult lejátszási lista egyszerre hét sort mutat, és fix vagy mozgó kurzoros módban is használható. (LVGL)
- Az encoder_1 gombjának dupla kattintása megnyitja a görgethető kártyás menüt. (LVGL)
   - Vissza a lejátszóhoz,
   - Forrásválasztás,
   - Bluetooth.
- Megújult forrásválasztó:. (LVGL)
   -  WEB rádió,
   -  SD kártya,
   -  DLNA,
   -  Bluetooth
- A lejátszó láblécében látszik az aktív forrás.
- A Bluetooth menükártyán LCD-n  és WEB UI -on is látható a
   - párosított eszköz neve
   - kodek
   - mintavételi frekvencia
   - jelerősség.
 - Kapcsolódás és bontás egy koppintással megy.
 - Új eszközt a + gombbal lehet keresni és párosítani.
 - Párosítás törlése megerősítéssel lehetséges.
 - Új Bluetooth jelzés a kijelzőn, a Wi-Fi ikon előtt.
 - Bluetooth-bemenetnél a bitrate widget a bitrate helyett a kodek nevét mutatja.
- A kijelzőn megszűnt a WiFi RSSI kijelzés. A WEB UI -on továbbra is látható.
- Bővített témaszerkesztő
   - A témaszerkesztőben új blokkok: BT CARDS és BT WIDGET.
   - A korábbi témák továbbra is használhatók.
   - Új alapértelmezett téma fájlok a Custom_themes mappában (2026-11-27 v4)
- A 320×240-es kijelzőn az íves WiFi jel helyett új, öt oszlopos Wi-Fi jelerősség-jelző került be.
- Távirányító (IR)
   - az IRremoteESP8266 könyvtár helyett natív ESP IR kezelés került be. Gyorsabb, kisebb IR dekódolás, és kisebb lett a program mérete.
   - A régebben mentett IR kódok továbbra is működnek.
   - Az /ir.html tanítóoldal alsó sora most MENU · 0 · SRC. 
   - A MENU gomb a menüt, az SRC közvetlenül a forrásválasztót nyitja meg.
   - A forrásválasztóban a CH− és a CH+ lépteti a kijelölést, a PLAY / STOP választ.
- Az új kifejezések fordítása minden nyelvi fájlban frissültek (HU, EN, DE, PL, NL, SK, CZ, ES, GR, RU, UA, IT).
- A kijelzőn az IP cím helyén az SSID kijelzés kikapcsolható a WEB UI -on.
- Stabilabb memóriakezelés és javított webszerver-kezelés.
- A frissítés teljes FLASH törlést igényel.
## v0.2.7
- NEXTION kijelző támogatás megszűntetve.
## v0.2.6
- DLNA hibajavítás a fájllista összeállításnál.
## v0.2.5
- Playlist a böngésző gyorsítótárából olvasta az exportálandó adatokat és nem a fizikai fájlt exportálta, hiba javítása.   

## v0.2.4   
- DLNA: mostantól a lejátszási lista összeállításánál a zenefájlokat a fájlok előtt megjelenő jelölőnégyzettel lehet kiválasztani.  
- A kijelölt számokból új lista építése vagy meglévőhöz fűzése lehetséges.  
- A DLNA lista törlésének lehetősége a lista összeállító mező jobb szélén elhelyezett kuka ikonra kattintva érhető el.  
- Megújult DLNA weboldal és megbízhatóbb listafrissítés (gyorsítótár nélkül).

## v0.2.3
- Új funkció. Az enkoder dupla kattintásra a forrásválasztás menüből történik és a WEB UI-ban is elérhető.
- Az intelligens hálózatválasztás továbbfejlesztve, stabilabb csatlakozás érhető el.
- DLNA kapcsolódás hibáinak javítása és a DLNA lejátszási lista forrásként választható a WEB Radio és az SD módnál megszokott módon.
- Kisebb hibajavítások és optimalizálások

## v0.2.2
- Hálózatvesztés esetén az IP cím helyén megjelenik a "Scan WiFi..." üzenet, miközben új hálózatot keres.
- Kapcsolódás után 5 másodperces váltással jelenik meg az IP cím és az SSID az IP mezőben.
## v0.2.1
- Az inteligens hálózatválasztás több időt kapott a csatlakozáshoz, így nem indul feleslegesen AP módban.
- Az intelligens Wi-Fi indítás soha nem csatlakozik rejtett SSID-khez hiba javítva. https://github.com/VaraiTamas/VTomRadio/issues/18
## v0.2.0
   - Intelligens Wi-Fi hálózatválasztás és automatikus újracsatlakozás implementálva.
- A minimum jelerősség (wifiMinRssi) beállítása a webes felületen elérhető.
- Támogatás nyílt (jelszó nélküli) Wi-Fi hálózatokhoz.
- Bővebben a Wi-Fi beállításokról a következő oldalon olvashatsz: [Doc/wifi.md](Doc/wifi.md)
- Smart start bizonytalan működésének javítása.    
Teljes újratelepítés szükséges!!!
## v0.1.15
- SD módból WEB radióra váltásnál fagyás és újraindulási hiba javítása.

## v0.1.14 (by Botfai Tibor)
- A LittleFS-SPIFFS Partition Manager program frissítése a v0.6.0 verzióra, amely lehetővé teszi a rádió fájlrendszerének kezelését WiFi karbantartó protokollon keresztül. Ezen program a továbbiakban SOROS PORTON keresztül nem működik!  
A program a VTomRadio/LittleFS_manager mappában található.  
Bővebben a programról a következő oldalon olvashatsz: [LittleFS-SPIFFS Partition Manager v0.6.0](LittleFS_manager/Readme.md)
## v0.1.13  

- Téma szerkesztőben a VU_PEAK és a PRST_FAV_INACTIVE beállítások hozzáadása.
- Új téma hozzáadása: 
  ```
  Custom_themes\VTom_Vintage_amber.csv
  ```
## v0.1.12
- Smart Start indítási hiba javítása.  
Mostantól a program csak a WEB UI-ban beállított "Smart Start" állapotot veszi figyelembe, az utolsó állapotot nem menti el.  
- SK névnapok hozzáadva. (by Pali Pal)
- ST7789 kijelző támogatás hozzáadva. (by Marek Zettík)

## v0.1.11  
- A LovyanGFX könyvtár SPI busz sebességének csökkentése a kijelző stabilitásának javítása érdekében.    
A nagyfrekvenciás SPI busz megköveteli a megfelelő minőségű vezetékelést, különben a kijelzőn hibás képet jelenít meg. A LovyanGFX könyvtárban a SPI busz sebessége 40 MHz, ami sok esetben túl gyors lehet a megépített hardverhez. A myoptions.h fájlban a következő sorokkal csökkenthető a sebesség 30 MHz-re, ami stabilabb működést eredményezhet. 
Amennyiben a kijelző stabilan működik, akkor a myoptions.h fájlban a következő sorokat hagyd kikommentelve, így a LovyanGFX könyvtár az eredeti sebességgel fog működni. 
```
/*----- LovyanGFX SPI bus speed -----*/
/* Usable values ​​are 24, 26, 28, 30, 32, 36 MHz */
// #  define LGFX_LCD_FREQ_WRITE 30000000             // original: 40000000
// #  define LGFX_LCD_FREQ_READ  10000000             // original: 16000000
// #  define LGFX_TOUCH_SPI_FREQ   800000             // original: 2500000
```   

## v0.1.10
- Hangszínszabályzó balance jobb és bal csatorna fordított működésének javítása.
- Képernyő forgatás beállítása a myoptions.h fájlban, ha szükséges.
```
/*----- SCREEN ROTATION -----*/
#define DEFAULT_SCREEN_ROTATION 3  /* 0-3 */
```

## v0.1.9 (by Marek Zettík)
- Cseh nyelvi támogatás és névnapok hozzáadva. 
## v0.1.8
- I2S audio könyvtár frissítése V3.4.7g-re. https://github.com/schreibfaul1/ESP32-audioI2S
- A VOLUME CURVE beállításánál a hangerő 0 - 21 értékeihez tartozó dB értékek összehangolása az audioI2S könyvtárral.   
 Leírás a következő oldalon olvasható: [Hangerőgörbe (volume curve) működése](Doc/volcurve.md)  


## v0.1.7
- Az ébresztés funkció módosítása az ESP32 WROVER modulhoz.    
   ESP32 WROVER modulnál csak egy ébresztési pin állítható be. Például:
   ```cpp
   #define WAKE_PIN1 ENC_BTNB
   ```   

   ESP32-S3 modulnál két ébresztési pin állítható be. Például:
   ```cpp
   #define WAKE_PIN1 IR_PIN
   #define WAKE_PIN2 ENC_BTNB
   ```
## v0.1.6   
- A POWER LED bekapcsolás idejének változtatása.      
    [A PCB verzio: 206.06.21 együttműködéséhez.](PCB/PCB_2026_06_21/readme.md)
## v0.1.5
- ILI9341 kijelző támogatás hozzáadása. Ez a kijelző 320x240 felbontású, így a megjelenítés kissé módosult, de a program többi része változatlan maradt. (by Scott Barber)
### v0.1.4
- A hangerő 0 - 21 értékeinek személyreszabása érdekében bevezetésre került a VOLUME CURVE, amely lehtővé teszi minden hangerő állás személyreszabását -60 - 0 dB értékek között. A VOLUME CURVE beállítása a WEB UI-ban a hangszínszabályzó lenyitásánál a VOLUME CURVE... gombbal indítható. 
Teljes FLASH memória törlése és a data/ mappa feltöltése szükséges!!
### v0.1.3
- Az óra megjelenítésénén egy számjegy esetén ne jelenjen meg előtte a nulla javítás és a másodperc középreigazítása minden fontnál.
### v0.1.2
- SD kártya módban a képernyő fagyás hibájának javítása. Mostantól a myoptions.h fájlban az SD modot így kell beállítani.
```cpp
/*----- SD CARD -----*/
 #define SDC_CS     18
 #define SD_SPIPINS 12, 13, 11, SDC_CS  // SCK, MISO, MOSI, CS
 ```
- Az RSSI kijelzésénél a villogás hibajának javítása.
- A VU kijelzésnél az L R jelzés hibájának javítása.
### v0.1.1, v0.1.1a
- Csatornaváltásnál a kijelzőn megjelenő hibák javítása.
### v0.1.0
- Első stabil kiadás.   
   Kizárólag az alábbi kijelzők támogatottak:   
   - ILI9488 480x320 felbontású SPI LCD
   - ST7796 480x320 felbontású SPI LCD
### v0.0.10
- A WEB UI-hoz hozzáadva az IR Recorder CSV export és import funkció
- LittleFS-SPIFFS Partition Manager v0.4.0 program hozzáadva. (by Botfai Tibor)  
   [Bővebben itt olvasható.](LittleFS_manager\Readme.md)
- A kijelző óra fontjai bővültek az Android fonttal
- Stabilítási javítások a WEB UI-ban
### v0.0.9
- Kijelző stabilítási javítások, optimalizálás.
- Theme editor használata során ESP32 összeomlásának javítása.
- A data/images könyvtárból kikerültek a wifi ikonok, így a program maga rajzolja ki a megfelelő ikonokat a wifi jel erősségének megfelelően. Ha valaki ragaszkodik a régi ikonokhoz, akkor a data/images könyvtárba visszahelyezheti őket, de azokon a téma editor nem változtatja a színeket. Az ikonok megtalálhatóak az /images mappában.
### v0.0.8 (by Andrzej Jaroszuk)
- DIM állapotváltások javítása
- Képernyőmaradványok javítása a kijelzőn
- IR PLAY/STOP gombok működésének javítása
- Óra megjelenítésének javítása frissítési hibák javítása
### v0.0.7
- LittleFS-SPIFFS_Partition_Manager_v0.3.4 program hozzáadva. (by Botfai Tibor)
- "Serial LittleFS maintance mode" kapcsolása átkerült a WEB UI-ba. Kikapcsolása 4 másodpercel rövidíti a bootolási időt, ha nincs rá szükség.
### v0.0.6 (by Andrzej Jaroszuk)
- Bitrate text betöltési idejének javítása a kijelzőn és a WEB UI-n. (by Andrzej Jaroszuk)
### v0.0.5
- I2S audio könyvtár frissítése V3.4.5-re. https://github.com/schreibfaul1/ESP32-audioI2S
- Induláskor a kijelző fényereje fokozatosan növekszik a beállított értékig (fade in effekt).
- #define USE_SERIAL_LITTLEFS  // Enable Serial LittleFS for maintenance mode (Botfai Tibor)
### v0.0.4
- Custom_themes könyvtár hozzáadása az eredeti téma mellett, egyedi témák tárolásához.
   - MB_fallout3_pipboy_2026-05-08.csv  (by Maciej Bednarski)
   - MB_monochrome_oled_2026-05-08.csv  (by Maciej Bednarski)
- #define IR_NEC_ONLY  // Build only NEC decoder sources from IRremoteESP8266 (faster/smaller build)
- Heapbar túlfutása a kijelzőn, javítva.
### v0.0.3 
- Képernyővédő módban az óra kifutott a kijelzőről, javítva.
- Képernyőmódból visszatérve az óra nem ment vissza a helyére, javítva.
### v0.0.2
- ST7796 kijelző támogatás hozzáadása.
- Kijelző és érintőképernyő meghajtó módosítása.
- WI-FI widget color témájának módosítása.
- Optimalizálás és kisebb hibajavítások.


### Ha támogatni szeretnéd a munkámat itt meghívhatsz egy kávéra!!!     
<a href="https://buymeacoffee.com/vtom">
    <img src="images/buymeacoffee.png" width="200">
</a>
