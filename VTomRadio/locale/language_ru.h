#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off

const char mon[] PROGMEM = "пн";
const char tue[] PROGMEM = "вт";
const char wed[] PROGMEM = "ср";
const char thu[] PROGMEM = "чт";
const char fri[] PROGMEM = "пт";
const char sat[] PROGMEM = "сб";
const char sun[] PROGMEM = "вс";

const char monf[] PROGMEM = "понедельник";
const char tuef[] PROGMEM = "вторник";
const char wedf[] PROGMEM = "среда";
const char thuf[] PROGMEM = "четверг";
const char frif[] PROGMEM = "пятница";
const char satf[] PROGMEM = "суббота";
const char sunf[] PROGMEM = "воскресенье";

const char jan[] PROGMEM = "января";
const char feb[] PROGMEM = "февраля";
const char mar[] PROGMEM = "марта";
const char apr[] PROGMEM = "апреля";
const char may[] PROGMEM = "мая";
const char jun[] PROGMEM = "июня";
const char jul[] PROGMEM = "июля";
const char aug[] PROGMEM = "августа";
const char sep[] PROGMEM = "сентября";
const char octt[] PROGMEM = "октября";
const char nov[] PROGMEM = "ноября";
const char decc[] PROGMEM = "декабря";

const char wn_N[]      PROGMEM = "СЕВ";
const char wn_NNE[]    PROGMEM = "ССВ";
const char wn_NE[]     PROGMEM = "СВ";
const char wn_ENE[]    PROGMEM = "ВСВ";
const char wn_E[]      PROGMEM = "ВОСТ";
const char wn_ESE[]    PROGMEM = "ВЮВ";
const char wn_SE[]     PROGMEM = "ЮВ";
const char wn_SSE[]    PROGMEM = "ЮЮВ";
const char wn_S[]      PROGMEM = "ЮЖ";
const char wn_SSW[]    PROGMEM = "ЮЮЗ";
const char wn_SW[]     PROGMEM = "ЮЗ";
const char wn_WSW[]    PROGMEM = "ЗЮЗ";
const char wn_W[]      PROGMEM = "ЗАП";
const char wn_WNW[]    PROGMEM = "ЗСЗ";
const char wn_NW[]     PROGMEM = "СЗ";
const char wn_NNW[]    PROGMEM = "ССЗ";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[готов]";
const char  const_PlStopped[]    PROGMEM = "[остановлено]";
const char  const_PlConnect[]    PROGMEM = "[соединение]";
const char  const_DlgVolume[]    PROGMEM = "ГРОМКОСТЬ";
const char    const_DlgLost[]    PROGMEM = "ОТКЛЮЧЕНО";
const char  const_DlgUpdate[]    PROGMEM = "ОБНОВЛЕНИЕ";
const char const_UpdTitle[] PROGMEM = "ОБНОВЛЕНИЕ"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Прошивка"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Файловая система"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Не выключайте питание!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Готово, перезагрузка..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Ошибка обновления!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Попробуйте ещё раз"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "ИНДЕКС SD";

const char        apNameTxt[]    PROGMEM = "ТОЧКА ДОСТУПА";
const char        apPassTxt[]    PROGMEM = "ПАРОЛЬ";
const char       bootstrFmt[]    PROGMEM = "Соединяюсь с %s";
const char        apSettFmt[]    PROGMEM = "НАСТРОЙКИ: HTTP://%s/";
// clang-format on
#ifdef WEATHER_FMT_SHORT  // Módosítás
const char weatherFmt[] PROGMEM = "%.1f°C  \007  %d hPa  \007  %d%% RH";
#else
  #if EXT_WEATHER
    #ifdef WIND_SPEED_IN_KMH
      #define WIND_UNIT "км/ч"
    #else
      #define WIND_UNIT "M/с"
    #endif
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 ощущается: %.1f°C \007 давление: %d hPa \007 влажность: %d%% \007 ветер: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 давление: %d hPa \007 влажность: %d%%";
  #endif
#endif
// clang-format off
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"ясно", "преимущественно ясно", "переменная облачность", "пасмурно", "туман", "морось", "ледяная морось", "небольшой дождь", "дождь", "сильный дождь", "ледяной дождь", "небольшой снег", "снег", "сильный снег", "снежная крупа", "ливни", "снегопады", "гроза", "гроза с градом"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Станции";
const char const_Playlist[] PROGMEM = "Плейлист";
const char const_InputSelect[] PROGMEM = "Выбор источника";
const char const_InputWeb[] PROGMEM = "Интернет-радио";
const char const_InputSd[] PROGMEM = "Карта SD";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "вращение";
const char const_PlSelect[] PROGMEM = "выбор";
const char const_PlPress[] PROGMEM = "нажатие";
const char const_PlPlay[] PROGMEM = "воспроизведение";
const char const_PlOpen[] PROGMEM = "открыть";
const char const_MenuTitle[] PROGMEM = "Меню";
const char const_MenuBack[] PROGMEM = "Назад";
const char const_MenuBackSub[] PROGMEM = "к плееру";
const char const_MenuSource[] PROGMEM = "Источник";
const char const_MenuSourceSub[] PROGMEM = "вход";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "беспроводной";
const char const_BtConnect[] PROGMEM = "подключить";
const char const_BtVolume[] PROGMEM = "Громкость BT:";
const char const_BtConnected[] PROGMEM = "Подключено";
const char const_BtNoDevices[] PROGMEM = "Нет сопряжённых устройств";
const char const_BtBusy[] PROGMEM = "Подождите";
const char const_BtInputMode[] PROGMEM = "Режим входа";
const char const_BtPaired[] PROGMEM = "Сопряжено";
const char const_BtForgetConfirm[] PROGMEM = "Удалить сопряжение устройства?";
const char const_BtDisconnectFirst[] PROGMEM = "Отключите устройство перед удалением.";
const char const_BtForgetFailed[] PROGMEM = "Не удалось удалить. Повторите попытку.";
const char const_BtScan[] PROGMEM = "Поиск";
const char const_BtNoResults[] PROGMEM = "Нет новых устройств";
const char const_BtScanUnavailable[] PROGMEM = "Включите выход BT и отключите устройство.";
const char const_BtOperationFailed[] PROGMEM = "Ошибка. Повторите попытку.";
const char const_BtConnecting[] PROGMEM = "Подключение...";
const char const_PlHold[] PROGMEM = "удержание";
const char const_PlBack[] PROGMEM = "назад";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Сохранено";
const char prstDeleted[]      PROGMEM = "Пресет удалён";
const char prstNoUrl[]        PROGMEM = "Нет URL";
const char prstEmptyPreset[]  PROGMEM = "Пустой пресет";
const char prstPlay[]         PROGMEM = "Воспроизв.";
const char prstSave[]         PROGMEM = "Сохранить";
const char prstDel[]          PROGMEM = "Удалить";
const char prstSpace[]        PROGMEM = "Пробел";
const char prstCancel[]       PROGMEM = "Отмена";
const char prstOk[]           PROGMEM = "OK";

#endif
