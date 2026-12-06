// clang-format off
#pragma once

#include "../../core/config.h"
#include "../../core/display.h"
#include "../widgets/widgets.h"

// ILI9341 display: 320x240 (landscape after rotation)
// Derived from conf_480x320.h, coordinates scaled ~2/3 to fit 320x240.
// Cross-referenced with yoRadio displayILI9341conf_custom.h for widget placement.

#define DSP_WIDTH       320
#define DSP_HEIGHT      240
#define TFT_FRAMEWDT     8
#define MAX_WIDTH       DSP_WIDTH-TFT_FRAMEWDT*2
#define CLOCK_HEIGHT    70

#if BITRATE_FULL
  #define TITLE_FIX  44
#else
  #define TITLE_FIX   0
#endif
#define bootLogoTop 50

/* SCROLLS  */                            /* {{ left, top, fontsize, align }, buffsize, uppercase, width, scrolldelay, scrolldelta, scrolltime } */
const ScrollConfig metaConf       PROGMEM = {{ TFT_FRAMEWDT, 0, 26, WA_CENTER    }, 140, true,  MAX_WIDTH, 5000, 3, 30 };
const ScrollConfig title1Conf     PROGMEM = {{ TFT_FRAMEWDT, 35, 16, WA_CENTER   }, 140, true,  MAX_WIDTH, 5000, 3, 30 };
const ScrollConfig title2Conf     PROGMEM = {{ TFT_FRAMEWDT, 55, 16, WA_CENTER   }, 140, false, MAX_WIDTH, 5000, 3, 30 };
const ScrollConfig playlistConf   PROGMEM = {{ TFT_FRAMEWDT, 112, 18, WA_LEFT    }, 140, false, MAX_WIDTH, 1000, 3, 30 };
const ScrollConfig apTitleConf    PROGMEM = {{ TFT_FRAMEWDT, TFT_FRAMEWDT, 3, WA_CENTER }, 140, false, MAX_WIDTH, 0, 4, 20 };
const ScrollConfig apSettConf     PROGMEM = {{ TFT_FRAMEWDT, 240-TFT_FRAMEWDT-16, 2, WA_LEFT }, 140, false, MAX_WIDTH, 0, 3, 30 };
const ScrollConfig weatherConf    PROGMEM = {{ TFT_FRAMEWDT, 77, 16, WA_CENTER }, 300, false, MAX_WIDTH, 0, 3, 60 };

/* BACKGROUNDS  */                        /* {{ left, top, fontsize, align }, width, height, outlined } */
const FillConfig   metaBGConf     PROGMEM = {{ TFT_FRAMEWDT, 33, 0, WA_LEFT }, DSP_WIDTH - TFT_FRAMEWDT*2, 1, false }; // line under the station name (the Roboto 26 sprite is 33 px high)
const FillConfig   metaBGConfInv  PROGMEM = {{ TFT_FRAMEWDT, 33, 0, WA_LEFT }, DSP_WIDTH - TFT_FRAMEWDT*2, 1, false };
const FillConfig   volbarConf     PROGMEM = {{ TFT_FRAMEWDT, DSP_HEIGHT-TFT_FRAMEWDT-6, 0, WA_LEFT }, MAX_WIDTH, 5, true };
const FillConfig   playlBGConf    PROGMEM = {{ 0, 107, 0, WA_LEFT }, DSP_WIDTH, 24, false };
const FillConfig   heapbarConf    PROGMEM = {{ 0, DSP_HEIGHT-2, 0, WA_LEFT }, DSP_WIDTH, 2, false };

// left, top, width, height, textsize, align, border, radius, fill, paddingX, paddingY
const textBoxConfig bootstrConf   PROGMEM = { 40, 190, 240, 25, 16, WA_CENTER, 1, 4, true, 0, 0 };
const textBoxConfig ipBoxConf     PROGMEM = { TFT_FRAMEWDT, 213, 100, 20, 12, WA_CENTER, 1, 4, true, 0, 0 };
const textBoxConfig chBoxConf     PROGMEM = { 186, 213, 77, 20, 12, WA_CENTER, 1, 4, true, 0, 0 };

