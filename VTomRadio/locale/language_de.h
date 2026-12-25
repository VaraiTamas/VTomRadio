#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"

const char mon[] PROGMEM = "Mo";
const char tue[] PROGMEM = "Di";
const char wed[] PROGMEM = "Mi";
const char thu[] PROGMEM = "Do";
const char fri[] PROGMEM = "Fr";
const char sat[] PROGMEM = "Sa";
const char sun[] PROGMEM = "So";

const char monf[] PROGMEM = "Montag";
const char tuef[] PROGMEM = "Dienstag";
const char wedf[] PROGMEM = "Mittwoch";
const char thuf[] PROGMEM = "Donnerstag";
const char frif[] PROGMEM = "Freitag";
const char satf[] PROGMEM = "Samstag";
const char sunf[] PROGMEM = "Sonntag";

const char jan[] PROGMEM = "Januar";
const char feb[] PROGMEM = "Februar";
const char mar[] PROGMEM = "März";
const char apr[] PROGMEM = "April";
const char may[] PROGMEM = "Mai";
const char jun[] PROGMEM = "Juni";
const char jul[] PROGMEM = "Juli";
const char aug[] PROGMEM = "August";
const char sep[] PROGMEM = "September";
const char octt[] PROGMEM = "Oktober";
const char nov[] PROGMEM = "November";
const char decc[] PROGMEM = "Dezember";

const char wn_N[] PROGMEM = "NORD";
const char wn_NNE[] PROGMEM = "NNO";
const char wn_NE[] PROGMEM = "NO";
const char wn_ENE[] PROGMEM = "ONO";
const char wn_E[] PROGMEM = "OST";
const char wn_ESE[] PROGMEM = "OSO";
const char wn_SE[] PROGMEM = "SO";
const char wn_SSE[] PROGMEM = "SSO";
const char wn_S[] PROGMEM = "SÜD";
const char wn_SSW[] PROGMEM = "SSW";
const char wn_SW[] PROGMEM = "SW";
const char wn_WSW[] PROGMEM = "WSW";
const char wn_W[] PROGMEM = "WEST";
const char wn_WNW[] PROGMEM = "WNW";
const char wn_NW[] PROGMEM = "NW";
const char wn_NNW[] PROGMEM = "NNW";

const char *const dow[] PROGMEM = {sun, mon, tue, wed, thu, fri, sat};
const char *const dowf[] PROGMEM = {sunf, monf, tuef, wedf, thuf, frif, satf};
const char *const mnths[] PROGMEM = {jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc};
const char *const wind[] PROGMEM = {wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N};

const char const_PlReady[] PROGMEM = "[bereit]";
const char const_PlStopped[] PROGMEM = "[gestoppt]";
const char const_PlConnect[] PROGMEM = "[verbinden]";
const char const_DlgVolume[] PROGMEM = "Lautstärke";
const char const_DlgLost[] PROGMEM = "* Signal verloren *";
const char const_DlgUpdate[] PROGMEM = "* Aktualisierung *";
const char const_UpdTitle[] PROGMEM = "AKTUALISIERUNG"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Firmware"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Dateisystem"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Nicht ausschalten!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Fertig, Neustart..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Update fehlgeschlagen!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Bitte erneut versuchen"; // (MB) update screen
const char const_getWeather[] PROGMEM = "";
const char const_waitForSD[] PROGMEM = "INDEX SD";

const char apNameTxt[] PROGMEM = "AP NAME";
const char apPassTxt[] PROGMEM = "PASSWORT";
const char bootstrFmt[] PROGMEM = "VERBINDEN %s";
const char apSettFmt[] PROGMEM = "SEITE MIT EINSTELLUNGEN: HTTP://%s/";

#ifdef WEATHER_FMT_SHORT  // Módosítás
const char weatherFmt[] PROGMEM = "%.1f°C  \007  %d hPa  \007  %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "km/h"
    #else
      #define WIND_UNIT "m/s"
    #endif
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 gefühlte Temperatur: %.1f°C \007 Druck: %d hPa \007 Luftfeuchtigkeit: %d%% \007 Wind: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 Druck: %d hPa \007 Luftfeuchtigkeit: %d%%";
  #endif
#endif
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"klarer Himmel", "überwiegend klar", "teilweise bewölkt", "bedeckt", "Nebel", "Nieselregen", "gefrierender Nieselregen", "leichter Regen", "Regen", "starker Regen", "gefrierender Regen", "leichter Schneefall", "Schneefall", "starker Schneefall", "Schneekörner", "Regenschauer", "Schneeschauer", "Gewitter", "Gewitter mit Hagel"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Sender";
const char const_Playlist[] PROGMEM = "Wiedergabeliste";
const char const_InputSelect[] PROGMEM = "Quellenauswahl";
const char const_InputWeb[] PROGMEM = "WEB-Radio";
const char const_InputSd[] PROGMEM = "SD-Karte";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "drehen";
const char const_PlSelect[] PROGMEM = "wählen";
const char const_PlPress[] PROGMEM = "drücken";
const char const_PlPlay[] PROGMEM = "abspielen";
const char const_PlOpen[] PROGMEM = "öffnen";
const char const_MenuTitle[] PROGMEM = "Menü";
const char const_MenuBack[] PROGMEM = "Zurück";
const char const_MenuBackSub[] PROGMEM = "zum Player";
const char const_MenuSource[] PROGMEM = "Quelle";
const char const_MenuSourceSub[] PROGMEM = "Eingang";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "drahtlos";
const char const_BtConnect[] PROGMEM = "verbinden";
const char const_BtVolume[] PROGMEM = "BT-Lautstärke:";
const char const_BtConnected[] PROGMEM = "Verbunden";
const char const_BtNoDevices[] PROGMEM = "Keine gekoppelten Geräte";
const char const_BtBusy[] PROGMEM = "Bitte warten";
const char const_BtInputMode[] PROGMEM = "Eingangsmodus";
const char const_BtPaired[] PROGMEM = "Gekoppelt";
const char const_BtForgetConfirm[] PROGMEM = "Kopplung dieses Geräts entfernen?";
const char const_BtDisconnectFirst[] PROGMEM = "Gerät vor dem Entfernen trennen.";
const char const_BtForgetFailed[] PROGMEM = "Entfernen fehlgeschlagen. Erneut versuchen.";
const char const_BtScan[] PROGMEM = "Suchen";
const char const_BtNoResults[] PROGMEM = "Keine neuen Geräte";
const char const_BtScanUnavailable[] PROGMEM = "BT-Ausgabe aktivieren und Verbindung trennen.";
const char const_BtOperationFailed[] PROGMEM = "Fehlgeschlagen. Erneut versuchen.";
const char const_BtConnecting[] PROGMEM = "Verbinden...";
const char const_PlHold[] PROGMEM = "halten";
const char const_PlBack[] PROGMEM = "zurück";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Gespeichert";
const char prstDeleted[]      PROGMEM = "Preset gelöscht";
const char prstNoUrl[]        PROGMEM = "Keine URL";
const char prstEmptyPreset[]  PROGMEM = "Leer";
const char prstPlay[] PROGMEM = "Start";
const char prstSave[] PROGMEM = "Speichern";
const char prstDel[]  PROGMEM = "Löschen";
const char prstSpace[]  PROGMEM = "Leer";
const char prstCancel[] PROGMEM = "Abbruch";
const char prstOk[]     PROGMEM = "OK";

#endif
