#include "roster_data.h"
#include "simulation.h"
static constexpr int32_t FLOOR_Y = 0;
static constexpr int32_t STAGE_WIDTH = 1920;
static constexpr int32_t MAX_DIST = 900;
#include <algorithm>

namespace csu {

void Simulation::InitMatch(FighterId p1_id, FighterId p2_id) {
    state_ = MatchState{};
    state_.round_timer_frames = 99 * 60;
    InitFighter(0, p1_id, 660,  1);
    InitFighter(1, p2_id, 1260, -1);
}

void Simulation::InitFighter(int idx, FighterId id, int32_t start_x, int8_t facing) {
    FighterSnapshot& f = state_.fighters[idx];
    f = FighterSnapshot{};
    f.id = id;
    f.pos_x = Fixed::FromInt(start_x);
    f.pos_y = Fixed::FromInt(FLOOR_Y);
    f.facing = facing;
    f.super_gauge = 100; // Start with 1.0 Bar in prototype for immediate testing

    const FighterSpec& spec = FindFighterSpec(static_cast<uint8_t>(id));
    f.style = (spec.style_id == 0) ? StyleType::RedPower : (spec.style_id == 1) ? StyleType::BlueCounter : StyleType::GreenParry;
    f.max_vitality = spec.max_vitality;
    f.max_stun = spec.max_stun;
    f.vitality = f.max_vitality;
    f.stun_meter = 0;
    for (int i = 0; i < 15; ++i) f.dir_history[i] = 5;
}

uint8_t Simulation::ToNumpad(uint16_t in, int8_t facing) const {
    bool up = (in & IN_UP) != 0;
    bool dn = (in & IN_DOWN) != 0;
    bool fwd = (facing == 1) ? ((in & IN_RIGHT) != 0) : ((in & IN_LEFT) != 0);
    bool bck = (facing == 1) ? ((in & IN_LEFT) != 0)  : ((in & IN_RIGHT) != 0);

    if (up && fwd) return 9;
    if (up && bck) return 7;
    if (up)        return 8;
    if (dn && fwd) return 3;
    if (dn && bck) return 1;
    if (dn)        return 2;
    if (fwd)       return 6;
    if (bck)       return 4;
    return 5;
}

bool Simulation::HasQuarterCircleForward(const FighterSnapshot& f) const {
    int stage = 0;
    for (int i = 11; i >= 0; --i) {
        uint8_t d = f.dir_history[i];
        if (stage == 0 && (d == 2 || d == 1)) stage = 1;
        else if (stage == 1 && d == 3)        stage = 2;
        else if (stage == 2 && d == 6)        return true;
    }
    return false;
}

bool Simulation::HasDoubleQuarterCircleForward(const FighterSnapshot& f) const {
    int qcf_count = 0;
    int stage = 0;
    for (int i = 14; i >= 0; --i) {
        uint8_t d = f.dir_history[i];
        if (stage == 0 && d == 2)      stage = 1;
        else if (stage == 1 && d == 3) stage = 2;
        else if (stage == 2 && d == 6) { ++qcf_count; stage = 0; }
    }
    return qcf_count >= 2;
}

void Simulation::Step(uint16_t p1_raw, uint16_t p2_raw) {
    state_.frame_number++;
    if (state_.round_timer_frames > 0) state_.round_timer_frames--;

    for (int i = 0; i < 2; ++i) {
        FighterSnapshot& f = state_.fighters[i];
        const FighterSnapshot& opp = state_.fighters[1 - i];
        if (f.state == ActionState::Idle || f.state == ActionState::WalkForward ||
            f.state == ActionState::WalkBackward || f.state == ActionState::Crouch) {
            if (opp.pos_x > f.pos_x) f.facing = 1;
            else if (opp.pos_x < f.pos_x) f.facing = -1;
        }
    }

    UpdateFighter(0, p1_raw);
    UpdateFighter(1, p2_raw);
    ResolvePushboxes();
    UpdateProjectiles();
    ResolveCombat();
}

void Simulation::UpdateFighter(int idx, uint16_t raw) {
    FighterSnapshot& f = state_.fighters[idx];
    if (f.hitstop_frames > 0) {
        f.hitstop_frames--;
        return;
    }

    if (f.parry_active_frames > 0)  f.parry_active_frames--;
    if (f.parry_lockout_frames > 0) f.parry_lockout_frames--;

    for (int i = 14; i > 0; --i) f.dir_history[i] = f.dir_history[i - 1];
    uint8_t dir = ToNumpad(raw, f.facing);
    f.dir_history[0] = dir;

    uint16_t pressed = raw & ~f.prev_input;
    uint16_t chord = pressed | f.leniency_buffer;
    f.leniency_buffer = pressed;
    f.prev_input = raw;

    int punch_count = ((chord & IN_LP) ? 1 : 0) + ((chord & IN_MP) ? 1 : 0) + ((chord & IN_HP) ? 1 : 0);
    int kick_count  = ((chord & IN_LK) ? 1 : 0) + ((chord & IN_MK) ? 1 : 0) + ((chord & IN_HK) ? 1 : 0);
    bool any_btn    = (punch_count + kick_count) > 0;
    bool double_btn = (punch_count >= 2) || (kick_count >= 2);
    bool kick_used  = (kick_count > 0) && (punch_count == 0);

    bool fresh_fwd_tap = (dir == 6 && f.dir_history[1] != 6 && f.dir_history[1] != 3 && f.dir_history[1] != 9);
    bool fresh_down_tap = (dir == 2 && f.dir_history[1] != 2 && f.dir_history[1] != 1 && f.dir_history[1] != 3);
    bool can_parry_state = (f.state == ActionState::Idle || f.state == ActionState::WalkForward ||
                            f.state == ActionState::Crouch || f.state == ActionState::Jump);
    bool valid_parry_dir = (f.state == ActionState::Jump) ? fresh_fwd_tap : (fresh_fwd_tap || fresh_down_tap);
    if (f.style == StyleType::GreenParry && valid_parry_dir &&
        f.parry_lockout_frames == 0 && can_parry_state) {
        f.parry_active_frames = 10;
        f.parry_lockout_frames = 23;
    }

    if (f.style == StyleType::BlueCounter && f.state == ActionState::Blockstun &&
        dir == 6 && double_btn && f.super_gauge >= 100) {
        f.super_gauge -= 100;
        f.state = ActionState::BlueCounter;
        f.state_frame = 0;
        f.state_duration = 26;
        f.attack_has_connected = false;
        f.vel_x = Fixed::FromInt(7) * f.facing;
        return;
    }

    bool is_neutral = (f.state == ActionState::Idle || f.state == ActionState::WalkForward ||
                       f.state == ActionState::WalkBackward || f.state == ActionState::Crouch);
    bool can_cancel = (f.state == ActionState::NormalAttack && f.attack_has_connected && f.state_frame <= 14);

    if ((is_neutral || can_cancel) && any_btn) {
        if (HasDoubleQuarterCircleForward(f) && double_btn && f.super_gauge >= COST_ULTRA) {
            f.super_gauge -= COST_ULTRA;
            f.state = ActionState::UltraMove;
            f.state_frame = 0;
            f.state_duration = (f.id == FighterId::Ryu) ? 46 : (f.id == FighterId::Charlie) ? 42 : 48;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                f.vel_x = Fixed::FromInt(6) * f.facing;
                f.vel_y = Fixed::FromInt(14);
            } else if (f.id == FighterId::Charlie) {
                f.vel_x = Fixed::FromInt(11) * f.facing;
            } else {
                f.vel_x = Fixed::FromInt(9) * f.facing;
            }
        } else if (HasDoubleQuarterCircleForward(f) && !double_btn && f.super_gauge >= COST_SUPER) {
            f.super_gauge -= COST_SUPER;
            f.state = ActionState::SuperMove;
            f.state_frame = 0;
            f.state_duration = (f.id == FighterId::Charlie) ? 38 : 36;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                for (auto& p : state_.projectiles) {
                    if (!p.active) {
                        p = ProjectileSnapshot{true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(95 * f.facing),
                             Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(15 * f.facing), 1650, 320, true};
                        break;
                    }
                }
            } else if (f.id == FighterId::Charlie) {
                for (auto& p : state_.projectiles) {
                    if (!p.active) {
                        p = ProjectileSnapshot{true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(95 * f.facing),
                             Fixed::FromInt(FLOOR_Y + 115), Fixed::FromInt(16 * f.facing), 1550, 280, true};
                        break;
                    }
                }
            } else {
                f.vel_x = Fixed::FromInt(11) * f.facing;
            }
        } else if (HasQuarterCircleForward(f) && double_btn && f.super_gauge >= COST_ENHANCED) {
            f.super_gauge -= COST_ENHANCED;
            f.state = ActionState::EnhancedMove;
            f.state_frame = 0;
            f.state_duration = 28;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                if (kick_used) {
                    f.vel_x = Fixed::FromInt(12) * f.facing;
                } else {
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = ProjectileSnapshot{true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(14 * f.facing), 1050, 230, true};
                            break;
                        }
                    }
                }
            } else if (f.id == FighterId::Charlie) {
                if (kick_used) {
                    f.vel_x = Fixed::FromInt(5) * f.facing;
                    f.vel_y = Fixed::FromInt(17);
                } else {
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = ProjectileSnapshot{true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(15 * f.facing), 1000, 210, true};
                            break;
                        }
                    }
                }
            } else {
                f.vel_x = Fixed::FromInt(11) * f.facing;
            }
        } else if (HasQuarterCircleForward(f) && !double_btn) {
            f.state = ActionState::SpecialMove;
            f.state_frame = 0;
            f.state_duration = 26;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                if (kick_used) {
                    f.vel_x = Fixed::FromInt(8) * f.facing;
                    f.vel_y = Fixed::FromInt(11);
                } else {
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = ProjectileSnapshot{true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(9 * f.facing), 700, 140, false};
                            break;
                        }
                    }
                }
            } else if (f.id == FighterId::Charlie) {
                if (kick_used) {
                    f.vel_x = Fixed::FromInt(3) * f.facing;
                    f.vel_y = Fixed::FromInt(15);
                } else {
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = ProjectileSnapshot{true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(11 * f.facing), 680, 120, false};
                            break;
                        }
                    }
                }
            } else {
                f.vel_x = Fixed::FromInt(8) * f.facing;
            }
        } else if (is_neutral) {
            f.state = ActionState::NormalAttack;
            f.state_frame = 0;
            bool heavy = (chord & (IN_HP | IN_HK)) != 0;
            bool med   = (chord & (IN_MP | IN_MK)) != 0;
            f.state_duration = heavy ? 24 : med ? 18 : 13;
            f.attack_has_connected = false;
            f.vel_x = Fixed(0);
        }
    } else if (is_neutral) {
        Fixed fwd_spd = (f.id == FighterId::Charlie) ? Fixed::FromRatio(47, 10) :
                        (f.id == FighterId::Ryu)     ? Fixed::FromRatio(46, 10) :
                                                       Fixed::FromRatio(43, 10);
        Fixed bck_spd = (f.id == FighterId::Charlie) ? Fixed::FromRatio(35, 10) :
                        (f.id == FighterId::Ryu)     ? Fixed::FromRatio(34, 10) :
                                                       Fixed::FromRatio(32, 10);

        if (dir == 7 || dir == 8 || dir == 9) {
            f.state = ActionState::Jump;
            f.state_frame = 0;
            f.state_duration = 38;
            f.vel_y = Fixed::FromInt(22);
            f.vel_x = (dir == 9) ? fwd_spd * f.facing : (dir == 7) ? -bck_spd * f.facing : Fixed(0);
        } else if (dir == 1 || dir == 2 || dir == 3) {
            f.state = ActionState::Crouch;
            f.vel_x = Fixed(0);
        } else if (dir == 6) {
            f.state = ActionState::WalkForward;
            f.vel_x = fwd_spd * f.facing;
        } else if (dir == 4) {
            f.state = ActionState::WalkBackward;
            f.vel_x = -bck_spd * f.facing;
        } else {
            f.state = ActionState::Idle;
            f.vel_x = Fixed(0);
        }
    }

    f.pos_x += f.vel_x;
    if (f.pos_y > Fixed::FromInt(FLOOR_Y) || f.vel_y > Fixed(0)) {
        f.pos_y += f.vel_y;
        f.vel_y -= Fixed::FromRatio(12, 10);
        if (f.pos_y <= Fixed::FromInt(FLOOR_Y)) {
            f.pos_y = Fixed::FromInt(FLOOR_Y);
            f.vel_y = Fixed(0);
            f.vel_x = Fixed(0);
            if (f.state == ActionState::Jump) f.state = ActionState::Idle;
        }
    } else {
        f.vel_x = f.vel_x * Fixed::FromRatio(82, 100);
    }

    if (f.state != ActionState::Idle && f.state != ActionState::WalkForward &&
        f.state != ActionState::WalkBackward && f.state != ActionState::Crouch &&
        f.state != ActionState::Jump) {
        f.state_frame++;
        if (f.state_frame >= f.state_duration) {
            f.state = ActionState::Idle;
            f.state_frame = 0;
            f.combo_count = 0;
        }
    }
}

