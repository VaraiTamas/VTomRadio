#include "namedays.h"

#ifdef NAMEDAYS_FILE     // "namedays"
#if NAMEDAYS_FILE == HU
  #include "../../locale/namedays/namedays_HU.h"
#elif NAMEDAYS_FILE == PL
  #include "../../locale/namedays/namedays_PL.h"
//#elif NAMEDAYS_FILE == RU
//  #include "../../locale/namedays/namedays_RU.h"
#elif NAMEDAYS_FILE == GR
  #include "../../locale/namedays/namedays_GR.h"
#elif NAMEDAYS_FILE == NL
  #include "../../locale/namedays/namedays_NL.h"
#elif NAMEDAYS_FILE == UA
  #include "../../locale/namedays/namedays_UA.h"  
#elif NAMEDAYS_FILE == DE
  #include "../../locale/namedays/namedays_DE.h"    
#elif NAMEDAYS_FILE == CZ
  #include "../../locale/namedays/namedays_CZ.h"    
#elif NAMEDAYS_FILE == SK
  #include "../../locale/namedays/namedays_SK.h"
#elif NAMEDAYS_FILE == EN
  #include "../../locale/namedays/namedays_EN.h"
#elif NAMEDAYS_FILE == MK
  #include "../../locale/namedays/namedays_MK.h"
#else
  // Fall back to English names when the configured locale is missing or not supported.
  #include "../../locale/namedays/namedays_EN.h"
#endif

// --- Rotációs változók ---
uint32_t namedayLastRotation = 0;  // utolsó forgási idő
uint8_t  namedayCurrentIndex = 0;  // aktuális névindex
char     currentNamedayBuffer[50]; // puffer az aktuális névhez
int      lastNamedayDay = -1;      // utolsó nap a forgatás visszaállítására
int      lastNamedayMonth = -1;    // a rotáció visszaállításának utolsó hónapja
static int lastNamedayYear = -1;

