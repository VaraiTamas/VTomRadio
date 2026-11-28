#include "menu_screen.h"
#if LVGL_UI_AVAILABLE
#include "screen_frame.h"
#include "../core/config.h"
#include "../core/display.h"
#include "../core/inputselect.h"
#include "../displays/display_select.h"
#include "../displays/tools/language.h"

namespace menu_ui {
namespace {
enum Icon : uint8_t { ICON_BACK, ICON_SOURCE, ICON_BLUETOOTH };

struct CardDef {
    const char* title;
    const char* subtitle;
    Icon icon;
    bool (*available)();
    void (*action)();
    bool initial;
};

bool always() { return true; }
bool bluetoothAvailable() { return inputSelect_available(INPUT_BLUETOOTH); }
void openPlayer() { display.putRequest(NEWMODE, PLAYER); }
void openSource() { display.putRequest(NEWMODE, INPUTSELECT); }
void openBluetooth() { display.putRequest(NEWMODE, BTDEVICES); }

// A new card only needs an entry here, an icon in buildIcon() and its texts in locale/language_*.h.
const CardDef cardDefs[] = {
    {LANG::const_MenuBack, LANG::const_MenuBackSub, ICON_BACK, always, openPlayer, false},
    {LANG::const_MenuSource, LANG::const_MenuSourceSub, ICON_SOURCE, always, openSource, true},
    {LANG::const_MenuBluetooth, LANG::const_MenuBluetoothSub, ICON_BLUETOOTH, bluetoothAvailable, openBluetooth, false},
};
constexpr int defCount = sizeof(cardDefs) / sizeof(cardDefs[0]);
constexpr int maxCards = 8;
static_assert(defCount <= maxCards, "increase maxCards");

constexpr int32_t unit = 256;
constexpr int dragThreshold = 10;
constexpr int animationMs = 180;
constexpr int maxIconParts = 6;

struct Card {
    const CardDef* def = nullptr;
    lv_obj_t* box = nullptr;
    lv_obj_t* icon = nullptr;
    lv_obj_t* title = nullptr;
    lv_obj_t* subtitle = nullptr;
    lv_obj_t* parts[maxIconParts] = {};
    lv_point_precise_t points[maxIconParts] = {};
    // Last applied values: LVGL redraws an object on every style setter call, even with an unchanged value.
    int shownW = -1, shownH = -1, shownFocus = -1;
    bool shownVisible = true;
};

struct Geometry {
    int x, y, w, h;
    int32_t focus;
};

lvgl_ui::ScreenFrame frame;
Card cards[maxCards];
lv_obj_t* dots[maxCards] = {};
int cardCount = 0;
int selected = 0;
int32_t position = 0;
int shownDot = -1;

int bigW, bigH, smallW, smallH, pitch, centerX, centerY;
int iconSize, titleHeight, subtitleHeight, textPad;
int dotsY, dotPitch, dotSmall, dotBig;

int16_t pressX = 0, lastX = 0, lastY = 0;
int32_t pressPosition = 0;
int32_t velocity = 0;
uint32_t lastMoveMs = 0;
bool dragging = false;

void animationStep(void*, int32_t value);

void stopAnimation() { lv_anim_delete(&position, animationStep); }

int nearest(int32_t pos) {
    int index = (pos + unit / 2) >> 8;
    return constrain(index, 0, cardCount - 1);
}

Geometry geometry(int index, int32_t pos) {
    const int32_t distance = index * unit - pos;
    const int32_t away = distance < 0 ? -distance : distance;
    Geometry g;
    g.focus = away >= unit ? 0 : unit - away;
    g.w = smallW + (bigW - smallW) * g.focus / unit;
    g.h = smallH + (bigH - smallH) * g.focus / unit;
    g.x = centerX + distance * pitch / unit - g.w / 2;
    g.y = centerY - g.h / 2;
    return g;
}

void updateDots(int active) {
    shownDot = active;
    const lv_color_t idle = lvgl_ui::color(config.theme.playlist[2]);
    const lv_color_t accent = lvgl_ui::color(config.theme.plcurrent);
    const int firstX = dsp.width() / 2 - (cardCount - 1) * dotPitch / 2;
    for (int i = 0; i < cardCount; ++i) {
        const int size = i == active ? dotBig : dotSmall;
        lv_obj_set_size(dots[i], size, size);
        lv_obj_set_pos(dots[i], firstX + i * dotPitch - size / 2, dotsY - size / 2);
        lv_obj_set_style_bg_color(dots[i], i == active ? accent : idle, 0);
    }
}

void paintIcon(const Card& card, lv_color_t color) {
    if (card.def->icon == ICON_SOURCE) {
        for (int i = 0; i < maxIconParts; ++i) lv_obj_set_style_bg_color(card.parts[i], color, 0);
    } else {
        lv_obj_set_style_line_color(card.parts[0], color, 0);
    }
}

void layout(int32_t pos) {
    const lv_color_t background = lvgl_ui::color(config.theme.background);
    const lv_color_t fill = lvgl_ui::color(config.theme.plcurrentfill);
    const lv_color_t accent = lvgl_ui::color(config.theme.plcurrent);
    const lv_color_t idleCard = lv_color_mix(fill, background, 110);
    const lv_color_t idleTitle = lvgl_ui::color(config.theme.playlist[0]);
    const lv_color_t idleSubtitle = lvgl_ui::color(config.theme.playlist[1]);
    const int screenWidth = dsp.width();
    for (int i = 0; i < cardCount; ++i) {
        Card& card = cards[i];
        const Geometry g = geometry(i, pos);
        const bool visible = g.x + g.w > 0 && g.x < screenWidth;
        if (visible != card.shownVisible) {
            lv_obj_set_hidden(card.box, !visible);
            card.shownVisible = visible;
        }
        if (!visible) continue;
        lv_obj_set_pos(card.box, g.x, g.y);
        if (g.w != card.shownW || g.h != card.shownH) {
            card.shownW = g.w;
            card.shownH = g.h;
            lv_obj_set_size(card.box, g.w, g.h);
            const int subtitleY = g.h - textPad - subtitleHeight;
            const int titleY = subtitleY - titleHeight;
            lv_obj_set_width(card.title, g.w);
            lv_obj_set_pos(card.title, 0, titleY);
            lv_obj_set_width(card.subtitle, g.w);
            lv_obj_set_pos(card.subtitle, 0, subtitleY);
            lv_obj_set_pos(card.icon, (g.w - iconSize) / 2, (titleY - iconSize) / 2);
        }
        const int focusStep = g.focus >> 4;
        if (focusStep == card.shownFocus) continue;
        card.shownFocus = focusStep;
        const lv_opa_t focus = focusStep >= 16 ? 255 : focusStep * 16;
        const lv_color_t titleColor = lv_color_mix(accent, idleTitle, focus);
        lv_obj_set_style_bg_color(card.box, lv_color_mix(fill, idleCard, focus), 0);
        lv_obj_set_style_border_color(card.box, accent, 0);
        lv_obj_set_style_border_opa(card.box, focus, 0);
        lv_obj_set_style_text_color(card.title, titleColor, 0);
        lv_obj_set_style_text_color(card.subtitle, lv_color_mix(accent, idleSubtitle, focus), 0);
        paintIcon(card, titleColor);
    }
    const int active = nearest(pos);
    if (active != shownDot) updateDots(active);
}

void animationStep(void*, int32_t value) {
    position = value;
    layout(value);
}

void animateTo(int index, bool animate = true) {
    selected = constrain(index, 0, cardCount - 1);
    stopAnimation();
    const int32_t target = selected * unit;
    if (position == target) {
        layout(position);
        return;
    }
    if (!animate) {
        position = target;
        layout(position);
        return;
    }
    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation, &position);
    lv_anim_set_values(&animation, position, target);
    lv_anim_set_duration(&animation, animationMs);
    lv_anim_set_exec_cb(&animation, animationStep);
    lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
    lv_anim_start(&animation);
}

void tap(int x, int y) {
    if (cardCount > 1 && abs(y - dotsY) <= dotBig + 8) {
        const int firstX = dsp.width() / 2 - (cardCount - 1) * dotPitch / 2;
        const int index = (x - firstX + dotPitch / 2 + dotPitch) / dotPitch - 1;
        if (index >= 0 && index < cardCount) {
            animateTo(index);
            return;
        }
    }
    for (int i = 0; i < cardCount; ++i) {
        const Geometry g = geometry(i, position);
        if (x >= g.x && x < g.x + g.w && y >= g.y && y < g.y + g.h) {
            if (i == selected) {
                activateSelected();
            } else {
                animateTo(i);
            }
            return;
        }
    }
    animateTo(selected);
}

void touchStart(const lv_point_t& point) {
    stopAnimation();
    pressX = lastX = point.x;
    lastY = point.y;
    pressPosition = position;
    velocity = 0;
    lastMoveMs = millis();
    dragging = false;
}

void touchMove(const lv_point_t& point) {
    if (!dragging) {
        lastX = point.x;
        lastY = point.y;
        if (abs(point.x - pressX) < dragThreshold) return;
        dragging = true;
        pressX = point.x;
        lastMoveMs = millis();
        return;
    }
    if (point.x == lastX) return;
    const uint32_t now = millis();
    if (now > lastMoveMs) velocity = (velocity + (point.x - lastX) * 1000 / int32_t(now - lastMoveMs)) / 2;
    lastX = point.x;
    lastY = point.y;
    lastMoveMs = now;
    const int32_t limit = (cardCount - 1) * unit + unit / 4;
    position = constrain(pressPosition - (point.x - pressX) * unit / pitch, -unit / 4, limit);
    layout(position);
}

void touchEnd() {
    if (!dragging) {
        tap(lastX, lastY);
        return;
    }
    dragging = false;
    // The pointer driver repeats the last point for ~120 ms after release, so only an older motion counts as stopped.
    if (millis() - lastMoveMs > 250) velocity = 0;
    animateTo(nearest(position - velocity * 31 / pitch));
}

void screenEvent(lv_event_t* event) {
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_KEY) {
        const uint32_t key = lv_event_get_key(event);
        if (key == LV_KEY_LEFT) animateTo(selected - 1, false);
        if (key == LV_KEY_RIGHT) animateTo(selected + 1, false);
        return;
    }
    lv_indev_t* input = lv_indev_active();
    if (!input || lv_indev_get_type(input) != LV_INDEV_TYPE_POINTER) return;
    lv_point_t point;
    lv_indev_get_point(input, &point);
    if (code == LV_EVENT_PRESSED) {
        touchStart(point);
    } else if (code == LV_EVENT_PRESSING) {
        touchMove(point);
    } else if (code == LV_EVENT_RELEASED) {
        touchEnd();
    }
}

