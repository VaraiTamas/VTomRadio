#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off

const char mon[] PROGMEM = "Lu";
const char tue[] PROGMEM = "Ma";
const char wed[] PROGMEM = "Me";
const char thu[] PROGMEM = "Gi";
const char fri[] PROGMEM = "Ve";
const char sat[] PROGMEM = "Sa";
const char sun[] PROGMEM = "Do";

const char monf[] PROGMEM = "Lunedì";
const char tuef[] PROGMEM = "Martedì";
const char wedf[] PROGMEM = "Mercoledì";
const char thuf[] PROGMEM = "Giovedì";
const char frif[] PROGMEM = "Venerdì";
const char satf[] PROGMEM = "Sabato";
const char sunf[] PROGMEM = "Domenica";

const char jan[] PROGMEM = "Gennaio";
const char feb[] PROGMEM = "Febbraio";
const char mar[] PROGMEM = "Marzo";
const char apr[] PROGMEM = "Aprile";
const char may[] PROGMEM = "Maggio";
const char jun[] PROGMEM = "Giugno";
const char jul[] PROGMEM = "Luglio";
const char aug[] PROGMEM = "Agosto";
const char sep[] PROGMEM = "Settembre";
const char octc[] PROGMEM = "Ottobre";
const char nov[] PROGMEM = "Novembre";
const char decc[] PROGMEM = "Dicembre";

const char wn_N[]      PROGMEM = "NORD";
const char wn_NNE[]    PROGMEM = "NNE";
const char wn_NE[]     PROGMEM = "NE";
const char wn_ENE[]    PROGMEM = "ENE";
const char wn_E[]      PROGMEM = "EST";
const char wn_ESE[]    PROGMEM = "ESE";
const char wn_SE[]     PROGMEM = "SE";
const char wn_SSE[]    PROGMEM = "SSE";
const char wn_S[]      PROGMEM = "SUD";
const char wn_SSW[]    PROGMEM = "SSW";
const char wn_SW[]     PROGMEM = "SW";
const char wn_WSW[]    PROGMEM = "WSW";
const char wn_W[]      PROGMEM = "OVEST";
const char wn_WNW[]    PROGMEM = "WNW";
const char wn_NW[]     PROGMEM = "NW";
const char wn_NNW[]    PROGMEM = "NNW";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octc, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[Pronto]";
const char  const_PlStopped[]    PROGMEM = "[Stop]";
const char  const_PlConnect[]    PROGMEM = "[Connessione]";
const char  const_DlgVolume[]    PROGMEM = "VOLUME";
const char    const_DlgLost[]    PROGMEM = "* PERSO *";
const char  const_DlgUpdate[]    PROGMEM = "* AGGIORNAMENTO *";
const char const_UpdTitle[] PROGMEM = "AGGIORNAMENTO"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Firmware"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "File system"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Non spegnere!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Fatto, riavvio..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Errore di aggiornamento!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Riprova"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "INDICE SD";

const char        apNameTxt[]    PROGMEM = "NOME AP";
const char        apPassTxt[]    PROGMEM = "PASSWORD";
const char       bootstrFmt[]    PROGMEM = "Connessione a %s";
const char        apSettFmt[]    PROGMEM = "PAGINA IMPOSTAZIONI SU: HTTP://%s/";

#ifdef WEATHER_FMT_SHORT
const char weatherFmt[] PROGMEM = "%.1f°C  \007  %d hPa  \007  %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "km/h"
    #else
      #define WIND_UNIT "m/s"
    #endif
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 PERCEPITA: %.1f°C \007 PRESSIONE: %d hPa \007 UMIDITA: %d%% \007 VENTO: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 PRESSIONE: %d hPa \007 UMIDITA: %d%%";
  #endif
#endif
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"cielo sereno", "prevalentemente sereno", "parzialmente nuvoloso", "coperto", "nebbia", "pioviggine", "pioviggine gelata", "pioggia debole", "pioggia", "pioggia forte", "pioggia gelata", "neve debole", "neve", "neve forte", "granelli di neve", "rovesci di pioggia", "rovesci di neve", "temporale", "temporale con grandine"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Stazioni";
const char const_Playlist[] PROGMEM = "Playlist";
const char const_InputSelect[] PROGMEM = "Selezione sorgente";
const char const_InputWeb[] PROGMEM = "Radio web";
const char const_InputSd[] PROGMEM = "Scheda SD";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "ruota";
const char const_PlSelect[] PROGMEM = "seleziona";
const char const_PlPress[] PROGMEM = "premi";
const char const_PlPlay[] PROGMEM = "riproduci";
const char const_PlOpen[] PROGMEM = "apri";
const char const_MenuTitle[] PROGMEM = "Menu";
const char const_MenuBack[] PROGMEM = "Indietro";
const char const_MenuBackSub[] PROGMEM = "al player";
const char const_MenuSource[] PROGMEM = "Sorgente";
const char const_MenuSourceSub[] PROGMEM = "ingresso";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "wireless";
const char const_BtConnect[] PROGMEM = "collega";
const char const_BtVolume[] PROGMEM = "Volume BT:";
const char const_BtConnected[] PROGMEM = "Collegato";
const char const_BtNoDevices[] PROGMEM = "Nessun dispositivo associato";
const char const_BtBusy[] PROGMEM = "Attendere";
const char const_BtInputMode[] PROGMEM = "Modalità ingresso";
const char const_BtPaired[] PROGMEM = "Associato";
const char const_BtForgetConfirm[] PROGMEM = "Rimuovere l'associazione?";
const char const_BtDisconnectFirst[] PROGMEM = "Scollegare il dispositivo prima di rimuoverlo.";
const char const_BtForgetFailed[] PROGMEM = "Rimozione fallita. Riprovare.";
const char const_BtScan[] PROGMEM = "Cerca";
const char const_BtNoResults[] PROGMEM = "Nessun nuovo dispositivo";
const char const_BtScanUnavailable[] PROGMEM = "Attivare l'uscita BT e disconnettere.";
const char const_BtOperationFailed[] PROGMEM = "Operazione fallita. Riprovare.";
const char const_BtConnecting[] PROGMEM = "Connessione...";
const char const_PlHold[] PROGMEM = "tieni premuto";
const char const_PlBack[] PROGMEM = "indietro";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Assegnato";
const char prstDeleted[]      PROGMEM = "Preset eliminato";
const char prstNoUrl[]        PROGMEM = "Nessun URL";
const char prstEmptyPreset[]  PROGMEM = "Preset vuoto";
const char prstPlay[]         PROGMEM = "Riproduci";
const char prstSave[]         PROGMEM = "Salva";
const char prstDel[]          PROGMEM = "Elimina";
const char prstSpace[]        PROGMEM = "Spazio";
const char prstCancel[]       PROGMEM = "Annulla";
const char prstOk[]           PROGMEM = "OK";
// clang-format on
#endif
