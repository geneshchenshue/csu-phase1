#pragma once
#include <cstdint>
#include "roster_data.h"
#include "simulation.h"
namespace csu {
struct MatchSetup { uint8_t p1_spec_id = 0; uint8_t p2_spec_id = 1; uint16_t stage_id = 0; int32_t frame_limit = 3600; };
inline MatchSetup SetupFromStoryChapter(int chapter_idx, int32_t frame_limit = 3600) { const StoryChapterSpec& ch = GetStoryChapter(chapter_idx); return MatchSetup{ch.p1_id, ch.p2_id, ch.stage_id, frame_limit}; 
}
inline FighterId ToFighterId(uint8_t spec_id) {
    return (spec_id <= static_cast<uint8_t>(FighterId::Alex)) ? static_cast<FighterId>(spec_id) : FighterId::Ryu;
}

inline void ApplyMatchSetup(Simulation& sim, const MatchSetup& setup) {
    const FighterSpec& f1 = FindFighterSpec(setup.p1_spec_id);
    const FighterSpec& f2 = FindFighterSpec(setup.p2_spec_id);
    (void)FindStageSpec(setup.stage_id);
    sim.InitMatch(ToFighterId(f1.id), ToFighterId(f2.id));
}

struct StoryProgress { int chapter_idx = 0; int wins = 0; bool completed = false; inline MatchSetup CurrentSetup(int32_t frame_limit = 3600) const { return SetupFromStoryChapter(chapter_idx, frame_limit); } inline bool IsFinalChapter() const { return chapter_idx + 1 >= CONVERGENCE_STORY_COUNT; } inline void RecordChapterWin() { ++wins; if (IsFinalChapter()) { completed = true; } else { ++chapter_idx; } } inline void ResetStory() { chapter_idx = 0; wins = 0; completed = false; } };
}