lv_obj_t* plain(lv_obj_t* parent) {
    lv_obj_t* obj = lv_obj_create(parent);
    if (!obj) return nullptr;
    lv_obj_remove_style_all(obj);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    return obj;
}

lv_obj_t* createLabel(lv_obj_t* parent, const char* text, const lv_font_t* font) {
    lv_obj_t* label = lv_label_create(parent);
    if (!label) return nullptr;
    lv_obj_set_clickable(label, false);
    lv_obj_set_style_text_font(label, font, 0);
    lv_label_set_text(label, text);
    return label;
}

int textWidth(lv_obj_t* label) {
    lv_obj_update_layout(label);
    return lv_obj_get_width(label);
}

void buildPolyline(Card& card, const int8_t (*percent)[2], int count) {
    const int inset = lv_obj_get_style_line_width(card.parts[0], LV_PART_MAIN) / 2 + 1;
    for (int i = 0; i < count; ++i) {
        card.points[i].x = inset + percent[i][0] * (iconSize - 2 * inset) / 100;
        card.points[i].y = inset + percent[i][1] * (iconSize - 2 * inset) / 100;
    }
    lv_line_set_points(card.parts[0], card.points, count);
}

bool buildIcon(Card& card) {
    card.icon = plain(card.box);
    if (!card.icon) return false;
    lv_obj_set_size(card.icon, iconSize, iconSize);
    const int stroke = iconSize / 11 + 1;
    if (card.def->icon == ICON_SOURCE) {
        const int dot = stroke * 3 / 2 + 1;
        for (int row = 0; row < 3; ++row) {
            const int y = iconSize * (22 + 28 * row) / 100;
            lv_obj_t* bullet = plain(card.icon);
            lv_obj_t* bar = plain(card.icon);
            if (!bullet || !bar) return false;
            lv_obj_set_size(bullet, dot, dot);
            lv_obj_set_pos(bullet, 0, y - dot / 2);
            lv_obj_set_size(bar, iconSize * 56 / 100, stroke);
            lv_obj_set_pos(bar, iconSize * 38 / 100, y - stroke / 2);
            for (lv_obj_t* part : {bullet, bar}) {
                lv_obj_set_style_radius(part, LV_RADIUS_CIRCLE, 0);
                lv_obj_set_style_bg_opa(part, LV_OPA_COVER, 0);
            }
            card.parts[row * 2] = bullet;
            card.parts[row * 2 + 1] = bar;
        }
        return true;
    }
    card.parts[0] = lv_line_create(card.icon);
    if (!card.parts[0]) return false;
    lv_obj_set_clickable(card.parts[0], false);
    lv_obj_set_pos(card.parts[0], 0, 0);
    lv_obj_set_style_line_width(card.parts[0], iconSize / 18 + 1, 0);
    lv_obj_set_style_line_rounded(card.parts[0], true, 0);
    if (card.def->icon == ICON_BACK) {
        static const int8_t arrow[][2] = {{42, 20}, {12, 50}, {42, 80}, {12, 50}, {88, 50}};
        buildPolyline(card, arrow, 5);
    } else {
        static const int8_t rune[][2] = {{22, 30}, {78, 72}, {50, 95}, {50, 5}, {78, 28}, {22, 70}};
        buildPolyline(card, rune, 6);
    }
    return true;
}

