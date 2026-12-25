#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off
const char mon[] PROGMEM = "hé";
const char tue[] PROGMEM = "ke";
const char wed[] PROGMEM = "sz";
const char thu[] PROGMEM = "cs";
const char fri[] PROGMEM = "pé";
const char sat[] PROGMEM = "SZ";
const char sun[] PROGMEM = "VA";

const char monf[] PROGMEM = "hétfő";
const char tuef[] PROGMEM = "kedd";
const char wedf[] PROGMEM = "szerda";
const char thuf[] PROGMEM = "csütörtök";
const char frif[] PROGMEM = "péntek";
const char satf[] PROGMEM = "szombat";
const char sunf[] PROGMEM = "vasárnap";

const char jan[] PROGMEM = "január";
const char feb[] PROGMEM = "február";
const char mar[] PROGMEM = "március";
const char apr[] PROGMEM = "április";
const char may[] PROGMEM = "május";
const char jun[] PROGMEM = "június";
const char jul[] PROGMEM = "július";
const char aug[] PROGMEM = "augusztus";
const char sep[] PROGMEM = "szeptember";
const char octc[] PROGMEM = "október";
const char nov[] PROGMEM = "november";
const char decc[] PROGMEM = "december";

const char wn_N[] PROGMEM = "észak";
const char wn_NNE[] PROGMEM = "észak-északkelet";
const char wn_NE[] PROGMEM = "északkelet";
const char wn_ENE[] PROGMEM = "kelet-északkelet";
const char wn_E[] PROGMEM = "kelet";
const char wn_ESE[] PROGMEM = "kelet-délkelet";
const char wn_SE[] PROGMEM = "délkelet";
const char wn_SSE[] PROGMEM = "délkelet-dél";
const char wn_S[] PROGMEM = "dél";
const char wn_SSW[] PROGMEM = "dél-délnyugat";
const char wn_SW[] PROGMEM = "délnyugat";
const char wn_WSW[] PROGMEM = "nyugat-délnyugat";
const char wn_W[] PROGMEM = "nyugat";
const char wn_WNW[] PROGMEM = "nyugat-északnyugat";
const char wn_NW[] PROGMEM = "északnyugat";
const char wn_NNW[] PROGMEM = "északnyugat-nyugat";

const char *const dow[] PROGMEM = {sun, mon, tue, wed, thu, fri, sat};
const char *const dowf[] PROGMEM = {sunf, monf, tuef, wedf, thuf, frif, satf};
const char *const mnths[] PROGMEM = {jan, feb, mar, apr, may, jun, jul, aug, sep, octc, nov, decc};
const char *const wind[] PROGMEM = {wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N};

const char const_PlReady[] PROGMEM = "[kész]";
const char const_PlStopped[] PROGMEM = "[stop]";
const char const_PlConnect[] PROGMEM = "";
const char const_DlgVolume[] PROGMEM = "Hangerő";
const char const_DlgLost[] PROGMEM = "* LESZAKADT *";
const char const_DlgUpdate[] PROGMEM = "* FRISSÍTÉS *";
const char const_UpdTitle[] PROGMEM = "FRISSÍTÉS"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Firmware"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Fájlrendszer"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Ne kapcsold ki!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Kész, újraindítás..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Frissítési hiba!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Próbáld újra"; // (MB) update screen
const char const_getWeather[] PROGMEM = "";
const char const_waitForSD[] PROGMEM = "INDEX SD";

const char apNameTxt[] PROGMEM = "WiFi AP";
const char apPassTxt[] PROGMEM = "Jelszo";
const char bootstrFmt[] PROGMEM = "Csatlakozas: %s";
const char apSettFmt[] PROGMEM = "A radio elerhetosege: HTTP://%s/";
// clang-format on
#ifdef WEATHER_FMT_SHORT
const char weatherFmt[] PROGMEM ="%.1f°C \007 %d hPa \007 %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "km/h"
    #else
      #define WIND_UNIT "m/s"
    #endif
const char weatherFmt[] PROGMEM =
  "%s, %.1f°C \007 hőérzet: %.1f°C \007 légnyomás: %d hPa \007 páratartalom: %d%% \007 szélsebesség: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 %d hPa \007 %d%%";
  #endif
#endif
// clang-format off
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"tiszta égbolt", "túlnyomóan derült", "részben felhős", "borult", "köd", "szitálás", "ónos szitálás", "enyhe eső", "eső", "heves eső", "ónos eső", "enyhe havazás", "havazás", "erős havazás", "hószemcsék", "záporok", "hózáporok", "zivatar", "zivatar jégesővel"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Állomások";
const char const_Playlist[] PROGMEM = "Lejátszási lista";
const char const_InputSelect[] PROGMEM = "Forrásválasztás";
const char const_InputWeb[] PROGMEM = "WEB rádió";
const char const_InputSd[] PROGMEM = "SD kártya";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "forgatás";
const char const_PlSelect[] PROGMEM = "választás";
const char const_PlPress[] PROGMEM = "nyomás";
const char const_PlPlay[] PROGMEM = "lejátszás";
const char const_PlOpen[] PROGMEM = "megnyitás";
const char const_MenuTitle[] PROGMEM = "Menü";
const char const_MenuBack[] PROGMEM = "Vissza";
const char const_MenuBackSub[] PROGMEM = "a lejátszóhoz";
const char const_MenuSource[] PROGMEM = "Forrás";
const char const_MenuSourceSub[] PROGMEM = "bemenet";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "vezeték nélkül";
const char const_BtConnect[] PROGMEM = "aktiválás";
const char const_BtVolume[] PROGMEM = "BT hangerő:";
const char const_BtConnected[] PROGMEM = "Csatlakoztatva";
const char const_BtNoDevices[] PROGMEM = "Nincs párosított eszköz";
const char const_BtBusy[] PROGMEM = "Kérem várjon";
const char const_BtInputMode[] PROGMEM = "Bemeneti mód";
const char const_BtPaired[] PROGMEM = "Párosítva";
const char const_BtForgetConfirm[] PROGMEM = "Törlöd az eszköz párosítását?";
const char const_BtDisconnectFirst[] PROGMEM = "Törlés előtt bontsd az eszköz kapcsolatát.";
const char const_BtForgetFailed[] PROGMEM = "A törlés nem sikerült. Próbáld újra.";
const char const_BtScan[] PROGMEM = "Keresés";
const char const_BtNoResults[] PROGMEM = "Nincs új eszköz";
const char const_BtScanUnavailable[] PROGMEM = "BT kimenet és bontott kapcsolat szükséges.";
const char const_BtOperationFailed[] PROGMEM = "Nem sikerült. Próbáld újra.";
const char const_BtConnecting[] PROGMEM = "Kapcsolódás...";
const char const_PlHold[] PROGMEM = "tartás";
const char const_PlBack[] PROGMEM = "vissza";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Hozzárendelve";
const char prstDeleted[]      PROGMEM = "Bejegyzés törölve";
const char prstNoUrl[]        PROGMEM = "Nincs URL";
const char prstEmptyPreset[]  PROGMEM = "Üres tárhely";
const char prstPlay[]         PROGMEM = "Lejátszás";
const char prstSave[]         PROGMEM = "Mentés";
const char prstDel[]          PROGMEM = "Törlés";
const char prstSpace[]        PROGMEM = "Szóköz";
const char prstCancel[]       PROGMEM = "Mégse";
const char prstOk[]           PROGMEM = "OK";

#endif
