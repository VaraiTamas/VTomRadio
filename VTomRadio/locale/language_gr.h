#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
#include "../myoptions.h"
// clang-format off

const char mon[] PROGMEM = "Δε";
const char tue[] PROGMEM = "Τρ";
const char wed[] PROGMEM = "Τε";
const char thu[] PROGMEM = "Πε";
const char fri[] PROGMEM = "Πα";
const char sat[] PROGMEM = "Σα";
const char sun[] PROGMEM = "Κυ";

const char monf[] PROGMEM = "Δευτέρα";
const char tuef[] PROGMEM = "Τρίτη";
const char wedf[] PROGMEM = "Τετάρτη";
const char thuf[] PROGMEM = "Πέμπτη";
const char frif[] PROGMEM = "Παρασκευή";
const char satf[] PROGMEM = "Σάββατο";
const char sunf[] PROGMEM = "Κυριακή";

const char jan[] PROGMEM = "Ιανουάριος";
const char feb[] PROGMEM = "Φεβρουάριος";
const char mar[] PROGMEM = "Μάρτιος";
const char apr[] PROGMEM = "Απρίλιος";
const char may[] PROGMEM = "Μάιος";
const char jun[] PROGMEM = "Ιούνιος";
const char jul[] PROGMEM = "Ιούλιος";
const char aug[] PROGMEM = "Αύγουστος";
const char sep[] PROGMEM = "Σεπτέμβριος";
const char octt[] PROGMEM = "Οκτώβριος";
const char nov[] PROGMEM = "Νοέμβριος";
const char decc[] PROGMEM = "Δεκέμβριος";

const char wn_N[]      PROGMEM = "Β";
const char wn_NNE[]    PROGMEM = "ΒΒΑ";
const char wn_NE[]     PROGMEM = "ΒΑ";
const char wn_ENE[]    PROGMEM = "ΑΒΑ";
const char wn_E[]      PROGMEM = "Α";
const char wn_ESE[]    PROGMEM = "ΑΝΑ";
const char wn_SE[]     PROGMEM = "ΝΑ";
const char wn_SSE[]    PROGMEM = "ΝΝΑ";
const char wn_S[]      PROGMEM = "Ν";
const char wn_SSW[]    PROGMEM = "ΝΝΔ";
const char wn_SW[]     PROGMEM = "ΝΔ";
const char wn_WSW[]    PROGMEM = "ΔΝΔ";
const char wn_W[]      PROGMEM = "Δ";
const char wn_WNW[]    PROGMEM = "ΔΒΔ";
const char wn_NW[]     PROGMEM = "ΒΔ";
const char wn_NNW[]    PROGMEM = "ΒΒΔ";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[έτοιμο]";
const char  const_PlStopped[]    PROGMEM = "[σταμάτησε]";
const char  const_PlConnect[]    PROGMEM = "[σύνδεση]";
const char  const_DlgVolume[]    PROGMEM = "ΕΝΤΑΣΗ";
const char    const_DlgLost[]    PROGMEM = "* χάθηκε το σήμα *";
const char  const_DlgUpdate[]    PROGMEM = "* ΕΝΗΜΕΡΩΣΗ *";
const char const_UpdTitle[] PROGMEM = "ΕΝΗΜΕΡΩΣΗ"; // (MB) update screen
const char const_UpdFirmware[] PROGMEM = "Υλικολογισμικό"; // (MB) update screen
const char const_UpdFilesystem[] PROGMEM = "Σύστημα αρχείων"; // (MB) update screen
const char const_UpdWarn[] PROGMEM = "Μην το απενεργοποιείτε!"; // (MB) update screen
const char const_UpdDone[] PROGMEM = "Έτοιμο, επανεκκίνηση..."; // (MB) update screen
const char const_UpdError[] PROGMEM = "Σφάλμα ενημέρωσης!"; // (MB) update screen
const char const_UpdRetry[] PROGMEM = "Δοκιμάστε ξανά"; // (MB) update screen
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "INDEX SD";

const char        apNameTxt[]    PROGMEM = "ΟΝΟΜΑ AP";
const char        apPassTxt[]    PROGMEM = "ΚΩΔΙΚΟΣ";
const char       bootstrFmt[]    PROGMEM = "σύνδεση με %s";
const char        apSettFmt[]    PROGMEM = "ΣΕΛΙΔΑ ΡΥΘΜΙΣΕΩΝ: HTTP://%s/";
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
const char weatherFmt[] PROGMEM =
  "%s, %.1f°C \007 αίσθηση θερμοκρασίας: %.1f°C \007 πίεση: %d hPa \007 υγρασία: %d%% \007 άνεμος: %.1f " WIND_UNIT " [%s]";
  #else