bool fail(const char* what) {
    Serial.printf("[LVGL] Unable to create menu %s\n", what);
    frame.clear();
    for (auto& card : cards) card = Card();
    for (auto& dot : dots) dot = nullptr;
    cardCount = 0;
    return false;
}

void measure() {
    const int w = dsp.width(), h = dsp.height();
    const lv_font_t* large = lvgl_ui::largeFont();
    const lv_font_t* small = lvgl_ui::smallFont();
    titleHeight = lv_font_get_line_height(large);
    subtitleHeight = lv_font_get_line_height(small);
    textPad = h >= 300 ? 12 : 8;
    iconSize = h >= 300 ? 56 : 40;
    dotSmall = h >= 300 ? 6 : 5;
    dotBig = dotSmall + 4;
    dotPitch = dotBig + 8;
    lv_obj_update_layout(frame.footer());
    const int footerTop = h - 4 - lv_obj_get_height(frame.footer());
    const int areaTop = h / 8 + 8;
    const int areaBottom = footerTop - 22;
    centerX = w / 2;
    centerY = (areaTop + areaBottom) / 2;
    const int minSmallH = textPad + titleHeight + subtitleHeight + iconSize + 4;
    bigH = min(areaBottom - areaTop, max((areaBottom - areaTop) * 69 / 100, (minSmallH * 100 + 82) / 83));
    smallH = bigH * 83 / 100;
    iconSize = min(iconSize, smallH - textPad - titleHeight - subtitleHeight);
    bigW = bigH * 78 / 100;
    smallW = bigW * 82 / 100;
    dotsY = (centerY + bigH / 2 + footerTop) / 2;
}

