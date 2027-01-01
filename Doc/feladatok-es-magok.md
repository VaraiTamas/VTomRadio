# VTomRadio – magok és FreeRTOS-prioritások

**Webrádiózás közben a 0-s mag dekódolja a hangot (4), az 1-es mag tölti a lejátszó bemeneti pufferét (1) és frissíti a kijelzőt (1).** A Wi-Fi-meghajtó és a TCP/IP-verem a 0-s magon dolgozik, de nem ezek olvassák be a streamet a lejátszó pufferébe.

Hatókör: az [esp32-s3-devkitc1-n16r8 build](../VTomRadio/platformio.ini) és a [jelenlegi projektbeállítások](../VTomRadio/myoptions.h). Ez a forrásból és az SDK konfigurációjából megállapított **alapprioritás és maghoz rendelés**, nem futásidejű CPU-terhelésmérés. Azonos magon a nagyobb számú *futásra kész* feladat élvez elsőbbséget. Azonos prioritás nem jelent garantált 50–50%-os CPU-elosztást.

## Alkalmazásfeladatok

| Mag | Prioritás | Feladat | Szerep, aktivitás |
|---:|---:|---|---|
| 0 | 4 | [`PeriodicTask`](../VTomRadio/src/audioI2S/Audio.cpp) | Az audiofeladat: olvas a bemeneti pufferből, dekódol, feldolgozza a PCM-mintákat és ír az I²S-kimenetre. Az [alapértelmezett mag](../VTomRadio/src/audioI2S/Audio.h) a főciklussal ellentétes. |
| 0 | 3 | [`async_tcp`](../VTomRadio/src/AsyncWebServer/AsyncTCP.cpp) | Az aszinkron TCP-szerver eseményei, például a webes kezelőfelület kérései. Nem a rádióstream pufferének töltője. [Mag és prioritás](../VTomRadio/src/AsyncWebServer/AsyncTCP.h). |
| 0 | 3 | [`syncTask`](../VTomRadio/src/core/timekeeper.cpp) | Idő- és időjárás-szinkronizálás; szükség szerint indul. |
| 0 | 3 | [`bt_i2s_bridge`, `bt_dac_bridge`](../VTomRadio/src/core/bluetooth.cpp) | A külső Bluetooth-modul I²S-bemeneti hídja és a DAC-kimeneti feladat, amikor a híd aktív. |
| 0 | 2 | [`bt_source_tone`](../VTomRadio/src/core/bluetooth.cpp) | Bluetooth teszthang; csak a teszthang indításakor. |
| 0 | 2 | [`dlna_worker`](../VTomRadio/src/dlna/dlna_worker.cpp) | A DLNA háttérmunkája; nem a normál webrádió dekódolója. |
| 0 | 0 | [`searchWiFi`](../VTomRadio/src/core/network.cpp) | Háttérbeli Wi-Fi-csatlakozás SD-módú indításkor; sikertelenség esetén újrapróbálkozik. Nem a Wi-Fi-meghajtó. |
| 1 | 3 | [`bt_source_radio`](../VTomRadio/src/core/bluetooth.cpp) | Rádióhang továbbítása a Bluetooth-hangszóróra. A PCM-pufferből a modul I²S-kimenetét tölti, a dekódertől külön magon. |
| 1 | 1 | [`loopTask`](../VTomRadio/src/main.cpp) | Az Arduino főciklusa: hálózatkezelés, [lejátszóparancsok és `Audio::loop()`](../VTomRadio/src/core/player.cpp), streamolvasás és puffertöltés, kezelőszervek; bekapcsolt funkciótól függően OTA és BT-vezérlés is. |
| 1 | 1 | [`DspTask`](../VTomRadio/src/core/display.cpp) | Kijelző, görgetés, VU kirajzolása, LVGL-frissítés és a kijelzőhöz kapcsolódó bemenetkezelés. A ciklus végén 30 ms-ot vár; ez nem garantált képkockaidő. Alapbeállításban innen fut a `netserver.loop()` is. |

A `timekeeper.loop0()` és `loop1()` **függvénynevek, nem maghozzárendelések**: az előbbit a `DspTask`, az utóbbit a `loopTask` hívja. Ebben a buildben tehát **mindkettő az 1-es magon** fut. A külön indított `syncTask` viszont a 0-son.

## A webes lejátszás szempontjából fontos rendszerfeladatok

