#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off
const char mon[] PROGMEM = "lu";
const char tue[] PROGMEM = "ma";
const char wed[] PROGMEM = "mi";
const char thu[] PROGMEM = "ju";
const char fri[] PROGMEM = "vi";
const char sat[] PROGMEM = "sa";
const char sun[] PROGMEM = "do";

const char monf[] PROGMEM = "lunes";
const char tuef[] PROGMEM = "martes";
const char wedf[] PROGMEM = "miercoles";
const char thuf[] PROGMEM = "jueves";
const char frif[] PROGMEM = "viernes";
const char satf[] PROGMEM = "sabado";
const char sunf[] PROGMEM = "domingo";

const char jan[] PROGMEM = "enero";
const char feb[] PROGMEM = "febrero";
const char mar[] PROGMEM = "marzo";
const char apr[] PROGMEM = "abril";
const char may[] PROGMEM = "mayo";
const char jun[] PROGMEM = "junio";
const char jul[] PROGMEM = "julio";
const char aug[] PROGMEM = "agosto";
const char sep[] PROGMEM = "septiembre";
const char octt[] PROGMEM = "octubre";
const char nov[] PROGMEM = "noviembre";
const char decc[] PROGMEM = "diciembre";

const char wn_N[]      PROGMEM = "NORTE";
const char wn_NNE[]    PROGMEM = "NNE";   // Norte-noreste
const char wn_NE[]     PROGMEM = "NE";    // Noreste
const char wn_ENE[]    PROGMEM = "ENE";   // Este-noreste
const char wn_E[]      PROGMEM = "ESTE";
const char wn_ESE[]    PROGMEM = "ESE";   // Este-sureste
const char wn_SE[]     PROGMEM = "SE";    // Sureste
const char wn_SSE[]    PROGMEM = "SSE";   // Sur-sureste
const char wn_S[]      PROGMEM = "SUR";
const char wn_SSW[]    PROGMEM = "SSO";   // Sur-suroeste (SSW → SSO en español)
const char wn_SW[]     PROGMEM = "SO";    // Suroeste (SW → SO)
const char wn_WSW[]    PROGMEM = "OSO";   // Oeste-suroeste
const char wn_W[]      PROGMEM = "OESTE";
const char wn_WNW[]    PROGMEM = "ONO";   // Oeste-noroeste
const char wn_NW[]     PROGMEM = "NO";    // Noroeste
const char wn_NNW[]    PROGMEM = "NNO";   // Norte-noroeste

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[listo]";
const char  const_PlStopped[]    PROGMEM = "[detenido]";
const char  const_PlConnect[]    PROGMEM = "";
const char  const_DlgVolume[]    PROGMEM = "VOLUMEN";
const char    const_DlgLost[]    PROGMEM = "* PERDIDO *";
const char  const_DlgUpdate[]    PROGMEM = "* ACTUALIZANDO *";
const char const_UpdTitle[] PROGMEM = "ACTUALIZACIÓN"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Firmware"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Sistema de archivos"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "¡No apagues el equipo!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Listo, reiniciando..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "¡Error de actualización!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Inténtalo de nuevo"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "ÍNDICE SD";

const char        apNameTxt[]    PROGMEM = "NOMBRE AP";
const char        apPassTxt[]    PROGMEM = "CONTRASEÑA";
const char       bootstrFmt[]    PROGMEM = "CONECTANDO CON %s";
const char        apSettFmt[]    PROGMEM = "PAGINA DE CONFIGURACION: HTTP://%s/";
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
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 sensación térmica: %.1f°C \007 'presion': %d hPa \007 humedad: %d%% \007 viento: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 'presion': %d hPa \007 humedad: %d%%";
  #endif
#endif
// clang-format off
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"cielo despejado", "mayormente despejado", "parcialmente nublado", "nublado", "niebla", "llovizna", "llovizna helada", "lluvia ligera", "lluvia", "lluvia fuerte", "lluvia helada", "nevada ligera", "nevada", "nevada fuerte", "granos de nieve", "chubascos", "chubascos de nieve", "tormenta", "tormenta con granizo"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Emisoras";
const char const_Playlist[] PROGMEM = "Lista de reproducción";
const char const_InputSelect[] PROGMEM = "Seleccionar fuente";
const char const_InputWeb[] PROGMEM = "Radio web";
const char const_InputSd[] PROGMEM = "Tarjeta SD";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "girar";
const char const_PlSelect[] PROGMEM = "selección";
const char const_PlPress[] PROGMEM = "pulsar";
const char const_PlPlay[] PROGMEM = "reproducir";
const char const_PlOpen[] PROGMEM = "abrir";
const char const_MenuTitle[] PROGMEM = "Menú";
const char const_MenuBack[] PROGMEM = "Volver";
const char const_MenuBackSub[] PROGMEM = "al reproductor";
const char const_MenuSource[] PROGMEM = "Fuente";
const char const_MenuSourceSub[] PROGMEM = "entrada";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "inalámbrico";
const char const_BtConnect[] PROGMEM = "conectar";
const char const_BtVolume[] PROGMEM = "Volumen BT:";
const char const_BtConnected[] PROGMEM = "Conectado";
const char const_BtNoDevices[] PROGMEM = "Sin dispositivos emparejados";
const char const_BtBusy[] PROGMEM = "Espere";
const char const_BtInputMode[] PROGMEM = "Modo de entrada";
const char const_BtPaired[] PROGMEM = "Emparejado";
const char const_BtForgetConfirm[] PROGMEM = "¿Eliminar el emparejamiento?";
const char const_BtDisconnectFirst[] PROGMEM = "Desconecte el dispositivo antes de eliminarlo.";
const char const_BtForgetFailed[] PROGMEM = "No se pudo eliminar. Inténtelo de nuevo.";
const char const_BtScan[] PROGMEM = "Buscar";
const char const_BtNoResults[] PROGMEM = "No hay nuevos dispositivos";
const char const_BtScanUnavailable[] PROGMEM = "Active la salida BT y desconecte primero.";
const char const_BtOperationFailed[] PROGMEM = "Error. Inténtelo de nuevo.";
const char const_BtConnecting[] PROGMEM = "Conectando...";
const char const_PlHold[] PROGMEM = "mantener";
const char const_PlBack[] PROGMEM = "volver";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Asignado";
const char prstDeleted[]      PROGMEM = "Preset borrado";
const char prstNoUrl[]        PROGMEM = "Sin URL";
const char prstEmptyPreset[]  PROGMEM = "Preset vacío";
const char prstPlay[]         PROGMEM = "Reproducir";
const char prstSave[]         PROGMEM = "Guardar";
const char prstDel[]          PROGMEM = "Borrar";
const char prstSpace[]        PROGMEM = "Espacio";
const char prstCancel[]       PROGMEM = "Cancelar";
const char prstOk[]           PROGMEM = "OK";

#endif