#pragma once
#include "snapshot.h"

namespace csu {

struct ResolvedBoxes {
    AABB pushbox;
    AABB hurtbox;
    AABB hitbox;
    bool hitbox_active;
    AABB sensor_box;     // Throw / Parry sensor
    bool sensor_active;
    AABB proximity_box;
    bool proximity_active;
};

class Simulation {
public:
    static constexpr int32_t STAGE_WIDTH  = 1920;
    static constexpr int32_t STAGE_HEIGHT = 1080;
    static constexpr int32_t FLOOR_Y      = 120;
    static constexpr int32_t MAX_DIST     = 1560;

    void InitMatch(FighterId p1_id, FighterId p2_id);
    void Step(uint16_t p1_raw_input, uint16_t p2_raw_input);

    const MatchState& State() const { return state_; }
    void SaveState(MatchState& out) const { out = state_; }
    void LoadState(const MatchState& in) { state_ = in; }

    ResolvedBoxes ComputeBoxes(int idx) const;

private:
    MatchState state_{};

    void InitFighter(int idx, FighterId id, int32_t start_x, int8_t facing);
    void UpdateFighter(int idx, uint16_t raw_input);
    void ResolvePushboxes();
    void ResolveCombat();
    void UpdateProjectiles();
    uint8_t ToNumpad(uint16_t input, int8_t facing) const;
    bool HasQuarterCircleForward(const FighterSnapshot& f) const;
    bool HasDoubleQuarterCircleForward(const FighterSnapshot& f) const;
};

} // namespace csu