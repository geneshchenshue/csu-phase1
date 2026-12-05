#include <cassert>
#include <iostream>
#include "roster_data.h"
int main() {
    assert(csu::ROSTER_SPEC_COUNT == 48);
    assert(csu::STAGE_SPEC_COUNT == 40);
    for (int i = 0; i < csu::ROSTER_SPEC_COUNT; ++i) {
        const auto& f = csu::FindFighterSpec(i);
        assert(f.id == i && f.name != nullptr);
    }
    for (int i = 0; i < csu::STAGE_SPEC_COUNT; ++i) {
        const auto& st = csu::FindStageSpec(i);
        assert(st.id == i && st.name != nullptr);
    }
    assert(csu::FindFighterSpec(-1).id == csu::FindFighterSpec(0).id);
    assert(csu::FindStageSpec(999).id == csu::FindStageSpec(0).id);
    std::cout << "ROSTER_TEST_PASS" << std::endl;
    return 0;
}
