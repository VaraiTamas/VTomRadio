#include "../src/core/bt_role_protocol.h"

static_assert(btRoleFromModcfg(0) == BT_ROLE_SINK, "MODCFG=0 is sink");
static_assert(btRoleFromModcfg(1) == BT_ROLE_SOURCE, "MODCFG=1 is source");
static_assert(btRoleFromModcfg(2) == BT_ROLE_UNKNOWN, "unknown MODCFG value");

static_assert(btRoleFromProfile(171) == BT_ROLE_SINK, "PROFILE=171 is sink");
static_assert(btRoleFromProfile(339) == BT_ROLE_SOURCE, "PROFILE=339 is source");
static_assert(btRoleFromProfile(0) == BT_ROLE_UNKNOWN, "no role guessed");
static_assert(btRoleFromProfile(1) == BT_ROLE_UNKNOWN, "no role guessed");
static_assert(btRoleFromProfile(340) == BT_ROLE_UNKNOWN, "no role guessed");

static_assert(btRoleChangeCommand(false, BT_ROLE_SINK)[10] == '0', "MODCFG=0");
static_assert(btRoleChangeCommand(false, BT_ROLE_SOURCE)[10] == '1', "MODCFG=1");
static_assert(btRoleChangeCommand(true, BT_ROLE_SINK)[11] == '1', "PROFILE=171");
static_assert(btRoleChangeCommand(true, BT_ROLE_SOURCE)[11] == '3', "PROFILE=339");
static_assert(btRoleChangeCommand(true, BT_ROLE_UNKNOWN) == nullptr,
              "never write an unknown role");
static_assert(btRoleChangeCommand(false, BT_ROLE_UNKNOWN) == nullptr,
              "never write an unknown role");

int main() {
    // Only the exact query, not the role write, selects the ERROR heuristic.
    return btIsModcfgQuery("AT+MODCFG") && !btIsModcfgQuery("AT+MODCFG=1") &&
                   !btIsModcfgQuery(nullptr)
               ? 0
               : 1;
}