| Mag | Prioritás | Feladat |
|---|---:|---|
| 0 | 23 | Wi-Fi-meghajtó |
| 0 | 22 | `esp_timer` – nagy felbontású időzítők feladatból futó visszahívásai |
| 0 | 20 | `sys_evt` – ESP-IDF alapértelmezett rendszeresemény-ciklusa |
| 0 | 18 | lwIP TCP/IP-feladat – **ebben a buildben** a 0-s maghoz kötve |
| 1 | 19 | `arduino_events` – az Arduino hálózati eseménykezelője; nem azonos a `loopTask` feladattal |
| Nincs rögzítve | 1 | `Tmr Svc` – FreeRTOS szoftveres időzítők; nem azonos az `esp_timer` feladattal |
| 0 és 1 | 0 | Magonként egy üresjárati feladat |

Forrás: [ESP-IDF 5.5.2 rendszerfeladatok](https://docs.espressif.com/projects/esp-idf/en/v5.5.2/esp32s3/api-guides/performance/speed.html#built-in-task-priorities), a buildhez telepített `esp32s3/qio_opi/include/sdkconfig.h`, az Arduino `cores/esp32/main.cpp` és `libraries/Network/src/NetworkEvents.cpp`. A táblázat nem sorol fel minden átmeneti SDK-feladatot. Az I²S DMA hardver, a tick-mintavétel pedig megszakításban fut: egyiknek sincs külön FreeRTOS-feladatprioritása.

## Hogyan olvasd a FLAC-naplót?

Az `audio flow`, `audio timing` és `audio wake` sorok alapból ki vannak kapcsolva. Ha szükséged van rájuk, a [myoptions.h](../VTomRadio/myoptions.h) fájlban vedd ki a `//` jelet a `#define AUDIO_TIMING_LOG` elől, majd fordítsd újra és töltsd fel a firmware-t. A kapcsoló nem érinti az I²S-hibákat és a `STOP from` naplót.

Bekapcsolt kapcsolóval az `audio flow` sor lejátszás közben 10 másodpercenként mindig megjelenik (az `audio timing` csak akkor, ha az időzítés a DMA-puffer 60%-a fölé ér):

- `in`: a pufferbe írt adatfolyam kbit/s-ban; `out X of Y ms`: ennyi ms hangot írt ki az I²S az Y ms-os ablakban.
- `decode`, `proc`: a dekódolás, illetve a hangerő/VU/EQ és a BT-hook által foglalt idő az ablak százalékában. Ez a 0-s magon mért falióra-idő, a magasabb prioritású feladatok elvett ideje is benne van.
- `buffer A..B KB`: a bemeneti puffer legkisebb és legnagyobb töltöttsége; `starved`, `underruns`: bemenethiány miatt kihagyott dekódolási körök, illetve a DMA-puffernél hosszabb írási szünetek száma. Állomásváltáskor maga a váltás is egy alulcsordulásnak számít.
- `loop gap`, `read max`, `net gap`: a leghosszabb szünet két `processWebStream()` hívás között, a leghosszabb `audioFileRead()` (TLS-sel együtt), illetve a leghosszabb idő új adat nélkül.

Értelmezés:

- **Magas `starved`, rövid `task wake`:** a dekóder fut, de nincs elég olvasható bemenet. A FLAC-útvonal 65 535 bájtos olvasási küszöbe miatt ez már 52–54 KiB-os puffernél is előfordulhat. Ezért a FLAC-stream a lejátszás előtt e fölé még kb. 1 s adatot pufferel (az `icy-br` alapján, ennek hiányában 192 KiB-ot), mert a valós idejű, kezdeti löket nélkül küldő szervereknél (pl. 2 Mbit/s-os Radio X) különben nincs tartalék. Az 1-es magon a kijelző és a puffertöltés osztozik, de a számláló önmagában nem különíti el a lassú hálózatot a késve kiszolgált olvasástól; ehhez az `audio flow` `in`, `loop gap` és `net gap` értékeit nézd.
- **`starved 0`, hosszú `task wake`:** volt bemenet; a dekódolás ütemezését és az I²S-írások közti szünetet érdemes nézni. Az `audio wake` a mintavétel helyét és az ott látott feladatot jelzi, nem CPU-kihasználtsági százalékot.
- **Váratlan STOP:** az alulcsordulás nem azonos a leállítási kéréssel. A `STOP from` sor a leállítást kezdeményező kódhelyet mutatja.