void Simulation::ResolvePushboxes() {
    FighterSnapshot& p1 = state_.fighters[0];
    FighterSnapshot& p2 = state_.fighters[1];

    AABB b1 = ComputeBoxes(0).pushbox;
    AABB b2 = ComputeBoxes(1).pushbox;
    if (AABB::Overlaps(b1, b2)) {
        Fixed mid = Fixed((p1.pos_x.raw + p2.pos_x.raw) / 2);
        Fixed half_w = Fixed::FromInt(42);
        if (p1.pos_x <= p2.pos_x) {
            p1.pos_x = mid - half_w;
            p2.pos_x = mid + half_w;
        } else {
            p1.pos_x = mid + half_w;
            p2.pos_x = mid - half_w;
        }
    }

    for (int i = 0; i < 2; ++i) {
        if (state_.fighters[i].pos_x < Fixed::FromInt(120))  state_.fighters[i].pos_x = Fixed::FromInt(120);
        if (state_.fighters[i].pos_x > Fixed::FromInt(1800)) state_.fighters[i].pos_x = Fixed::FromInt(1800);
    }
    Fixed diff = p2.pos_x - p1.pos_x;
    if (diff > Fixed::FromInt(MAX_DIST)) {
        Fixed excess = Fixed((diff.raw - Fixed::FromInt(MAX_DIST).raw) / 2);
        p1.pos_x += excess;
        p2.pos_x -= excess;
    } else if (diff < -Fixed::FromInt(MAX_DIST)) {
        Fixed excess = Fixed((-Fixed::FromInt(MAX_DIST).raw - diff.raw) / 2);
        p1.pos_x -= excess;
        p2.pos_x += excess;
    }
}