/* WIDGETS  */                            /* { left, top, fontsize, align } */
const WidgetConfig numConf        PROGMEM = { 0, 120, 52, WA_CENTER };
const WidgetConfig apNameConf     PROGMEM = { TFT_FRAMEWDT, 66, 2, WA_CENTER };
const WidgetConfig apName2Conf    PROGMEM = { TFT_FRAMEWDT, 90, 2, WA_CENTER };
const WidgetConfig apPassConf     PROGMEM = { TFT_FRAMEWDT, 128, 2, WA_CENTER };
const WidgetConfig apPass2Conf    PROGMEM = { TFT_FRAMEWDT, 152, 2, WA_CENTER };
const WidgetConfig bootWdtConf    PROGMEM = { 0, 162, 1, WA_CENTER };
const WidgetConfig clockConf      PROGMEM = { TFT_FRAMEWDT, 104, 2, WA_RIGHT };
const WidgetConfig dateConf       PROGMEM = { TFT_FRAMEWDT, 158, 14, WA_LEFT };

// Speed, width, barwidth
const ProgressConfig bootPrgConf  PROGMEM = { 90, 14, 4 };

// left, top, width, height, textsize1, textsize2, align
const NamedayWidgetConfig namedayConf  PROGMEM = { TFT_FRAMEWDT, 132, 95, 36, 12, 14, WA_LEFT };

// left, top, width, height, segments, segWidth, segGap, segHeight, iconW, iconH, radius, border
const VolumeWidgetConfig volConf  PROGMEM = { 116, 213, 62, 20, 21, 1, 1, 6, 8, 10, 3, 1 };

const WifiWidgetConfig wifiConf   PROGMEM = { .left = 293, .top = 218, .width = 19, .height = 14, .steppedBars = true };
const BtWidgetConfig btConf      PROGMEM = { 267, 214, 24, 20 };

// left, top, textsize, align, border, radius, fill, paddingX, paddingY, dimension
const BitrateBoxConfig bitrateConf PROGMEM = { TFT_FRAMEWDT, 104, 14, WA_CENTER, 1, 4, true, 0, 0, 41 };

/* VU METER  */
/* left, top, textsize, width, onebandwidth, onebandheight, bandsHspace, bandsVspace, numofbands, fadespeed, labelwidth, labelheight */
#define VU_HAS_DUAL_CONF 1
const VU_WidgetConfig vuConf              PROGMEM = { 29, 189, 8, 200, 5, 4, 2, 20, 8, 16, 6  };   // Standard: two VU rows
const VU_WidgetConfig vuConfBidirectional PROGMEM = { 17, 197, 8, 138, 5, 4, 2, 14, 6, 16, 6  };   // Boombox style: side by side

/* (MB) UPDATE SCREEN: progress bar instead of a single text, without the footer (volume, station number) */
#define UPD_SCREEN 1
// left, top, width, height, textsize, align, border, radius, fill, paddingX, paddingY
const textBoxConfig updTitleConf  PROGMEM = {TFT_FRAMEWDT, 0, MAX_WIDTH, 33, 26, WA_CENTER, 0, 0, true, 0, 0};     // title, above the line
const textBoxConfig updWhatConf   PROGMEM = {TFT_FRAMEWDT, 52, MAX_WIDTH, 28, 18, WA_CENTER, 0, 0, true, 0, 0};   // what is being uploaded
const textBoxConfig updPctConf    PROGMEM = {TFT_FRAMEWDT, 132, MAX_WIDTH, 44, 36, WA_CENTER, 0, 0, true, 0, 0};  // percent
const textBoxConfig updWarnConf   PROGMEM = {30, 186, 260, 36, 18, WA_CENTER, 2, 6, true, 0, 0};                  // warning in a frame
/* {{ left, top, fontsize, align }, width, height, outlined } */
const FillConfig    updBarConf    PROGMEM = {{24, 94, 0, WA_LEFT}, 272, 26, true};                                // progress bar
/* (MB) Low audio buffer "!": white square on the right, at the middle height of the VU meter
   (VU: top 189, height 5+4+5 = 14, middle 196). Right edge in line with the Wi-Fi icon (312). */
#define BUFWARN_SIZE 12
#define BUFWARN_LEFT (312 - BUFWARN_SIZE)
#define BUFWARN_TOP  (196 - BUFWARN_SIZE / 2)

/* STRINGS  */
const char numtxtFmt[]  PROGMEM = "%d";
const char rssiFmt[]    PROGMEM = "WiFi %ddBm";
const char iptxtFmt[]   PROGMEM = "%s";
const char voltxtFmt[]  PROGMEM = "\023\025%d%%";
const char bitrateFmt[] PROGMEM = "%d kBs";

/* MOVES  */                              /* { left, top, width } */
const MoveConfig clockMove     PROGMEM = { 0, 120, -1 };

// clang-format on
