#pragma once
#include <cstdint>
namespace csu {
struct FighterSpec { uint8_t id; const char* name; uint8_t style_id; uint16_t max_vitality; uint16_t max_stun; int32_t walk_fwd_num; int32_t walk_fwd_den; int32_t walk_bck_num; int32_t walk_bck_den; uint16_t special_dmg; uint16_t enhanced_dmg; uint16_t super_dmg; uint16_t ultra_dmg; };
struct StageSpec { uint16_t id; const char* name; int32_t width; int32_t max_camera_dist; int32_t floor_y; };
inline constexpr uint16_t COST_ENHANCED = 50, COST_SUPER = 200, COST_ULTRA = 300;
inline constexpr FighterSpec ROSTER_SPECS[] = {{0,"Ryu",0,10000,1000,46,10,34,10,850,1250,2550,3800},{1,"Charlie Nash",1,10000,1000,47,10,35,10,850,1250,2400,3800},{2,"Alex",2,10750,1050,43,10,32,10,920,1380,2400,4100}};
inline constexpr int ROSTER_SPEC_COUNT = 3;
inline constexpr StageSpec STAGE_SPECS[] = {{0,"Suzaku Castle Rooftop",1920,900,0}};
inline constexpr int STAGE_SPEC_COUNT = 1;

inline constexpr int TARGET_ROSTER_SIZE = 48;
inline constexpr int TARGET_STAGE_SIZE = 40;
struct StoryChapterSpec { uint8_t act; uint8_t chapter; const char* title; uint16_t stage_id; uint8_t p1_id; uint8_t p2_id; };
inline constexpr StoryChapterSpec CONVERGENCE_STORY[] = {{1,1,"Convergence Begins",0,0,1},{2,1,"Clash of Styles",0,1,2},{3,1,"Fractured Horizon",0,0,2},{4,1,"Rift Overdrive",0,2,0},{5,1,"1997: Final Convergence",0,0,2}};
inline constexpr int CONVERGENCE_STORY_COUNT = sizeof(CONVERGENCE_STORY)/sizeof(CONVERGENCE_STORY[0]);
}
