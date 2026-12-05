#include "../include/simulation.h"
#include <emscripten/emscripten.h>

static csu::Simulation g_sim;
static csu::MatchState g_rollback_slot;

extern "C" {

EMSCRIPTEN_KEEPALIVE
void csu_init(int p1_id, int p2_id) {
    g_sim.InitMatch(static_cast<csu::FighterId>(p1_id), static_cast<csu::FighterId>(p2_id));
}

EMSCRIPTEN_KEEPALIVE
void csu_step(uint16_t p1_input, uint16_t p2_input) {
    g_sim.Step(p1_input, p2_input);
}

EMSCRIPTEN_KEEPALIVE
void csu_save_snapshot() { g_sim.SaveState(g_rollback_slot); }

EMSCRIPTEN_KEEPALIVE
void csu_load_snapshot() { g_sim.LoadState(g_rollback_slot); }

// Returns flat int32 telemetry buffer for JS Canvas rendering
// [0..11]: P1 (x, y, hp, max_hp, stun, meter, state, facing, parry_frames, style, id, 0)
// [12..23]: P2 (same)
// [24..33]: P1 Pushbox (x,y,w,h), Hurtbox (x,y,w,h), HitActive, Hitbox(x,y,w,h), SensorActive, Sensor(x,y,w,h)
// [34..43]: P2 boxes (same)
// [44..55]: 4 Projectiles (active, x, y)
EMSCRIPTEN_KEEPALIVE
const int32_t* csu_get_render_state() {
    static int32_t buf[64];
    const auto& s = g_sim.State();

    for (int i = 0; i < 2; ++i) {
        int o = i * 12;
        const auto& f = s.fighters[i];
        buf[o + 0]  = f.pos_x.ToInt();
        buf[o + 1]  = f.pos_y.ToInt();
        buf[o + 2]  = f.vitality;
        buf[o + 3]  = f.max_vitality;
        buf[o + 4]  = f.stun_meter;
        buf[o + 5]  = f.super_gauge;
        buf[o + 6]  = static_cast<int32_t>(f.state);
        buf[o + 7]  = f.facing;
        buf[o + 8]  = f.parry_active_frames;
        buf[o + 9]  = static_cast<int32_t>(f.style);
        buf[o + 10] = static_cast<int32_t>(f.id);
        buf[o + 11] = f.parry_lockout_frames;

        auto b = g_sim.ComputeBoxes(i);
        int bo = 24 + i * 14;
        buf[bo + 0]  = b.pushbox.x.ToInt(); buf[bo + 1]  = b.pushbox.y.ToInt();
        buf[bo + 2]  = b.pushbox.w.ToInt(); buf[bo + 3]  = b.pushbox.h.ToInt();
        buf[bo + 4]  = b.hurtbox.x.ToInt(); buf[bo + 5]  = b.hurtbox.y.ToInt();
        buf[bo + 6]  = b.hurtbox.w.ToInt(); buf[bo + 7]  = b.hurtbox.h.ToInt();
        buf[bo + 8]  = b.hitbox_active ? 1 : 0;
        buf[bo + 9]  = b.hitbox.x.ToInt();  buf[bo + 10] = b.hitbox.y.ToInt();
        buf[bo + 11] = b.hitbox.w.ToInt();  buf[bo + 12] = b.hitbox.h.ToInt();
        buf[bo + 13] = b.sensor_active ? 1 : 0;
    }

    for (int p = 0; p < 4; ++p) {
        int po = 52 + p * 3;
        buf[po + 0] = s.projectiles[p].active ? 1 : 0;
        buf[po + 1] = s.projectiles[p].pos_x.ToInt();
        buf[po + 2] = s.projectiles[p].pos_y.ToInt();
    }
    return buf;
}

} // extern "C"