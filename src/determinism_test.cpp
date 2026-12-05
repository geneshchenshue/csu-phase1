#include "simulation.h"
#include <cstring>
#include <iostream>

using namespace csu;

static uint16_t FakeInput(int frame, int player) {
    uint16_t mask = 0;
    if (player == 0) {
        int cycle = frame % 60;
        if (cycle >= 1 && cycle <= 10)  mask |= IN_RIGHT;
        if (cycle >= 20 && cycle <= 22) mask |= IN_DOWN;
        if (cycle == 23)                mask |= (IN_DOWN | IN_RIGHT);
        if (cycle == 24)                mask |= (IN_RIGHT | IN_LP);
        if (cycle == 40)                mask |= IN_MK;
    } else {
        int cycle = frame % 75;
        if (cycle >= 5 && cycle <= 25)  mask |= IN_LEFT;
        if (cycle == 35)                mask |= IN_LP;
        if (cycle == 55)                mask |= IN_UP;
    }
    return mask;
}

int main() {
    constexpr int TOTAL_FRAMES = 3600;
    constexpr int CHECKPOINT_FRAME = 1200;
    constexpr int ROLLBACK_TO_FRAME = 1192;

    Simulation sim_a;
    sim_a.InitMatch(FighterId::Ryu, FighterId::Alex);
    for (int f = 0; f < TOTAL_FRAMES; ++f) {
        sim_a.Step(FakeInput(f, 0), FakeInput(f, 1));
    }
    const MatchState state_a = sim_a.SaveState();

    Simulation sim_b;
    sim_b.InitMatch(FighterId::Ryu, FighterId::Alex);
    MatchState saved_checkpoint{};

    for (int f = 0; f < TOTAL_FRAMES; ++f) {
        if (f == ROLLBACK_TO_FRAME) {
            saved_checkpoint = sim_b.SaveState();
        }
        if (f == CHECKPOINT_FRAME) {
            sim_b.LoadState(saved_checkpoint);
            for (int rf = ROLLBACK_TO_FRAME; rf < f; ++rf) {
                sim_b.Step(FakeInput(rf, 0), FakeInput(rf, 1));
            }
        }
        sim_b.Step(FakeInput(f, 0), FakeInput(f, 1));
    }
    const MatchState state_b = sim_b.SaveState();

    bool exact_match = (std::memcmp(&state_a, &state_b, sizeof(MatchState)) == 0);
    std::cout << "Snapshot size: " << sizeof(MatchState) << " bytes\n";
    std::cout << "Frame A: " << state_a.frame_number
              << " | P1 HP: " << state_a.fighters[0].vitality
              << " | P2 HP: " << state_a.fighters[1].vitality << "\n";
    std::cout << "Frame B: " << state_b.frame_number
              << " | P1 HP: " << state_b.fighters[0].vitality
              << " | P2 HP: " << state_b.fighters[1].vitality << "\n";
    std::cout << "Bit-exact match after 3600 frames: "
              << (exact_match ? "PASS" : "FAIL") << "\n";

    return exact_match ? 0 : 1;
}