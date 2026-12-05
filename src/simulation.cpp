#include "simulation.h"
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

    if (id == FighterId::Ryu) {
        f.style = StyleType::RedPower;
        f.max_vitality = 10000;
        f.max_stun = 1000;
    } else if (id == FighterId::Charlie) {
        f.style = StyleType::BlueCounter;
        f.max_vitality = 10000;
        f.max_stun = 1000;
    } else {
        f.style = StyleType::GreenParry;
        f.max_vitality = 10750;
        f.max_stun = 1050;
    }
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

    // Green Style: 10-frame Parry on fresh forward (6) or down (2) tap
    bool fresh_parry_tap = (dir == 6 && f.dir_history[1] != 6 && f.dir_history[1] != 3 && f.dir_history[1] != 9) ||
                           (dir == 2 && f.dir_history[1] != 2 && f.dir_history[1] != 1 && f.dir_history[1] != 3);
    if (f.style == StyleType::GreenParry && fresh_parry_tap &&
        f.parry_lockout_frames == 0 &&
        (f.state == ActionState::Idle || f.state == ActionState::WalkForward || f.state == ActionState::Crouch)) {
        f.parry_active_frames = 10;
        f.parry_lockout_frames = 23;
    }

    // Blue Style: 1-Bar Blockstun Counter (6 + PP/KK)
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
        // 3-Bar ULTRA (2xQCF + PP/KK)
        if (HasDoubleQuarterCircleForward(f) && double_btn && f.super_gauge == 300) {
            f.super_gauge = 0;
            f.state = ActionState::UltraMove;
            f.state_frame = 0;
            f.state_duration = (f.id == FighterId::Ryu) ? 46 : (f.id == FighterId::Charlie) ? 42 : 48;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                f.vel_x = Fixed::FromInt(6) * f.facing;
                f.vel_y = Fixed::FromInt(14); // Shin Shoryuken rise
            } else if (f.id == FighterId::Charlie) {
                f.vel_x = Fixed::FromInt(11) * f.facing; // Crossfire Blitz
            } else {
                f.vel_x = Fixed::FromInt(9) * f.facing; // Alex Heavy Hammer
            }
        }
        // 2-Bar SUPER (2xQCF + P/K)
        else if (HasDoubleQuarterCircleForward(f) && !double_btn && f.super_gauge >= 200) {
            f.super_gauge -= 200;
            f.state = ActionState::SuperMove;
            f.state_frame = 0;
            f.state_duration = (f.id == FighterId::Charlie) ? 38 : 36;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                // Shinku Hadoken
                for (auto& p : state_.projectiles) {
                    if (!p.active) {
                        p = {true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(95 * f.facing),
                             Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(15 * f.facing), 1650, 320, true};
                        break;
                    }
                }
            } else if (f.id == FighterId::Charlie) {
                // Sonic Tempest
                for (auto& p : state_.projectiles) {
                    if (!p.active) {
                        p = {true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(95 * f.facing),
                             Fixed::FromInt(FLOOR_Y + 115), Fixed::FromInt(16 * f.facing), 1550, 280, true};
                        break;
                    }
                }
            } else {
                // Alex Hyper Bomb / Stun Gun lunge
                f.vel_x = Fixed::FromInt(11) * f.facing;
            }
        }
        // 0.5-Bar ENHANCED (QCF + PP/KK)
        else if (HasQuarterCircleForward(f) && double_btn && f.super_gauge >= 50) {
            f.super_gauge -= 50;
            f.state = ActionState::EnhancedMove;
            f.state_frame = 0;
            f.state_duration = 28;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                if (kick_used) {
                    // EX Tatsumaki forward spin
                    f.vel_x = Fixed::FromInt(12) * f.facing;
                } else {
                    // EX Hadoken
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = {true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(14 * f.facing), 1050, 230, true};
                            break;
                        }
                    }
                }
            } else if (f.id == FighterId::Charlie) {
                if (kick_used) {
                    // EX Somersault
                    f.vel_x = Fixed::FromInt(5) * f.facing;
                    f.vel_y = Fixed::FromInt(17);
                } else {
                    // EX Sonic Boom
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = {true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(15 * f.facing), 1000, 210, true};
                            break;
                        }
                    }
                }
            } else {
                // Alex EX Slash Elbow / Power Bomb dash
                f.vel_x = Fixed::FromInt(11) * f.facing;
            }
        }
        // 0-Bar SPECIAL (QCF + P/K)
        else if (HasQuarterCircleForward(f) && !double_btn) {
            f.state = ActionState::SpecialMove;
            f.state_frame = 0;
            f.state_duration = 26;
            f.attack_has_connected = false;
            if (f.id == FighterId::Ryu) {
                if (kick_used) {
                    // Tatsumaki / Rising Dragon anti-air lift
                    f.vel_x = Fixed::FromInt(8) * f.facing;
                    f.vel_y = Fixed::FromInt(11);
                } else {
                    // Hadoken
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = {true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(9 * f.facing), 700, 140, false};
                            break;
                        }
                    }
                }
            } else if (f.id == FighterId::Charlie) {
                if (kick_used) {
                    // Somersault anti-air
                    f.vel_x = Fixed::FromInt(3) * f.facing;
                    f.vel_y = Fixed::FromInt(15);
                } else {
                    // Sonic Boom
                    for (auto& p : state_.projectiles) {
                        if (!p.active) {
                            p = {true, static_cast<uint8_t>(idx), f.pos_x + Fixed::FromInt(90 * f.facing),
                                 Fixed::FromInt(FLOOR_Y + 110), Fixed::FromInt(11 * f.facing), 680, 120, false};
                            break;
                        }
                    }
                }
            } else {
                // Alex Flash Chop / Slash Elbow
                f.vel_x = Fixed::FromInt(8) * f.facing;
            }
        }
        // Standard Normal Attack
        else if (is_neutral) {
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

    // Physics Integration
    f.pos_x += f.vel_x;
    if (f.pos_y > Fixed::FromInt(FLOOR_Y) || f.vel