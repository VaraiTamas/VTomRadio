#include "stations_screen.h"
#if LVGL_UI_AVAILABLE
#include "stations_layout.h"
#include "screen_frame.h"
#include "../core/config.h"
#include "../core/display.h"
#include "../core/player.h"
#include "../displays/display_select.h"
#include "../displays/tools/language.h"
#include "../displays/widgets/widgetsconfig.h"

namespace stations_ui {
namespace {
using namespace layout;
lvgl_ui::ScreenFrame frame;
lv_obj_t* rows[rowCount] = {};
lv_obj_t* labels[rowCount] = {};
lv_obj_t* marker = nullptr;
lv_obj_t* track = nullptr;
int16_t pressY = 0;
int16_t dragY = 0;
bool dragged = false;
int rowHeight = 0;
int top = 0;
int trackTop = 0;
int trackHeight = 0;
lv_anim_t scrollAnimation;
// Names are cached in slots (station % cacheSize), so scrolling only loads the stations entering the window.
String nameCache[cacheSize];
int slotStation[cacheSize] = {};
int cacheLength = -1;
bool cacheNumbered = false;
int activeRow = -1;
int labelWidth = 0;
int shownMarkerY = -1;

// What was last applied to each row; LVGL repaints an object on every style or text setter, even for equal values.
struct RowState {
    bool valid;
    bool selected;
    uint16_t fill;
    uint16_t textColor;
};
RowState shownRows[rowCount] = {};

void selectIndex(int index) {
    int total = config.playlistLength();
    if (!total) return;
    while (index < 1) index += total;
    while (index > total) index -= total;
    display.currentPlItem = index;
    display.putRequest(DRAWPLAYLIST, index);
    config.screensaverTicks = 0;
    config.screensaverPlayingTicks = 0;
}

void screenEvent(lv_event_t* event) {
    lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(event);
        if (key == LV_KEY_LEFT) selectIndex(display.currentPlItem - 1);
        if (key == LV_KEY_RIGHT) selectIndex(display.currentPlItem + 1);
        return;
    }
    lv_indev_t* input = lv_indev_active();
    if (!input || lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        pressY = dragY = point.y;
        dragged = false;
    } else if (code == LV_EVENT_PRESSING) {
        int delta = dragY - point.y;
        if (abs(point.y - pressY) > 15) dragged = true;
        if (dragged && abs(delta) >= rowHeight) {
            int steps = delta / rowHeight;
            selectIndex(display.currentPlItem + dragSelectionDelta(steps, config.store.playlistMovingCursor));
            dragY -= steps * rowHeight;
        }
    } else if (code == LV_EVENT_RELEASED && !dragged) {
        int row = (pressY - top) / rowHeight;
        if (pressY >= top && row >= 0 && row < rowCount) {
            int target = firstStation(display.currentPlItem, config.store.playlistMovingCursor) + row;
            if (target >= 1 && target <= config.playlistLength()) {
                if (target == display.currentPlItem) {
                    display.putRequest(NEWMODE, PLAYER);
                    if (target != config.lastStation() || !player.isRunning()) {
                        display.putRequest(CLOSEPLAYLIST, target);
                    }
                } else {
                    selectIndex(target);
                }
            }
        }
    }
}

void stopScrolling() {
    if (activeRow >= 0) {
        lv_label_set_long_mode(labels[activeRow], LV_LABEL_LONG_MODE_CLIP);
        activeRow = -1;
    }
}

void resetCache() {
    for (auto& name : nameCache) name = "";
    for (auto& station : slotStation) station = 0;
    cacheLength = -1;
}

const char* cachedName(int station, int total) {
    if (station < 1 || station > total) return "";
    int slot = station % cacheSize;
    return slotStation[slot] == station ? nameCache[slot].c_str() : "";
}

bool loadNames(uint16_t selected, int total, int first) {
    if (cacheLength != total || cacheNumbered != config.store.numplaylist) {
        resetCache();
        cacheLength = total;
        cacheNumbered = config.store.numplaylist;
    }
    if (!total) return true;
    bool missing = false;
    for (int station = max(first, 1); station <= min(first + rowCount - 1, total); ++station) {
        if (slotStation[station % cacheSize] != station) missing = true;
    }
    if (!missing) return true;
    auto fs = config.SDPLFS();
    if (!fs) {
        Serial.println("[LVGL] Playlist filesystem unavailable");
        return false;
    }
    File playlist = fs->open(REAL_PLAYL, "r");
    File index = fs->open(REAL_INDEX, "r");
    if (!playlist || !index) {
        Serial.println("[LVGL] Cannot open playlist or index");
        return false;
    }
    for (int station = max(int(selected) - cacheRadius, 1); station <= min(int(selected) + cacheRadius, total); ++station) {
        int slot = station % cacheSize;
        if (slotStation[slot] == station) continue;
        slotStation[slot] = 0;
        nameCache[slot] = "";
        uint32_t offset;
        if (!index.seek((station - 1) * 4) || index.readBytes(reinterpret_cast<char*>(&offset), 4) != 4 || !playlist.seek(offset)) {
            Serial.printf("[LVGL] Cannot read playlist entry %d\n", station);
            return false;
        }
        String name = playlist.readStringUntil('\n');
        int tab = name.indexOf('\t');
        if (tab >= 0) name = name.substring(0, tab);
        name.trim();
        if (config.store.numplaylist) name = String(station) + ". " + name;
        nameCache[slot] = name;
        slotStation[slot] = station;
    }
    return true;
}

bool initialize() {
    if (frame.view()) return true;
    if (!lvgl_ui::initialize() || !frame.create(LANG::const_Stations, true)) return false;
    int w = dsp.width(), h = dsp.height();
    labelWidth = w - 58;
    rowHeight = lvgl_ui::listRowHeight(rowCount);
    top = (h - rowHeight * rowCount) / 2;
    trackTop = top + rowHeight / 2;
    trackHeight = rowHeight * rowCount - 12 - rowHeight / 2;
    lv_anim_init(&scrollAnimation);
    lv_anim_set_delay(&scrollAnimation, playlistConf.startscrolldelay);
    lv_anim_set_repeat_delay(&scrollAnimation, playlistConf.startscrolldelay);
    lv_anim_set_repeat_count(&scrollAnimation, LV_ANIM_REPEAT_INFINITE);

    for (int i = 0; i < rowCount; ++i) {
        rows[i] = lv_obj_create(frame.view());
        if (!rows[i]) {
            Serial.println("[LVGL] Unable to create playlist row");
            frame.clear();
            return false;
        }
        lv_obj_remove_style_all(rows[i]);
        lv_obj_set_size(rows[i], w - 36, rowHeight - 2);
        lv_obj_set_pos(rows[i], 10, top + i * rowHeight + 1);
        lv_obj_set_scrollable(rows[i], false);
        lv_obj_set_clickable(rows[i], false);
        lv_obj_set_style_radius(rows[i], 8, 0);
        labels[i] = lv_label_create(rows[i]);
        if (!labels[i]) {
            Serial.println("[LVGL] Unable to create playlist label");
            frame.clear();
            return false;
        }
        lv_obj_set_width(labels[i], LV_SIZE_CONTENT);
        lv_obj_set_style_max_width(labels[i], labelWidth, 0);
        lv_obj_set_style_text_font(labels[i], lvgl_ui::largeFont(), 0);
        lv_obj_align(labels[i], LV_ALIGN_LEFT_MID, 10, 0);
        lv_label_set_long_mode(labels[i], LV_LABEL_LONG_MODE_CLIP);
        lv_obj_set_style_anim(labels[i], &scrollAnimation, 0);
        lv_obj_set_style_anim_duration(labels[i],
            lv_anim_speed_clamped(1000 * playlistConf.scrolldelta / playlistConf.scrolltime, 300, 30000), 0);
    }
    track = lv_obj_create(frame.view());
    marker = lv_obj_create(frame.view());
    if (!track || !marker) {
        Serial.println("[LVGL] Unable to create playlist indicator");
        frame.clear();
        return false;
    }
    lv_obj_remove_style_all(track);
    lv_obj_set_size(track, 3, trackHeight);
    lv_obj_set_pos(track, w - 13, trackTop);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
    lv_obj_set_clickable(track, false);
    lv_obj_remove_style_all(marker);
    lv_obj_set_size(marker, 3, rowHeight / 2);
    lv_obj_set_style_bg_opa(marker, LV_OPA_COVER, 0);
    lv_obj_set_clickable(marker, false);
    return true;
}
}