const char weatherFmt[] PROGMEM = "%s, %.1f°C \007 Πίεση: %d hPa \007 Υγρασία: %d%%";
  #endif
#endif
const char weatherUnits[] PROGMEM = "metric"; /* standard, metric, imperial */
const char *const weatherDesc[] PROGMEM = {"καθαρός ουρανός", "κυρίως αίθριος", "μερικώς νεφελώδης", "συννεφιά", "ομίχλη", "ψιχάλα", "παγωμένη ψιχάλα", "ασθενής βροχή", "βροχή", "ισχυρή βροχή", "παγωμένη βροχή", "ασθενής χιονόπτωση", "χιονόπτωση", "έντονη χιονόπτωση", "κόκκοι χιονιού", "μπόρες", "χιονοπτώσεις", "καταιγίδα", "καταιγίδα με χαλάζι"}; /* WMO weather codes, see open_meteo::descIndex */

const char const_Stations[] PROGMEM = "Σταθμοί";
const char const_Playlist[] PROGMEM = "Λίστα αναπαραγωγής";
const char const_InputSelect[] PROGMEM = "Επιλογή πηγής";
const char const_InputWeb[] PROGMEM = "WEB ραδιόφωνο";
const char const_InputSd[] PROGMEM = "Κάρτα SD";
const char const_InputDlna[] PROGMEM = "DLNA";
const char const_InputBluetooth[] PROGMEM = "Bluetooth";
const char const_PlRotate[] PROGMEM = "περιστροφή";
const char const_PlSelect[] PROGMEM = "επιλογή";
const char const_PlPress[] PROGMEM = "πάτημα";
const char const_PlPlay[] PROGMEM = "αναπαραγωγή";
const char const_PlOpen[] PROGMEM = "άνοιγμα";
const char const_MenuTitle[] PROGMEM = "Μενού";
const char const_MenuBack[] PROGMEM = "Πίσω";
const char const_MenuBackSub[] PROGMEM = "στο player";
const char const_MenuSource[] PROGMEM = "Πηγή";
const char const_MenuSourceSub[] PROGMEM = "είσοδος";
const char const_MenuBluetooth[] PROGMEM = "Bluetooth";
const char const_MenuBluetoothSub[] PROGMEM = "ασύρματα";
const char const_BtConnect[] PROGMEM = "σύνδεση";
const char const_BtVolume[] PROGMEM = "Ένταση BT:";
const char const_BtConnected[] PROGMEM = "Συνδεδεμένο";
const char const_BtNoDevices[] PROGMEM = "Δεν υπάρχουν συζευγμένες συσκευές";
const char const_BtBusy[] PROGMEM = "Περιμένετε";
const char const_BtInputMode[] PROGMEM = "Λειτουργία εισόδου";
const char const_BtPaired[] PROGMEM = "Συζευγμένο";
const char const_BtForgetConfirm[] PROGMEM = "Διαγραφή σύζευξης συσκευής;";
const char const_BtDisconnectFirst[] PROGMEM = "Αποσυνδέστε τη συσκευή πριν τη διαγραφή.";
const char const_BtForgetFailed[] PROGMEM = "Η διαγραφή απέτυχε. Δοκιμάστε ξανά.";
const char const_BtScan[] PROGMEM = "Αναζήτηση";
const char const_BtNoResults[] PROGMEM = "Δεν υπάρχουν νέες συσκευές";
const char const_BtScanUnavailable[] PROGMEM = "Έξοδος BT και αποσύνδεση απαιτούνται.";
const char const_BtOperationFailed[] PROGMEM = "Αποτυχία. Δοκιμάστε ξανά.";
const char const_BtConnecting[] PROGMEM = "Σύνδεση...";
const char const_PlHold[] PROGMEM = "κράτημα";
const char const_PlBack[] PROGMEM = "πίσω";

// ---- Presets screen ----
const char prstAssigned[]     PROGMEM = "Αποθηκεύτηκε";
const char prstDeleted[]      PROGMEM = "Το preset διαγράφηκε";
const char prstNoUrl[]        PROGMEM = "Χωρίς URL";
const char prstEmptyPreset[]  PROGMEM = "Κενό preset";
const char prstPlay[]         PROGMEM = "Αναπαραγωγή";
const char prstSave[]         PROGMEM = "Αποθήκευση";
const char prstDel[]          PROGMEM = "Διαγραφή";
const char prstSpace[]        PROGMEM = "Κενό";
const char prstCancel[]       PROGMEM = "Ακύρωση";
const char prstOk[]           PROGMEM = "OK";

#endif
