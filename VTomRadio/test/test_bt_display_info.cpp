#include "../src/core/bt_display_info.h"

#include <cassert>
#include <cstring>

int main() {
    char text[24];
    formatBtSampleRate(text, sizeof(text), 0);
    assert(strcmp(text, "---") == 0);
    formatBtSampleRate(text, sizeof(text), 48000);
    assert(strcmp(text, "48kHz") == 0);
    formatBtSampleRate(text, sizeof(text), 44100);
    assert(strcmp(text, "44.1kHz") == 0);
    formatBtSampleRate(text, sizeof(text), 11025);
    assert(strcmp(text, "11.025kHz") == 0);
    formatBtSampleRate(text, sizeof(text), 22050);
    assert(strcmp(text, "22.05kHz") == 0);
    formatBtSampleRate(text, sizeof(text), 999);
    assert(strcmp(text, "999Hz") == 0);
    return 0;
}
