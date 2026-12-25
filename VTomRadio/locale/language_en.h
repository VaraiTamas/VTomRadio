#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off
const char mon[] PROGMEM = "mo";
const char tue[] PROGMEM = "tu";
const char wed[] PROGMEM = "we";
const char thu[] PROGMEM = "th";
const char fri[] PROGMEM = "fr";
const char sat[] PROGMEM = "sa";
const char sun[] PROGMEM = "su";

const char monf[] PROGMEM = "monday";
const char tuef[] PROGMEM = "tuesday";
const char wedf[] PROGMEM = "wednesday";
const char thuf[] PROGMEM = "thursday";
const char frif[] PROGMEM = "friday";
const char satf[] PROGMEM = "saturday";
const char sunf[] PROGMEM = "sunday";

const char jan[] PROGMEM = "january";
const char feb[] PROGMEM = "february";
const char mar[] PROGMEM = "march";
const char apr[] PROGMEM = "april";
const char may[] PROGMEM = "may";
const char jun[] PROGMEM = "june";
const char jul[] PROGMEM = "july";
const char aug[] PROGMEM = "august";
const char sep[] PROGMEM = "september";
const char octt[] PROGMEM = "october";
const char nov[] PROGMEM = "november";
const char decc[] PROGMEM = "december";

const char wn_N[]      PROGMEM = "NORTH";
const char wn_NNE[]    PROGMEM = "NNE";
const char wn_NE[]     PROGMEM = "NE";
const char wn_ENE[]    PROGMEM = "ENE";
const char wn_E[]      PROGMEM = "EAST";
const char wn_ESE[]    PROGMEM = "ESE";
const char wn_SE[]     PROGMEM = "SE";
const char wn_SSE[]    PROGMEM = "SSE";
const char wn_S[]      PROGMEM = "SOUTH";
const char wn_SSW[]    PROGMEM = "SSW";
const char wn_SW[]     PROGMEM = "SW";
const char wn_WSW[]    PROGMEM = "WSW";
const char wn_W[]      PROGMEM = "WEST";
const char wn_WNW[]    PROGMEM = "WNW";
const char wn_NW[]     PROGMEM = "NW";
const char wn_NNW[]    PROGMEM = "NNW";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[ready]";
const char  const_PlStopped[]    PROGMEM = "[stopped]";
const char  const_PlConnect[]    PROGMEM = "[connecting]";
const char  const_DlgVolume[]    PROGMEM = "VOLUME";
const char    const_DlgLost[]    PROGMEM = "* LOST *";
const char  const_DlgUpdate[]    PROGMEM = "* UPDATING *";
const char const_UpdTitle[] PROGMEM = "UPDATE"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Firmware"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "File system"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Do not turn off the power!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Done, restarting..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Update failed!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Please try again"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "INDEX SD";

const char        apNameTxt[]    PROGMEM = "AP NAME";
const char        apPassTxt[]    PROGMEM = "PASSWORD";
const char       bootstrFmt[]    PROGMEM = "Trying to %s";
const char        apSettFmt[]    PROGMEM = "SETTINGS PAGE ON: HTTP://%s/";
// clang-format on
#ifdef WEATHER_FMT_SHORT  // Módosítás
const char weatherFmt[] PROGMEM = "%.1f°C  \007  %d hPa  \007  %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "km/h"
    #else
      #define WIND_UNIT "m/s"
    #endif
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 feels like: %.1f°C \007 pressure: %d hPa \007 humidity: %d%% \007 wind: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 pressure: %d hPa \007 humidity: %d%%";
  #endif
#endif
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"clear sky", "mainly clear", "partly cloudy", "overcast", "fog", "drizzle", "freezing drizzle", "light rain", "rain", "heavy rain", "freezing rain", "light snow", "snow", "heavy snow", "snow grains", "rain showers", "snow showers", "thunderstorm", "thunderstorm with hail"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Stations";
const char const_Playlist[] PROGMEM = "Playlist";
const char const_InputSelect[] PROGMEM = "Input select";
const char const_InputWeb[] PROGMEM = "WEB radio";
const char const_InputSd[] PROGMEM = "SD card";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "rotate";
const char const_PlSelect[] PROGMEM = "select";
const char const_PlPress[] PROGMEM = "press";
const char const_PlPlay[] PROGMEM = "play";
const char const_PlOpen[] PROGMEM = "open";
const char const_MenuTitle[] PROGMEM = "Menu";
const char const_MenuBack[] PROGMEM = "Back";
const char const_MenuBackSub[] PROGMEM = "to the player";
const char const_MenuSource[] PROGMEM = "Source";
const char const_MenuSourceSub[] PROGMEM = "input";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "wireless";
const char const_BtConnect[] PROGMEM = "connect";
const char const_BtVolume[] PROGMEM = "BT volume:";
const char const_BtConnected[] PROGMEM = "Connected";
const char const_BtNoDevices[] PROGMEM = "No paired devices";
const char const_BtBusy[] PROGMEM = "Please wait";
const char const_BtInputMode[] PROGMEM = "Input mode";
const char const_BtPaired[] PROGMEM = "Paired";
const char const_BtForgetConfirm[] PROGMEM = "Remove this device's pairing?";
const char const_BtDisconnectFirst[] PROGMEM = "Disconnect the device before removing its pairing.";
const char const_BtForgetFailed[] PROGMEM = "Removal failed. Please try again.";
const char const_BtScan[] PROGMEM = "Search";
const char const_BtNoResults[] PROGMEM = "No new devices";
const char const_BtScanUnavailable[] PROGMEM = "Enable BT output and disconnect first.";
const char const_BtOperationFailed[] PROGMEM = "Failed. Please try again.";
const char const_BtConnecting[] PROGMEM = "Connecting...";
const char const_PlHold[] PROGMEM = "hold";
const char const_PlBack[] PROGMEM = "back";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Assigned";
const char prstDeleted[]      PROGMEM = "Preset deleted";
const char prstNoUrl[]        PROGMEM = "No URL";
const char prstEmptyPreset[]  PROGMEM = "Empty preset";
const char prstPlay[] PROGMEM = "Play";
const char prstSave[] PROGMEM = "Save";
const char prstDel[]  PROGMEM = "Delete";
const char prstSpace[]  PROGMEM = "Space";
const char prstCancel[] PROGMEM = "Cancel";
const char prstOk[]     PROGMEM = "OK";

#endif
