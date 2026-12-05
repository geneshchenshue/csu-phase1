#pragma once
#include "snapshot.h"

namespace csu {

struct ResolvedBoxes {
    AABB pushbox{};
    AABB hurtbox{};
    bool hitbox_active = false;
    AABB hitbox{};
    bool sensor_active = false;
    AABB sensor_box{};
    bool proximity_active = false;
    AABB proximity_box{};
};

class Simulation {
public:
    void InitMatch(FighterId p1_id, FighterId p2_id);
    void Step(uint16_t p1_raw, uint16_t p2_raw);

    MatchState SaveState() const { return state_; }
    void LoadState(const MatchState& s) { state_ = s; }

    ResolvedBoxes ComputeBoxes(int idx) const;

private:
    MatchState state_{};

    void InitFighter(int idx, FighterId id, int32_t start_x, int8_t facing);
    uint8_t ToNumpad(uint16_t in, int8_t facing) const;
    bool HasQuarterCircleForward(const FighterSnapshot& f) const;
    bool HasDoubleQuarterCircleForward(const FighterSnapshot& f) const;
    void UpdateFighter(int idx, uint16_t raw);
    void ResolvePushboxes();
    void UpdateProjectiles();
    void ResolveCombat();
};

} // namespace csu