#if NAMEDAYS_FILE == GR
static bool isGregorianLeapYear(int year) {
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

static int orthodoxEasterDayOfYear(int year) {
  // Meeus' Julian Easter algorithm counts from March 22, the earliest Julian Easter.
  const int a = year % 4;
  const int b = year % 7;
  const int c = year % 19;
  const int d = (19 * c + 15) % 30;
  const int e = (2 * a + 4 * b - d + 34) % 7;
  const int julianDaysAfterMarch1 = d + e + 21;
  const int julianToGregorianDays = year / 100 - year / 400 - 2;
  return 59 + isGregorianLeapYear(year) + julianDaysAfterMarch1 + julianToGregorianDays;
}

static const char *getMovableFeast(int year, int leapTableDayOfYear, const char *&fixedNames) {
  if (year < 1583 || year > 9999) {
    return nullptr;
  }

  // The fixed-name table always reserves a slot for February 29.
  const bool leapYear = isGregorianLeapYear(year);
  const int dayOfYear = leapTableDayOfYear - (leapTableDayOfYear >= 60 && !leapYear);
  const int easter = orthodoxEasterDayOfYear(year);
  const int april23 = 31 + 28 + leapYear + 31 + 22;
  const int april25 = april23 + 2;
  const int may2 = april23 + 9;
  const bool moveGeorge = easter >= april23;
  const bool moveMark = easter + 1 >= april25;
  const bool moveAthanasius = easter >= may2;

  if ((moveGeorge && dayOfYear == april23) || (moveMark && dayOfYear == april25) ||
      (moveAthanasius && dayOfYear == may2)) {
    fixedNames = "";
  }

  switch (dayOfYear - easter) {
    case -48: return "Καθαρά Δευτέρα";
    case -43: return "Θεόδωρος, Θοδωρής, Θεοδώρα, Δώρα"; // Saturday of St Theodore
    case -42: return "Κυρ. Ορθοδοξίας";
    case -35: return "Γρηγόριος, Γρηγόρης, Γρηγορία"; // St Gregory Palamas
    case -8: return "Σάββ. Λαζάρου, Λάζαρος";
    case -7: return "Κυρ. των Βαΐων, Βάιος, Βάγια";
    case -3: return "Μεγάλη Πέμπτη";
    case -2: return "Μ. Παρασκευή";
    case -1: return "Μεγάλο Σάββατο";
    case 0:  return "Πάσχα, Αναστάσιος, Αναστασία, Λάμπρος, Λαμπρινή, Πασχάλης, Πασχαλίνα";
    case 1:
      return moveGeorge ? "Δευτέρα Πάσχα, Γεώργιος, Γεωργία" : "Δευτέρα Πάσχα";
    case 2:
      return moveMark
                 ? "Ραφαήλ, Ραφαέλα, Ραφαηλία, Νικόλαος, Ειρήνη, Μάρκος"
                 : "Ραφαήλ, Ραφαέλα, Ραφαηλία, Νικόλαος, Ειρήνη";
    case 3:
      if (moveAthanasius) return "Αθανάσιος";
      break;
    case 5:  return "Ζωοδόχος Πηγή, Ζωή";
    case 7:  return "Κυρ. του Θωμά, Θωμάς";
    case 39: return "Ανάληψη";
    case 49: return "Πεντηκοστή";
    case 50: return "Αγίου Πνεύματος";
    case 56: return "Αγίων Πάντων";
  }

  return nullptr;
}
#endif

static uint8_t countNames(const char *names) {
  if (!names || !*names) {
    return 0;
  }
  uint8_t count = 1;
  for (const char *cursor = names; *cursor != '\0'; ++cursor) {
    if (*cursor == ',') {
      ++count;
    }
  }
  return count;
}

// Függvény, amely visszaadja az év egy adott napjának aktuális nevét, 4 másodpercenként váltakozva
const char *getNameDay(int month, int day, int year) {
  const int daysInMonth[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12 || day < 1 || day > daysInMonth[month - 1]) {
    return "";
  }

  int       dayOfYear = day - 1; // a hónap napja (0-alapú)

  for (int i = 0; i < month - 1; i++) {
    dayOfYear += daysInMonth[i];
  }

  // Ellenőrizd, hogy változott-e a nap - ha igen, állítsd vissza a rotációt
  if (lastNamedayDay != day || lastNamedayMonth != month || lastNamedayYear != year) {
    lastNamedayDay = day;
    lastNamedayMonth = month;
    lastNamedayYear = year;
    namedayCurrentIndex = 0;
    namedayLastRotation = millis();
    memset(currentNamedayBuffer, 0, sizeof(currentNamedayBuffer)); // napváltáskor törli a puffert
  }

  const char *fixedNames = namedays[dayOfYear];
  const char *movableNames = nullptr;
#if NAMEDAYS_FILE == GR
  movableNames = getMovableFeast(year, dayOfYear, fixedNames);
#else
  (void)year;
#endif

  const uint8_t movableCount = countNames(movableNames);
  const uint8_t nameCount = movableCount + countNames(fixedNames);

  // Ha csak egy név van, ne cseréld le
  if (nameCount <= 1) {
    memset(currentNamedayBuffer, 0, sizeof(currentNamedayBuffer)); // ürítsd ki a puffert
    strlcpy(currentNamedayBuffer, movableCount ? movableNames : fixedNames, sizeof(currentNamedayBuffer));
    return currentNamedayBuffer;
  }

  // Ellenőrzi, hogy eltelt-e 4 másodperc az utolsó forgatás óta
  uint32_t currentTime = millis();
  if (currentTime - namedayLastRotation >= 4000) { // 4 másodperc
    namedayLastRotation = currentTime;
    namedayCurrentIndex++;

    // Index visszaállítása, ha meghaladja a nevek számát
    if (namedayCurrentIndex >= nameCount) {
      namedayCurrentIndex = 0;
    }
  }

  // Find the selected name directly in the table to avoid copying long lists.
  const bool showMovable = namedayCurrentIndex < movableCount;
  const char *names = showMovable ? movableNames : fixedNames;
  const uint8_t index = showMovable ? namedayCurrentIndex : namedayCurrentIndex - movableCount;
  const char *token = names + strspn(names, ",");
  for (uint8_t i = 0; i < index; ++i) {
    token += strcspn(token, ",");
    token += strspn(token, ",");
  }

  token += strspn(token, " \t");
  size_t length = strcspn(token, ",");
  if (length >= sizeof(currentNamedayBuffer)) {
    length = sizeof(currentNamedayBuffer) - 1;
  }
  memcpy(currentNamedayBuffer, token, length);
  currentNamedayBuffer[length] = '\0';
  return currentNamedayBuffer;
}

#endif // NAMEDAY_ENABLED
