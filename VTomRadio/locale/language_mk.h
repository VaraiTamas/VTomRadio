#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// Македонски јазик / Macedonian language
// clang-format off
const char mon[] PROGMEM = "пн";
const char tue[] PROGMEM = "вт";
const char wed[] PROGMEM = "ср";
const char thu[] PROGMEM = "че";
const char fri[] PROGMEM = "пе";
const char sat[] PROGMEM = "са";
const char sun[] PROGMEM = "не";

const char monf[] PROGMEM = "понеделник";
const char tuef[] PROGMEM = "вторник";
const char wedf[] PROGMEM = "среда";
const char thuf[] PROGMEM = "четврток";
const char frif[] PROGMEM = "петок";
const char satf[] PROGMEM = "сабота";
const char sunf[] PROGMEM = "недела";

const char jan[] PROGMEM = "јануари";
const char feb[] PROGMEM = "февруари";
const char mar[] PROGMEM = "март";
const char apr[] PROGMEM = "април";
const char may[] PROGMEM = "мај";
const char jun[] PROGMEM = "јуни";
const char jul[] PROGMEM = "јули";
const char aug[] PROGMEM = "август";
const char sep[] PROGMEM = "септември";
const char octt[] PROGMEM = "октомври";
const char nov[] PROGMEM = "ноември";
const char decc[] PROGMEM = "декември";

const char wn_N[]      PROGMEM = "СЕВЕР";
const char wn_NNE[]    PROGMEM = "ССИ";
const char wn_NE[]     PROGMEM = "СИ";
const char wn_ENE[]    PROGMEM = "ИСИ";
const char wn_E[]      PROGMEM = "ИСТОК";
const char wn_ESE[]    PROGMEM = "ИЈИ";
const char wn_SE[]     PROGMEM = "ЈИ";
const char wn_SSE[]    PROGMEM = "ЈЈИ";
const char wn_S[]      PROGMEM = "ЈУГ";
const char wn_SSW[]    PROGMEM = "ЈЈЗ";
const char wn_SW[]     PROGMEM = "ЈЗ";
const char wn_WSW[]    PROGMEM = "ЗЈЗ";
const char wn_W[]      PROGMEM = "ЗАПАД";
const char wn_WNW[]    PROGMEM = "ЗСЗ";
const char wn_NW[]     PROGMEM = "СЗ";
const char wn_NNW[]    PROGMEM = "ССЗ";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[подготвено]";
const char  const_PlStopped[]    PROGMEM = "[запрено]";
const char  const_PlConnect[]    PROGMEM = "[поврзување]";
const char  const_DlgVolume[]    PROGMEM = "ГЛАСНОСТ";
const char    const_DlgLost[]    PROGMEM = "* ИЗГУБЕНО *";
const char  const_DlgUpdate[]    PROGMEM = "* АЖУРИРАЊЕ *";
const char const_UpdTitle[] PROGMEM = "АЖУРИРАЊЕ"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Фирмвер"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Датотечен систем"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Не исклучувајте!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Готово, рестартирање..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Грешка при ажурирање!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Обидете се повторно"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "ИНДЕКС SD";

const char        apNameTxt[]    PROGMEM = "ИМЕ НА AP";
const char        apPassTxt[]    PROGMEM = "ЛОЗИНКА";
const char       bootstrFmt[]    PROGMEM = "Поврзување со %s";
const char        apSettFmt[]    PROGMEM = "ПОДЕСУВАЊА НА: HTTP://%s/";
// clang-format on
#ifdef WEATHER_FMT_SHORT
const char weatherFmt[] PROGMEM = "%.1f°C  \007  %d hPa  \007  %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "км/ч"
    #else
      #define WIND_UNIT "м/с"
    #endif
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 се чувствува како: %.1f°C \007 притисок: %d hPa \007 влажност: %d%% \007 ветер: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 притисок: %d hPa \007 влажност: %d%%";
  #endif
#endif
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"ведро", "претежно ведро", "делумно облачно", "облачно", "магла", "ромолење", "ледено ромолење", "слаб дожд", "дожд", "силен дожд", "ледан дожд", "слаб снег", "снег", "силен снег", "снежни зрнца", "пороен дожд", "снежни врнежи", "грмотевица", "грмотевица со град"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Станици";
const char const_Playlist[] PROGMEM = "Плејлиста";
const char const_InputSelect[] PROGMEM = "Избор на влез";
const char const_InputWeb[] PROGMEM = "WEB радио";
const char const_InputSd[] PROGMEM = "SD картичка";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "сврти";
const char const_PlSelect[] PROGMEM = "избери";
const char const_PlPress[] PROGMEM = "притисни";
const char const_PlPlay[] PROGMEM = "пушти";
const char const_PlOpen[] PROGMEM = "отвори";
const char const_MenuTitle[] PROGMEM = "Мени";
const char const_MenuBack[] PROGMEM = "Назад";
const char const_MenuBackSub[] PROGMEM = "кон плеерот";
const char const_MenuSource[] PROGMEM = "Извор";
const char const_MenuSourceSub[] PROGMEM = "влез";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "безжично";
const char const_BtConnect[] PROGMEM = "поврзи";
const char const_BtVolume[] PROGMEM = "BT гласност:";
const char const_BtConnected[] PROGMEM = "Поврзано";
const char const_BtNoDevices[] PROGMEM = "Нема спарени уреди";
const char const_BtBusy[] PROGMEM = "Почекајте";
const char const_BtInputMode[] PROGMEM = "Режим на влез";
const char const_BtPaired[] PROGMEM = "Спарено";
const char const_BtForgetConfirm[] PROGMEM = "Да се отстрани спарувањето со овој уред?";
const char const_BtDisconnectFirst[] PROGMEM = "Исклучете го уредот пред да го отстраните спарувањето.";
const char const_BtForgetFailed[] PROGMEM = "Отстранувањето не успеа. Обидете се повторно.";
const char const_BtScan[] PROGMEM = "Барај";
const char const_BtNoResults[] PROGMEM = "Нема нови уреди";
const char const_BtScanUnavailable[] PROGMEM = "Прво вклучете BT излез и исклучете го уредот.";
const char const_BtOperationFailed[] PROGMEM = "Неуспешно. Обидете се повторно.";
const char const_BtConnecting[] PROGMEM = "Поврзување...";
const char const_PlHold[] PROGMEM = "задржи";
const char const_PlBack[] PROGMEM = "назад";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Зачувано";
const char prstDeleted[]      PROGMEM = "Пресетот е избришан";
const char prstNoUrl[]        PROGMEM = "Нема URL";
const char prstEmptyPreset[]  PROGMEM = "Празен пресет";
const char prstPlay[] PROGMEM = "Пушти";
const char prstSave[] PROGMEM = "Зачувај";
const char prstDel[]  PROGMEM = "Избриши";
const char prstSpace[]  PROGMEM = "Празно";
const char prstCancel[] PROGMEM = "Откажи";
const char prstOk[]     PROGMEM = "OK";

#endif
