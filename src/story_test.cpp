#include <cassert>
#include <iostream>
#include "match_setup.h"
int main() {
    csu::StoryProgress sp;
    assert(sp.chapter_idx == 0 && sp.wins == 0 && !sp.completed);
    for (int i = 0; i < csu::CONVERGENCE_STORY_COUNT - 1; ++i) {
        assert(!sp.IsFinalChapter());
        csu::MatchSetup m = sp.CurrentSetup();
        assert(csu::FindFighterSpec(m.p1_spec_id).id == m.p1_spec_id);
        assert(csu::FindStageSpec(m.stage_id).id == m.stage_id);
        sp.RecordChapterWin();
        assert(sp.chapter_idx == i + 1 && !sp.completed);
    }
    assert(sp.IsFinalChapter());
    sp.RecordChapterWin();
    assert(sp.completed && sp.wins == csu::CONVERGENCE_STORY_COUNT);
    sp.ResetStory();
    assert(sp.chapter_idx == 0 && sp.wins == 0 && !sp.completed);
    std::cout << "STORY_TEST_PASS" << std::endl;
    return 0;
}
