#pragma once
#include "fixed_point.h"
#include <cstdint>

namespace csu {

// 16-bit Input Bitmask
enum InputFlags : uint16_t {
    IN_UP    = 1 << 0,
    IN_DOWN  = 1 << 1,
    IN_LEFT  = 1 << 2,
    IN_RIGHT = 1 << 3,
    IN_LP    = 1 << 4,
    IN_MP    = 1 << 5,
    IN_HP    = 1 << 6,
    IN_LK    = 1 << 7,
    IN_MK    = 1 << 8,
    IN_HK    = 1 << 9,
};

enum class StyleType : uint8_t {
    RedPower    = 0, // +8% damage, +15% chip, invincible reversals
    BlueCounter = 1, // 1-Bar blockstun Counter (6 + PP/KK)
    GreenParry  = 2  // 10f Parry window (6/2), 23f lockout
};

enum class FighterId : uint8_t {
    Ryu     = 0, // Red (Power)
    Charlie = 1, // Blue (Counter)
    Alex    = 2  // Green (Parry)
};

enum class ActionState : uint16_t {
    Idle = 0,
    WalkForward,
    WalkBackward,
    Crouch,
    Jump,
    DashForward,
    Backstep,
    Blockstun,
    Hitstun,
    NormalAttack,   // Light / Medium / Heavy
    SpecialMove,    // 0 Bars (Motion + P/K)
    EnhancedMove,   // 0.5 Bars (Motion + PP/KK)
    SuperMove,      // 2.0 Bars (Super + P/K)
    UltraMove,      // 3.0 Bars (Super + PP/KK)
    BlueCounter,    // 1.0 Bar (6 + PP/KK in blockstun)
    GreenParrySuccess
};

struct FighterSnapshot {
    FighterId   id;
    StyleType   style;
    Fixed       pos_x, pos_y;
    Fixed       vel_x, vel_y;
    int8_t      facing;              // +1 right, -1 left
    uint16_t    vitality;            // Max 10,000 (Alex 10,750)
    uint16_t    max_vitality;
    uint16_t    stun_meter;          // Max 1,000 (Alex 1,050)
    uint16_t    max_stun;
    uint16_t    super_gauge;         // 0..300 (50=0.5, 100=1.0, 200=2.0, 300=3.0)
    ActionState state;
    uint16_t    state_frame;
    uint16_t    state_duration;
    uint8_t     hitstop_frames;
    uint8_t     parry_active_frames; // 10f window (Green)
    uint8_t     parry_lockout_frames;// 23f penalty on whiffed tap
    uint8_t     combo_count;
    bool        attack_has_connected;
    uint16_t    prev_input;
    uint16_t    leniency_buffer;     // 2-frame simultaneous button leniency
    uint8_t     dir_history[15];     // Numpad directions (1..9)
};

struct ProjectileSnapshot {
    bool     active;
    uint8_t  owner_idx;
    Fixed    pos_x, pos_y;
    Fixed    vel_x;
    uint16_t damage;
    uint16_t chip_damage;
    bool     is_enhanced;
};

struct alignas(64) MatchState {
    uint32_t           frame_number;
    uint16_t           round_timer_frames; // 99s * 60 = 5940
    FighterSnapshot    fighters[2];
    ProjectileSnapshot projectiles[4];
    uint8_t            reserved_padding[48 * 1024 - 1024]; // Guarantees fixed 48 KB footprint
};

static_assert(sizeof(MatchState) <= 48 * 1024, "MatchState must fit inside 48 KB");

} // namespace csu