bool initialize() {
    if (frame.view()) return true;
    if (!lvgl_ui::initialize() || !frame.create(LANG::const_MenuTitle, false, LANG::const_PlOpen, true)) return false;
    measure();
    int widest = 0;
    for (int i = 0; i < defCount; ++i) {
        const CardDef& def = cardDefs[i];
        if (!def.available()) continue;
        Card& card = cards[cardCount];
        card.def = &def;
        card.box = plain(frame.view());
        if (!card.box) return fail("card");
        lv_obj_set_style_radius(card.box, bigH / 9, 0);
        lv_obj_set_style_bg_opa(card.box, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(card.box, 2, 0);
        card.title = createLabel(card.box, def.title, lvgl_ui::largeFont());
        card.subtitle = createLabel(card.box, def.subtitle, lvgl_ui::smallFont());
        if (!card.title || !card.subtitle || !buildIcon(card)) return fail("card content");
        widest = max(widest, max(textWidth(card.title), textWidth(card.subtitle)));
        for (lv_obj_t* label : {card.title, card.subtitle}) {
            lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_CLIP);
            lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        }
        ++cardCount;
    }
    if (!cardCount) return fail("cards");
    for (int i = 0; i < cardCount; ++i) {
        dots[i] = plain(frame.view());
        if (!dots[i]) return fail("indicator");
        lv_obj_set_style_radius(dots[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(dots[i], LV_OPA_COVER, 0);
    }
    smallW = max(smallW, widest + 12);
    bigW = max(bigW, smallW + smallW / 6);
    pitch = (bigW + smallW) / 2 + dsp.width() / 40;
    return true;
}
}

bool show() {
    if (!initialize()) return false;
    selected = 0;
    for (int i = 0; i < cardCount; ++i) {
        if (cards[i].def->initial) selected = i;
    }
    stopAnimation();
    position = selected * unit;
    shownDot = -1;
    dragging = false;
    for (int i = 0; i < cardCount; ++i) {
        cards[i].shownW = cards[i].shownH = cards[i].shownFocus = -1;
    }
    frame.refreshTheme();
    lvgl_ui::activate(frame.view(), screenEvent, stopAnimation);
    layout(position);
    lvgl_ui::refresh();
    return true;
}

void move(int delta) {
    if (!frame.view() || !lvgl_ui::active(frame.view())) return;
    animateTo(selected + delta, false);
}

void activateSelected() {
    if (!frame.view() || !lvgl_ui::active(frame.view())) return;
    const CardDef* def = cards[selected].def;
    if (def && def->action) def->action();
}
}
#endif
