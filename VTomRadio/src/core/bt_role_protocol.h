#pragma once
// FSC-BT1058 source/sink role dialects. V2.1.0 firmware uses AT+MODCFG=0/1;
// V2.1.2 rejects AT+MODCFG and uses the AT+PROFILE bit field instead
// (decimal 171 = receiver/sink, 339 = transmitter/source).
#include <stdint.h>
#include <string.h>

enum btModuleRole_e : uint8_t {
    BT_ROLE_UNKNOWN = 0,
    BT_ROLE_SINK,
    BT_ROLE_SOURCE,
};

constexpr uint32_t BT_PROFILE_SINK = 171;
constexpr uint32_t BT_PROFILE_SOURCE = 339;

constexpr btModuleRole_e btRoleFromModcfg(uint32_t value) {
    return value == 0 ? BT_ROLE_SINK
                      : value == 1 ? BT_ROLE_SOURCE : BT_ROLE_UNKNOWN;
}

constexpr btModuleRole_e btRoleFromProfile(uint32_t value) {
    return value == BT_PROFILE_SINK
               ? BT_ROLE_SINK
               : value == BT_PROFILE_SOURCE ? BT_ROLE_SOURCE : BT_ROLE_UNKNOWN;
}

// Command that writes the given role, or nullptr for a non-role value.
constexpr const char* btRoleChangeCommand(bool profileDialect,
                                          btModuleRole_e role) {
    return role == BT_ROLE_UNKNOWN
               ? nullptr
               : profileDialect
                     ? (role == BT_ROLE_SOURCE ? "AT+PROFILE=339"
                                               : "AT+PROFILE=171")
                     : (role == BT_ROLE_SOURCE ? "AT+MODCFG=1" : "AT+MODCFG=0");
}

inline bool btIsModcfgQuery(const char* command) {
    return command && strcmp(command, "AT+MODCFG") == 0;
}
