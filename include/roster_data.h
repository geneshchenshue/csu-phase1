#pragma once
#include <cstdint>
namespace csu {
struct FighterSpec { uint8_t id; const char* name; uint8_t style_id; uint16_t max_vitality; uint16_t max_stun; int32_t walk_fwd_num; int32_t walk_fwd_den; int32_t walk_bck_num; int32_t walk_bck_den; uint16_t special_dmg; uint16_t enhanced_dmg; uint16_t super_dmg; uint16_t ultra_dmg; };
struct StageSpec { uint16_t id; const char* name; int32_t width; int32_t max_camera_dist; int32_t floor_y; };
inline constexpr uint16_t COST_ENHANCED = 50, COST_SUPER = 200, COST_ULTRA = 300;
inline constexpr FighterSpec ROSTER_SPECS[] = {
    {0,  "Ryu",               0, 10000, 1000, 46, 10, 34, 10, 850, 1250, 2550, 3800},
    {1,  "Charlie Nash",      1, 10000, 1000, 47, 10, 35, 10, 850, 1250, 2400, 3800},
    {2,  "Alex",              2, 10750, 1050, 43, 10, 32, 10, 920, 1380, 2400, 4100},
    {3,  "Ken Masters",       0, 10000, 1000, 48, 10, 35, 10, 860, 1300, 2600, 3850},
    {4,  "Chun-Li",           2,  9500,  950, 52, 10, 40, 10, 780, 1180, 2450, 3700},
    {5,  "Guile",             1, 10250, 1000, 44, 10, 34, 10, 840, 1240, 2450, 3750},
    {6,  "Akuma",             0,  9250,  950, 50, 10, 38, 10, 950, 1400, 2750, 4200},
    {7,  "Morrigan Aensland", 2,  9500,  950, 51, 10, 39, 10, 800, 1200, 2500, 3750},
    {8,  "Demitri Maximoff",  1, 10000, 1000, 47, 10, 35, 10, 860, 1260, 2500, 3850},
    {9,  "Kyo Kusanagi",      0, 10000, 1000, 47, 10, 35, 10, 870, 1280, 2550, 3900},
    {10, "Terry Bogard",      1, 10250, 1000, 46, 10, 34, 10, 860, 1260, 2500, 3850},
    {11, "Cammy White",       2,  9500,  950, 53, 10, 41, 10, 800, 1200, 2500, 3750},
    {12, "Sagat",             0, 10750, 1050, 42, 10, 31, 10, 930, 1380, 2650, 4100},
    {13, "M. Bison",          0, 10500, 1050, 46, 10, 34, 10, 910, 1340, 2650, 4050},
    {14, "Sakura Kasugano",   2,  9500,  950, 50, 10, 38, 10, 810, 1220, 2500, 3750},
    {15, "Rose",              1,  9750, 1000, 46, 10, 35, 10, 830, 1230, 2450, 3800},
    {16, "Zangief",           0, 11500, 1100, 38, 10, 28, 10, 980, 1450, 2700, 4300},
    {17, "Ibuki",             2,  9250,  950, 54, 10, 42, 10, 770, 1160, 2450, 3650},
    {18, "Dudley",            2, 10250, 1000, 47, 10, 35, 10, 880, 1320, 2600, 3950},
    {19, "Yun",               2,  9500,  950, 52, 10, 40, 10, 810, 1210, 2500, 3750},
    {20, "Felicia",           2,  9250,  950, 55, 10, 43, 10, 780, 1170, 2450, 3650},
    {21, "Jon Talbain",       0,  9750, 1000, 51, 10, 39, 10, 860, 1280, 2600, 3900},
    {22, "Iori Yagami",       0,  9750, 1000, 49, 10, 37, 10, 890, 1320, 2650, 4000},
    {23, "Mai Shiranui",      1,  9500,  950, 51, 10, 39, 10, 800, 1200, 2450, 3750},
    {24, "Terry Bogard", 0, 9500, 950, 43, 10, 36, 10, 780, 1180, 2650, 3700},
    {25, "Kyo Kusanagi", 1, 10000, 1000, 44, 10, 37, 10, 815, 1225, 2450, 3780},
    {26, "Akuma", 2, 10500, 950, 45, 10, 38, 10, 850, 1270, 2500, 3860},
    {27, "Morrigan Aensland", 0, 11000, 1000, 46, 10, 39, 10, 885, 1315, 2550, 3940},
    {28, "Demitri Maximoff", 1, 9500, 950, 47, 10, 40, 10, 920, 1360, 2600, 4020},
    {29, "Strider Hiryu", 2, 10000, 1000, 48, 10, 41, 10, 955, 1405, 2650, 4100},
    {30, "Mega Man X", 0, 10500, 950, 49, 10, 32, 10, 780, 1180, 2450, 3700},
    {31, "Zero", 1, 11000, 1000, 50, 10, 33, 10, 815, 1225, 2500, 3780},
    {32, "Geese Howard", 2, 9500, 950, 51, 10, 34, 10, 850, 1270, 2550, 3860},
    {33, "Wolfgang Krauser", 0, 10000, 1000, 52, 10, 35, 10, 885, 1315, 2600, 3940},
    {34, "Rugal Bernstein", 1, 10500, 950, 53, 10, 36, 10, 920, 1360, 2650, 4020},
    {35, "Haohmaru", 2, 11000, 1000, 54, 10, 37, 10, 955, 1405, 2450, 4100},
    {36, "Nakoruru", 0, 9500, 950, 43, 10, 38, 10, 780, 1180, 2500, 3700},
    {37, "Jin Kazama", 1, 10000, 1000, 44, 10, 39, 10, 815, 1225, 2550, 3780},
    {38, "Kazuya Mishima", 2, 10500, 950, 45, 10, 40, 10, 850, 1270, 2600, 3860},
    {39, "Heihachi Mishima", 0, 11000, 1000, 46, 10, 41, 10, 885, 1315, 2650, 3940},
    {40, "Sol Badguy", 1, 9500, 950, 47, 10, 32, 10, 920, 1360, 2450, 4020},
    {41, "Ky Kiske", 2, 10000, 1000, 48, 10, 33, 10, 955, 1405, 2500, 4100},
    {42, "Akira Yuki", 0, 10500, 950, 49, 10, 34, 10, 780, 1180, 2550, 3700},
    {43, "Pai Chan", 1, 11000, 1000, 50, 10, 35, 10, 815, 1225, 2600, 3780},
    {44, "King", 2, 9500, 950, 51, 10, 36, 10, 850, 1270, 2650, 3860},
    {45, "Yoshimitsu", 0, 10000, 1000, 52, 10, 37, 10, 885, 1315, 2450, 3940},
    {46, "Hwoarang", 1, 10500, 950, 53, 10, 38, 10, 920, 1360, 2500, 4020},
    {47, "Gill", 2, 11000, 1000, 54, 10, 39, 10, 955, 1405, 2550, 4100},
};
inline constexpr int ROSTER_SPEC_COUNT = static_cast<int>(sizeof(ROSTER_SPECS) / sizeof(ROSTER_SPECS[0]));
inline constexpr StageSpec STAGE_SPECS[] = {
    {0,  "Suzaku Castle Rooftop",   1920, 900, 0},
    {1,  "USAF Air Force Base",     1920, 900, 0},
    {2,  "Manhattan Dockyard",      1920, 900, 0},
    {3,  "Shadow Castle Courtyard", 1920, 900, 0},
    {4,  "Bison Temple Sanctum",    1920, 900, 0},
    {5,  "Ayutthaya Ruins",         1920, 900, 0},
    {6,  "Beijing Shopping Street", 1920, 900, 0},
    {7,  "Gokuento Volcanic Isle",  1920, 900, 0},
    {8,  "London Clocktower Plaza", 1920, 900, 0},
    {9,  "Esaka Station Overpass",  1920, 900, 0},
    {10, "Southtown Harbor",        1920, 900, 0},
    {11, "Darkstalker Moonlit Roof",1920, 900, 0},
    {12, "Stage 12", 1920, 900, 0},
    {13, "Stage 13", 1920, 900, 0},
    {14, "Stage 14", 1920, 900, 0},
    {15, "Stage 15", 1920, 900, 0},
    {16, "Stage 16", 1920, 900, 0},
    {17, "Stage 17", 1920, 900, 0},
    {18, "Stage 18", 1920, 900, 0},
    {19, "Stage 19", 1920, 900, 0},
    {20, "Stage 20", 1920, 900, 0},
    {21, "Stage 21", 1920, 900, 0},
    {22, "Osaka Castle Keep", 1920, 900, 0},
    {23, "South Town Harbor", 1920, 900, 0},
    {24, "Neo-Kyoto Maglev", 1920, 900, 0},
    {25, "Makai Throne Room", 1920, 900, 0},
    {26, "G-Corp Helipad", 1920, 900, 0},
    {27, "Kamurocho Rooftops", 1920, 900, 0},
    {28, "Mavado Reploid Lab", 1920, 900, 0},
    {29, "Aegis Temple Altar", 1920, 900, 0},
    {30, "Mishima Zaibatsu Dojo", 1920, 900, 0},
    {31, "Esaka Station Plaza", 1920, 900, 0},
    {32, "Pao Pao Cafe 2", 1920, 900, 0},
    {33, "Aensland Estate", 1920, 900, 0},
    {34, "Sigma Fortress Core", 1920, 900, 0},
    {35, "Kazama Forest Shrine", 1920, 900, 0},
    {36, "Valhabar Airship Deck", 1920, 900, 0},
    {37, "Illyria Castle Courtyard", 1920, 900, 0},
    {38, "Rift Nexus Observatory", 1920, 900, 0},
    {39, "1997 Convergence Apex", 1920, 900, 0},
};
inline constexpr int STAGE_SPEC_COUNT = static_cast<int>(sizeof(STAGE_SPECS) / sizeof(STAGE_SPECS[0]));

inline constexpr int TARGET_ROSTER_SIZE = 48;
inline constexpr int TARGET_STAGE_SIZE = 40;
struct StoryChapterSpec { uint8_t act; uint8_t chapter; const char* title; uint16_t stage_id; uint8_t p1_id; uint8_t p2_id; };
inline constexpr StoryChapterSpec CONVERGENCE_STORY[] = {{1,1,"Convergence Begins",0,0,1},{1,2,"Harbor Crossroads",23,24,25},{2,1,"Clash of Styles",22,1,2},{2,2,"Shadow & Moonlight",25,27,28},{3,1,"Fractured Horizon",28,29,30},{3,2,"Iron Lineage",35,37,38},{4,1,"Rift Overdrive",34,26,31},{4,2,"Temple of Resonance",29,40,41},{5,1,"Rift Nexus Ascent",38,0,34},{5,2,"1997: Final Convergence",39,0,47}};
inline constexpr int CONVERGENCE_STORY_COUNT = sizeof(CONVERGENCE_STORY)/sizeof(CONVERGENCE_STORY[0]);

inline constexpr const FighterSpec& FindFighterSpec(uint8_t id) { for (int i = 0; i < ROSTER_SPEC_COUNT; ++i) { if (ROSTER_SPECS[i].id == id) return ROSTER_SPECS[i]; } return ROSTER_SPECS[0]; }
inline constexpr const StageSpec& FindStageSpec(uint16_t id) { for (int i = 0; i < STAGE_SPEC_COUNT; ++i) { if (STAGE_SPECS[i].id == id) return STAGE_SPECS[i]; } return STAGE_SPECS[0]; }
inline constexpr const StoryChapterSpec& GetStoryChapter(int idx) { return (idx >= 0 && idx < CONVERGENCE_STORY_COUNT) ? CONVERGENCE_STORY[idx] : CONVERGENCE_STORY[0]; }
}
