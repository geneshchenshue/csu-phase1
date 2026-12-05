#pragma once
#include <cstdint>
#include <cstring>
#include "simulation.h"
namespace csu {
inline constexpr int ROLLBACK_MAX_FRAMES = 8;
struct FrameRecord { int32_t frame = -1; uint16_t p1_input = 0; uint16_t p2_input = 0; bool p1_confirmed = false; bool p2_confirmed = false; MatchState state{}; };
class RollbackEngine {
public:
    void Reset(FighterId p1_id, FighterId p2_id) { sim_.InitMatch(p1_id, p2_id); history_[0] = FrameRecord{0, 0, 0, true, true, sim_.SaveState()}; current_frame_ = 0; }
    void AdvanceFrame(uint16_t p1_in, uint16_t p2_in, bool p1_ok = true, bool p2_ok = false) { int32_t next_f = current_frame_ + 1; sim_.Step(p1_in, p2_in); FrameRecord& rec = Slot(next_f); rec = FrameRecord{next_f, p1_in, p2_in, p1_ok, p2_ok, sim_.SaveState()}; current_frame_ = next_f; }
    bool ApplyRemoteInput(int32_t target_frame, uint16_t remote_p2_in) { if (target_frame > current_frame_ || (current_frame_ - target_frame) >= ROLLBACK_MAX_FRAMES) return false; FrameRecord& target_rec = Slot(target_frame); if (target_rec.p2_confirmed && target_rec.p2_input == remote_p2_in) return true; target_rec.p2_input = remote_p2_in; target_rec.p2_confirmed = true; if (target_frame == current_frame_) { sim_.LoadState(target_rec.state); return true; } int32_t restore_from = target_frame - 1; if (restore_from < 0 || (current_frame_ - restore_from) >= ROLLBACK_MAX_FRAMES) return false; sim_.LoadState(Slot(restore_from).state); for (int32_t f = target_frame; f <= current_frame_; ++f) { FrameRecord& r = Slot(f); uint16_t p2_use = (f == target_frame) ? remote_p2_in : r.p2_input; sim_.Step(r.p1_input, p2_use); r.p2_input = p2_use; r.state = sim_.SaveState(); } return true; }
    int32_t CurrentFrame() const { return current_frame_; }
    const MatchState& CurrentState() const { return history_[((current_frame_ % ROLLBACK_MAX_FRAMES) + ROLLBACK_MAX_FRAMES) % ROLLBACK_MAX_FRAMES].state; }
private:
    Simulation sim_{};
    FrameRecord history_[ROLLBACK_MAX_FRAMES]{};
    int32_t current_frame_ = 0;
    FrameRecord& Slot(int32_t frame) { int idx = frame % ROLLBACK_MAX_FRAMES; if (idx < 0) idx += ROLLBACK_MAX_FRAMES; return history_[idx]; }
};
}
