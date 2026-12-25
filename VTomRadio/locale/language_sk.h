#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off

const char mon[] PROGMEM = "po";
const char tue[] PROGMEM = "ut";
const char wed[] PROGMEM = "st";
const char thu[] PROGMEM = "štt";
const char fri[] PROGMEM = "pi";
const char sat[] PROGMEM = "so";
const char sun[] PROGMEM = "ne";

const char monf[] PROGMEM = "pondelok";
const char tuef[] PROGMEM = "utorok";
const char wedf[] PROGMEM = "streda";
const char thuf[] PROGMEM = "štvrtok";
const char frif[] PROGMEM = "piatok";
const char satf[] PROGMEM = "sobota";
const char sunf[] PROGMEM = "nedeľa";

const char jan[] PROGMEM = "január";
const char feb[] PROGMEM = "február";
const char mar[] PROGMEM = "marec";
const char apr[] PROGMEM = "apríl";
const char may[] PROGMEM = "máj";
const char jun[] PROGMEM = "jún";
const char jul[] PROGMEM = "júl";
const char aug[] PROGMEM = "august";
const char sep[] PROGMEM = "september";
const char octt[] PROGMEM = "október";
const char nov[] PROGMEM = "november";
const char decc[] PROGMEM = "december";

const char wn_N[]      PROGMEM = "SEV";
const char wn_NNE[]    PROGMEM = "SSV";
const char wn_NE[]     PROGMEM = "SV";
const char wn_ENE[]    PROGMEM = "VSV";
const char wn_E[]      PROGMEM = "V";
const char wn_ESE[]    PROGMEM = "VVJ";
const char wn_SE[]     PROGMEM = "JV";
const char wn_SSE[]    PROGMEM = "JJV";
const char wn_S[]      PROGMEM = "JUH";
const char wn_SSW[]    PROGMEM = "JJZ";
const char wn_SW[]     PROGMEM = "JZ";
const char wn_WSW[]    PROGMEM = "ZJZ";
const char wn_W[]      PROGMEM = "ZAP";
const char wn_WNW[]    PROGMEM = "ZSZ";
const char wn_NW[]     PROGMEM = "SZ";
const char wn_NNW[]    PROGMEM = "SSZ";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[pripravené]";
const char  const_PlStopped[]    PROGMEM = "[zastavené]";
const char  const_PlConnect[]    PROGMEM = "--> pripája sa";
const char  const_DlgVolume[]    PROGMEM = "hlasitosť";
const char    const_DlgLost[]    PROGMEM = "* stratený signál *";
const char  const_DlgUpdate[]    PROGMEM = "* obnova *";
const char const_UpdTitle[] PROGMEM = "AKTUALIZÁCIA"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Firmvér"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Súborový systém"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Nevypínajte napájanie!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Hotovo, reštart..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Chyba aktualizácie!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Skúste to znova"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "INDEX SD";

const char        apNameTxt[]    PROGMEM = "Nazov AP";
const char        apPassTxt[]    PROGMEM = "HESLO";
const char       bootstrFmt[]    PROGMEM = "Pripája sa %s";
const char        apSettFmt[]    PROGMEM = "Stránka s nastaveniami: HTTP://%s/";
// clang-format on
#ifdef WEATHER_FMT_SHORT
const char weatherFmt[] PROGMEM = "%.1f°C  \007  %d hPa  \007  %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "km/h"
    #else
      #define WIND_UNIT "m/s"
    #endif
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 pocitová: %.1f°C \007 Tlak: %d hPa \007 Vlhkosť: %d%% \007 Vietor: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 Tlak: %d hPa \007 vlhkosť: %d%%";
  #endif
#endif
// clang-format off
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"jasno", "prevažne jasno", "polooblačno", "zamračené", "hmla", "mrholenie", "mrznúce mrholenie", "slabý dážď", "dážď", "silný dážď", "mrznúci dážď", "slabé sneženie", "sneženie", "silné sneženie", "snehové zrná", "dažďové prehánky", "snehové prehánky", "búrka", "búrka s krupobitím"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Stanice";
const char const_Playlist[] PROGMEM = "Zoznam skladieb";
const char const_InputSelect[] PROGMEM = "Výber zdroja";
const char const_InputWeb[] PROGMEM = "WEB rádio";
const char const_InputSd[] PROGMEM = "SD karta";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "otočiť";
const char const_PlSelect[] PROGMEM = "výber";
const char const_PlPress[] PROGMEM = "stlačiť";
const char const_PlPlay[] PROGMEM = "prehrať";
const char const_PlOpen[] PROGMEM = "otvoriť";
const char const_MenuTitle[] PROGMEM = "Menu";
const char const_MenuBack[] PROGMEM = "Späť";
const char const_MenuBackSub[] PROGMEM = "k prehrávaču";
const char const_MenuSource[] PROGMEM = "Zdroj";
const char const_MenuSourceSub[] PROGMEM = "vstup";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "bezdrôtovo";
const char const_BtConnect[] PROGMEM = "pripojiť";
const char const_BtVolume[] PROGMEM = "BT hlasitosť:";
const char const_BtConnected[] PROGMEM = "Pripojené";
const char const_BtNoDevices[] PROGMEM = "Žiadne spárované zariadenia";
const char const_BtBusy[] PROGMEM = "Počkajte";
const char const_BtInputMode[] PROGMEM = "Vstupný režim";
const char const_BtPaired[] PROGMEM = "Spárované";
const char const_BtForgetConfirm[] PROGMEM = "Odstrániť párovanie zariadenia?";
const char const_BtDisconnectFirst[] PROGMEM = "Pred odstránením zariadenie odpojte.";
const char const_BtForgetFailed[] PROGMEM = "Odstránenie zlyhalo. Skúste znova.";
const char const_BtScan[] PROGMEM = "Hľadať";
const char const_BtNoResults[] PROGMEM = "Žiadne nové zariadenia";
const char const_BtScanUnavailable[] PROGMEM = "Zapnite BT výstup a odpojte zariadenie.";
const char const_BtOperationFailed[] PROGMEM = "Akcia zlyhala. Skúste znova.";
const char const_BtConnecting[] PROGMEM = "Pripájanie...";
const char const_PlHold[] PROGMEM = "podržať";
const char const_PlBack[] PROGMEM = "späť";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Priradené";
const char prstDeleted[]      PROGMEM = "Preset zmazaný";
const char prstNoUrl[]        PROGMEM = "Bez URL";
const char prstEmptyPreset[]  PROGMEM = "Prázdny preset";
const char prstPlay[]         PROGMEM = "Prehrať";
const char prstSave[]         PROGMEM = "Uložiť";
const char prstDel[]          PROGMEM = "Zmazať";
const char prstSpace[]        PROGMEM = "Medzera";
const char prstCancel[]       PROGMEM = "Zrušiť";
const char prstOk[]           PROGMEM = "OK";

#endif
