#include "rollback_engine.h"
#include <cstring>
#include <iostream>
using namespace csu;
static uint16_t P1In(int f) { return ((f % 45) == 10) ? IN_LP : ((f % 30 >= 2 && f % 30 <= 7) ? IN_RIGHT : 0); }
static uint16_t P2In(int f) { return (f == 420) ? (IN_DOWN | IN_RIGHT | IN_HP) : (((f % 50) == 20) ? IN_LEFT : 0); }
int main() {
    Simulation ref;
    ref.InitMatch(FighterId::Ryu, FighterId::Charlie);
    for (int f = 1; f <= 600; ++f) ref.Step(P1In(f), P2In(f));
    const MatchState ref_state = ref.SaveState();
    RollbackEngine rb;
    rb.Reset(FighterId::Ryu, FighterId::Charlie);
    for (int f = 1; f <= 600; ++f) {
        uint16_t pred_p2 = (f >= 420 && f < 425) ? 0 : P2In(f);
        bool p2_ok = !(f >= 420 && f < 425);
        rb.AdvanceFrame(P1In(f), pred_p2, true, p2_ok);
        if (f == 425) rb.ApplyRemoteInput(420, P2In(420));
    }
    bool match = (std::memcmp(&ref_state, &rb.CurrentState(), sizeof(MatchState)) == 0);
    std::cout << "Rollback frame 425->420 match: " << (match ? "PASS" : "FAIL") << "\n";
    return match ? 0 : 1;
}