void Simulation::UpdateProjectiles() {
    for (auto& p : state_.projectiles) {
        if (!p.active) continue;
        p.pos_x += p.vel_x;
        if (p.pos_x < Fixed::FromInt(0) || p.pos_x > Fixed::FromInt(STAGE_WIDTH)) {
            p.active = false;
            continue;
        }
        int def_idx = 1 - p.owner_idx;
        FighterSnapshot& def = state_.fighters[def_idx];
        AABB proj_box{p.pos_x - Fixed::FromInt(30), p.pos_y - Fixed::FromInt(30), Fixed::FromInt(60), Fixed::FromInt(60)};
        if (AABB::Overlaps(proj_box, ComputeBoxes(def_idx).hurtbox)) {
            p.active = false;
            bool holding_back = (def.dir_history[0] == 4 || def.dir_history[0] == 1 || def.dir_history[0] == 7);
            if (def.parry_active_frames > 0) {
                def.parry_active_frames = 0;
                def.parry_lockout_frames = 0;
                def.state = ActionState::GreenParrySuccess;
                def.state_frame = 0;
                def.state_duration = 8;
                def.hitstop_frames = 6;
                def.super_gauge = std::min<uint16_t>(300, def.super_gauge + 35);
            } else if (holding_back) {
                def.state = ActionState::Blockstun;
                def.state_frame = 0;
                def.state_duration = 14;
                def.hitstop_frames = 6;
                uint16_t chip = (state_.fighters[p.owner_idx].style == StyleType::RedPower)
                    ? static_cast<uint16_t>((p.chip_damage * 115) / 100) : p.chip_damage;
                def.vitality = (def.vitality > chip) ? (def.vitality - chip) : 0;
            } else {
                def.state = ActionState::Hitstun;
                def.state_frame = 0;
                def.state_duration = 18;
                def.hitstop_frames = 8;
                uint16_t dmg = (state_.fighters[p.owner_idx].style == StyleType::RedPower)
                    ? static_cast<uint16_t>((p.damage * 108) / 100) : p.damage;
                def.vitality = (def.vitality > dmg) ? (def.vitality - dmg) : 0;
            }
        }
    }
}