bool show(uint16_t selected) {
    if (!initialize()) return false;
    resetCache();
    for (auto& row : shownRows) row.valid = false;
    shownMarkerY = -1;
    frame.setTitle(config.getMode() == PM_SDCARD || config.isDlnaMode() ? LANG::const_Playlist : LANG::const_Stations);
    frame.refreshTheme();
    lv_obj_set_style_bg_color(track, lvgl_ui::color(config.theme.playlist[2]), 0);
    lv_obj_set_style_bg_color(marker, lvgl_ui::color(config.theme.plcurrentfill), 0);
    lvgl_ui::activate(frame.view(), screenEvent, stopScrolling);
    update(selected);
    lvgl_ui::refresh();
    return true;
}

void update(uint16_t selected) {
    if (!frame.view() || !lvgl_ui::active(frame.view())) return;
    int total = config.playlistLength();
    char text[24];
    snprintf(text, sizeof(text), "%u / %d", total ? selected : 0, total);
    if (strcmp(lv_label_get_text(frame.counter()), text) != 0) {
        lv_label_set_text(frame.counter(), text);
        lv_obj_align(frame.counter(), LV_ALIGN_TOP_RIGHT, -12, 8);
    }
    int markerIndex = total > 0 ? constrain(int(selected) - 1, 0, total - 1) : 0;
    int markerY = trackTop + (total > 1 ? (trackHeight - rowHeight / 2) * markerIndex / (total - 1) : 0);
    if (markerY != shownMarkerY) {
        lv_obj_set_pos(marker, dsp.width() - 13, markerY);
        shownMarkerY = markerY;
    }
    bool moving = config.store.playlistMovingCursor;
    int first = firstStation(selected, moving);
    int selectedPos = selectedRow(selected, total, moving);
    loadNames(selected, total, first);
    if (activeRow != selectedPos) {
        if (activeRow >= 0) lv_label_set_long_mode(labels[activeRow], LV_LABEL_LONG_MODE_CLIP);
        if (selectedPos >= 0) lv_label_set_long_mode(labels[selectedPos], LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
        activeRow = selectedPos;
    }
    const uint16_t fill = config.theme.plcurrentfill;
    for (int i = 0; i < rowCount; ++i) {
        const char* name = cachedName(first + i, total);
        bool isSelected = i == selectedPos;
        RowState& shown = shownRows[i];
        if (!shown.valid || shown.fill != fill) lv_obj_set_style_bg_color(rows[i], lvgl_ui::color(fill), 0);
        if (!shown.valid || shown.selected != isSelected) {
            lv_obj_set_style_bg_opa(rows[i], isSelected ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
            // Only the scrolling row needs the full width; the others repaint just their text.
            lv_obj_set_width(labels[i], isSelected ? labelWidth : LV_SIZE_CONTENT);
        }
        int colorIndex = rowColorIndex(i, moving) - 1;
        uint16_t textColor = isSelected ? config.theme.plcurrent : config.theme.playlist[colorIndex];
        if (!shown.valid || shown.textColor != textColor) lv_obj_set_style_text_color(labels[i], lvgl_ui::color(textColor), 0);
        shown = {true, isSelected, fill, textColor};
        if (strcmp(lv_label_get_text(labels[i]), name) == 0) continue;
        if (isSelected) lv_anim_delete(labels[i], nullptr);
        lv_label_set_text(labels[i], name);
        lv_obj_align(labels[i], LV_ALIGN_LEFT_MID, 10, 0);
    }
}
}
#endif
