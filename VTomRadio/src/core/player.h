#pragma once
#include <source_location>
#include "../audioI2S/Audio.h"

#ifndef MQTT_BURL_SIZE
  #define MQTT_BURL_SIZE 512
#endif

#ifndef PLQ_SEND_DELAY
  #define PLQ_SEND_DELAY pdMS_TO_TICKS(1000)  //portMAX_DELAY
#endif
enum playerRequestType_e : uint8_t {
  PR_PLAY = 1,
  PR_STOP = 2,
  PR_PREV = 3,
  PR_NEXT = 4,
  PR_VOL = 5,
  PR_CHECKSD = 6,
  PR_VUTONUS = 7,
  PR_BURL = 8,
  PR_TOGGLE = 9,
  PR_URL = 10,
  PR_RESTART = 11  // automatic restart of the current station (stall watchdog): continues its connection budget
};
struct playerRequestParams_t {
  playerRequestType_e type;
  int payload;
  std::source_location origin = std::source_location::current();
};

enum plStatus_e : uint8_t {
  PLAYING = 1,
  STOPPED = 2
};

class Player : public Audio {
private:
  uint32_t _volTicks; /* delayed volume save  */
  bool _volTimer;     /* delayed volume save  */
  uint8_t _muteVol = 0; /* (MB) volume before mute, 0 = not muted */
  uint32_t    _resumeFilePos;
  plStatus_e _status;
  //char        _plError[PLERR_LN];
private:
  void _stop(bool alreadyStopped = false, std::source_location origin = std::source_location::current());
  void _play(uint16_t stationId);
  void _loadVol();
  int8_t uiToDb(int8_t uiVal);
  bool _hasError;
  volatile bool _updateLock = false;
  bool _blockedByUpdate(const playerRequestParams_t &request) const;
  // Buffers for PR_URL request
  // (fixed sizes to avoid dependency on BUFLEN macro)
  char _urlBuf[512];
  char _nameBuf[192];

public:
  bool lockOutput = true;
  bool resumeAfterUrl = false;
  volatile bool connproc = true;
  uint32_t sd_min, sd_max;
#ifdef MQTT_ROOT_TOPIC
  char burl[MQTT_BURL_SIZE]; /* buffer for browseUrl  */
#endif
public:
  Player();
  void init();
  void loop();
  void initHeaders(const char *file);
  void setError();
  void setError(const char *e);
  bool sendCommand(playerRequestParams_t request);
  bool sendCommandNoWait(playerRequestParams_t request);
  bool readyForWebStation() const;
  bool wantsPlayback() const;
  bool sendCommandFirst(playerRequestParams_t request);
  void resetQueue();
  // Firmware/filesystem update: stops playback and refuses start commands until endUpdate() (or reboot).
  void beginUpdate();
  void endUpdate() { _updateLock = false; }
  bool updateLocked() const { return _updateLock; }
#ifdef MQTT_ROOT_TOPIC
  void browseUrl();
#endif
  bool remoteStationName = false;
  plStatus_e status() {
    return _status;
  }
  void prev();
  void next();
  void toggle(std::source_location origin = std::source_location::current());
  void stepVol(bool up);
  void setVol(uint8_t volume);
  void toggleMute(); /* (MB) IR mute / unmute */
  bool isMuted();    /* (MB) muted with the MUTE button */
  uint8_t volToI2S(uint8_t volume);
  void setVolumeCurveDbLut(const float *dbValues, size_t count);
  void setVolumeCurveDbPoint(uint8_t index, float dbValue);
  float getVolumeCurveDbPoint(uint8_t index) const;
  void resetVolumeCurveDbLut();
  void setTone(int8_t bass, int8_t mid, int8_t treble);
  void stopInfo();
  // Play arbitrary URL (used by presets). Executed in player task via queue.
  void playUrl(const char *url, const char *name = nullptr);
  void setOutputPins(bool isPlaying);
  void setResumeFilePos(uint32_t pos) { _resumeFilePos = pos; }
};

extern Player player;

extern __attribute__((weak)) void player_on_start_play();
extern __attribute__((weak)) void player_on_stop_play();
extern __attribute__((weak)) void player_on_track_change();
extern __attribute__((weak)) void player_on_station_change();