void Simulation::ResolveCombat() {
    for (int atk_idx = 0; atk_idx < 2; ++atk_idx) {
        int def_idx = 1 - atk_idx;
        FighterSnapshot& atk = state_.fighters[atk_idx];
        FighterSnapshot& def = state_.fighters[def_idx];

        ResolvedBoxes ab = ComputeBoxes(atk_idx);
        if (!ab.hitbox_active || atk.attack_has_connected) continue;

        ResolvedBoxes db = ComputeBoxes(def_idx);
        if (!AABB::Overlaps(ab.hitbox, db.hurtbox)) continue;

        atk.attack_has_connected = true;
        bool holding_back = (def.dir_history[0] == 4 || def.dir_history[0] == 1 || def.dir_history[0] == 7);

        if (def.parry_active_frames > 0) {
            def.parry_active_frames = 0;
            def.parry_lockout_frames = 0;
            def.state = ActionState::GreenParrySuccess;
            def.state_frame = 0;
            def.state_duration = 6;
            atk.hitstop_frames = 10;
            def.hitstop_frames = 6;
            def.super_gauge = std::min<uint16_t>(300, def.super_gauge + 40);
            continue;
        }

        uint16_t base_dmg = 450;
        uint16_t base_chip = 0;
        if (atk.state == ActionState::SpecialMove)  { base_dmg = (atk.id == FighterId::Alex) ? 920 : 850;  base_chip = 140; }
        if (atk.state == ActionState::EnhancedMove) { base_dmg = (atk.id == FighterId::Alex) ? 1380 : 1250; base_chip = 240; }
        if (atk.state == ActionState::SuperMove)    { base_dmg = (atk.id == FighterId::Ryu) ? 2550 : 2400;  base_chip = 420; }
        if (atk.state == ActionState::UltraMove)    { base_dmg = (atk.id == FighterId::Alex) ? 4100 : 3800;  base_chip = 650; }
        if (atk.state == ActionState::BlueCounter)  { base_dmg = 650;  base_chip = 0;   }

        if (holding_back) {
            def.state = ActionState::Blockstun;
            def.state_frame = 0;
            def.state_duration = 16;
            atk.hitstop_frames = 8;
            def.hitstop_frames = 8;
            def.vel_x = Fixed::FromInt(5) * atk.facing;

            uint16_t chip = (atk.style == StyleType::RedPower)
                ? static_cast<uint16_t>((base_chip * 115) / 100) : base_chip;
            if (atk.state == ActionState::BlueCounter) chip = 0;
            def.vitality = (def.vitality > chip) ? (def.vitality - chip) : 0;
            atk.super_gauge = std::min<uint16_t>(300, atk.super_gauge + 20);
            def.super_gauge = std::min<uint16_t>(300, def.super_gauge + 15);
            continue;
        }

        static constexpr uint16_t SCALE_TABLE[6] = {100, 100, 85, 70, 60, 50};
        uint8_t scale_idx = std::min<uint8_t>(5, def.combo_count);
        uint32_t dmg = (base_dmg * SCALE_TABLE[scale_idx]) / 100;
        if (atk.style == StyleType::RedPower) dmg = (dmg * 108) / 100;

        def.combo_count++;
        def.state = ActionState::Hitstun;
        def.state_frame = 0;
        def.state_duration = 20;
        atk.hitstop_frames = 10;
        def.hitstop_frames = 10;
        def.vel_x = Fixed::FromInt(7) * atk.facing;

        def.vitality = (def.vitality > dmg) ? (def.vitality - static_cast<uint16_t>(dmg)) : 0;
        def.stun_meter = std::min<uint16_t>(def.max_stun, def.stun_meter + 120);
        atk.super_gauge = std::min<uint16_t>(300, atk.super_gauge + 35);
    }
}

ResolvedBoxes Simulation::ComputeBoxes(int idx) const {
    const FighterSnapshot& f = state_.fighters[idx];
    ResolvedBoxes out{};

    bool crouching = (f.state == ActionState::Crouch);
    Fixed body_h = crouching ? Fixed::FromInt(135) : Fixed::FromInt(215);

    out.pushbox = {f.pos_x - Fixed::FromInt(42), f.pos_y, Fixed::FromInt(84), Fixed::FromInt(175)};
    out.hurtbox = {f.pos_x - Fixed::FromInt(54), f.pos_y, Fixed::FromInt(108), body_h};

    bool in_attack = (f.state == ActionState::NormalAttack || f.state == ActionState::SpecialMove ||
                      f.state == ActionState::EnhancedMove || f.state == ActionState::SuperMove ||
                      f.state == ActionState::UltraMove || f.state == ActionState::BlueCounter);
    if (in_attack && f.state_frame >= 4 && f.state_frame <= 9) {
        out.hitbox_active = true;
        Fixed reach = (f.state == ActionState::UltraMove || f.state == ActionState::SuperMove)
            ? Fixed::FromInt(175) : (f.id == FighterId::Alex) ? Fixed::FromInt(135) : Fixed::FromInt(120);
        Fixed hx = (f.facing == 1) ? (f.pos_x + Fixed::FromInt(30)) : (f.pos_x - Fixed::FromInt(30) - reach);
        out.hitbox = {hx, f.pos_y + Fixed::FromInt(85), reach, Fixed::FromInt(65)};
    }

    out.sensor_active = (f.parry_active_frames > 0);
    out.sensor_box = {f.pos_x - Fixed::FromInt(66), f.pos_y, Fixed::FromInt(132), body_h};

    if (in_attack && f.state_frame < 4) {
        out.proximity_active = true;
        Fixed px = (f.facing == 1) ? (f.pos_x + Fixed::FromInt(40)) : (f.pos_x - Fixed::FromInt(220));
        out.proximity_box = {px, f.pos_y, Fixed::FromInt(180), Fixed::FromInt(190)};
    }

    return out;
}

} // namespace csu