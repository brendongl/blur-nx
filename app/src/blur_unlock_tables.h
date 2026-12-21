// blur-nx: tables for blur_unlock.cpp (generated from the MIT-licensed blursave-editor data tables by ZR1Legend,
// github.com/ZR1Legend/blursave-editor: blursave_campaign.json, blursave_ranks.json, blursave_stats.json).
// IDs and goals only: which records the save holds and what completes them. Big-endian in the console save.
#pragma once
#include <cstdint>

namespace blur_unlock {

struct Event { uint32_t id; uint32_t fan_par; uint8_t kind; };  // kind: 0 race/other, 1 destruction, 2 rival (One-on-One)
struct Tier { uint32_t id; uint32_t boss_id; uint32_t targets[4]; uint8_t float_mask; Event events[7]; };
struct Goal { uint8_t index; float goal; };

constexpr uint32_t kMaxFanLevel = 25;
constexpr uint64_t kMaxFans = 170300;

constexpr Tier kTiers[9] = {
    {0xC87785C5u, 0x959D779Fu, {80, 7000, 4, 5}, 0x0, {{0xEF354172u, 900, 0}, {0x1E87B247u, 1200, 0}, {0xAA6745F8u, 1200, 1}, {0x4254CDC2u, 1300, 0}, {0x44F9B413u, 1300, 0}, {0xB263E5B8u, 1200, 1}, {0x4D1751A5u, 0, 2}}},  // group 1
    {0x3F17A973u, 0x39FD62B2u, {3, 3, 40, 14}, 0x0, {{0x9EA337ADu, 2000, 0}, {0x99D6CF50u, 1600, 0}, {0x0B5D6CB2u, 900, 0}, {0xC55BCE99u, 1400, 0}, {0x24187316u, 1700, 0}, {0x78621F57u, 1200, 0}, {0x0CC2DD80u, 0, 2}}},  // group 2
    {0x4884D7E5u, 0x157547ABu, {5, 2, 4, 1}, 0x0, {{0x6F013062u, 1800, 0}, {0xADE357FEu, 1400, 1}, {0xF90FA36Cu, 1600, 0}, {0x31E2A104u, 1900, 0}, {0x47989751u, 1300, 0}, {0xCDA63559u, 1900, 0}, {0xBF40A8B5u, 0, 2}}},  // group 3
    {0xFFAB0ED0u, 0xF6E6C760u, {1, 100, 5, 6}, 0x0, {{0xB54D06C1u, 2200, 1}, {0x7FBE7E01u, 1900, 1}, {0x94310AE9u, 1800, 0}, {0xCD17A6ADu, 2000, 1}, {0x2264956Eu, 2000, 0}, {0xE2818201u, 1700, 1}, {0xCD34B0BCu, 0, 2}}},  // group 4
    {0xFFB331BCu, 0xEA5E85BBu, {5, 5, 10, 1}, 0x0, {{0x48BB7FA9u, 1600, 0}, {0xD3A2711Du, 2000, 1}, {0xD04BDA36u, 1500, 0}, {0xFABA9C34u, 1800, 0}, {0x41112B32u, 2100, 1}, {0xD37FEA76u, 2600, 0}, {0x5F091E46u, 0, 2}}},  // group 5
    {0xBD551089u, 0x295B83C5u, {1500, 4, 4, 25}, 0x1, {{0xCD042716u, 1000, 0}, {0x49691210u, 2200, 0}, {0xAD27B3F3u, 1600, 0}, {0x6618426Du, 1400, 0}, {0x16A1A2C2u, 2100, 0}, {0x44283F59u, 1500, 0}, {0xA6AC98C2u, 0, 2}}},  // group 6
    {0x5706E849u, 0x802C4FBDu, {5, 5, 10, 1}, 0x0, {{0x9AFA635Fu, 1700, 0}, {0x76859E50u, 2500, 1}, {0xFE43ACACu, 1100, 0}, {0x753F3A58u, 1500, 0}, {0xB7FF2560u, 2400, 1}, {0xEE29CA4Du, 2100, 0}, {0xEE267352u, 0, 2}}},  // group 7
    {0xA25A63CFu, 0x3E099F42u, {3, 8, 1, 1}, 0x0, {{0x090B8BBEu, 1600, 0}, {0x1C383EF2u, 1700, 1}, {0x07D5FF15u, 1900, 0}, {0xEC70EE8Cu, 2300, 0}, {0x26B57B5Cu, 1400, 1}, {0xEF2B0920u, 2000, 0}, {0x5B9FADDDu, 0, 2}}},  // group 8
    {0xF07F8161u, 0x167C401Cu, {1, 15, 20, 6}, 0x0, {{0x43654481u, 2000, 0}, {0x2356E5DDu, 1600, 0}, {0x9F3EF5CAu, 1500, 0}, {0x6EE4761Cu, 1400, 0}, {0x8B59DF4Fu, 1800, 0}, {0x16B504F8u, 2100, 0}, {0x3DE2682Du, 0, 2}}},  // group 9
};

constexpr Goal kGoals[117] = {
    {0, 1.0f}, {1, 1.0f}, {2, 1.0f}, {3, 250.0f}, {4, 1.0f}, {5, 1.0f},
    {6, 3.0f}, {7, 1.0f}, {8, 1.0f}, {9, 1.0f}, {10, 1.0f}, {11, 1.0f},
    {12, 1.0f}, {13, 3.0f}, {14, 4.0f}, {15, 50.0f}, {16, 3.0f}, {17, 1.0f},
    {18, 1.0f}, {19, 1.0f}, {20, 3.0f}, {21, 1.0f}, {22, 1.0f}, {23, 100.0f},
    {24, 1.0f}, {25, 1.0f}, {26, 1.0f}, {27, 342.0f}, {28, 54.0f}, {29, 450.0f},
    {30, 1.0f}, {31, 1.0f}, {32, 2.0f}, {33, 3.0f}, {34, 1.0f}, {35, 50.0f},
    {36, 4.0f}, {37, 1.0f}, {38, 20.0f}, {39, 54.0f}, {40, 500.0f}, {41, 0.1f},
    {42, 1.0f}, {43, 1.0f}, {44, 14.0f}, {45, 1.0f}, {46, 1.0f}, {47, 1.0f},
    {48, 1.0f}, {49, 1.0f}, {50, 1.0f}, {51, 1.0f}, {52, 1.0f}, {53, 250.0f},
    {54, 20.0f}, {55, 50.0f}, {57, 1.0f}, {58, 1.0f}, {59, 1.0f}, {60, 1.0f},
    {61, 50.0f}, {62, 250.0f}, {63, 3.0f}, {64, 1.0f}, {65, 3.0f}, {66, 1.0f},
    {67, 1.0f}, {68, 1.0f}, {69, 1.0f}, {70, 1.0f}, {71, 1.0f}, {72, 25.0f},
    {73, 5.0f}, {74, 1.0f}, {75, 1.0f}, {76, 1.0f}, {77, 1.0f}, {78, 500.0f},
    {79, 1.0f}, {80, 1.0f}, {81, 1.0f}, {82, 150.0f}, {83, 3.0f}, {84, 50.0f},
    {85, 1.0f}, {86, 250.0f}, {87, 1.0f}, {88, 1.0f}, {89, 1.0f}, {90, 1.0f},
    {91, 10.0f}, {92, 1.0f}, {93, 1.0f}, {94, 250.0f}, {95, 100.0f}, {96, 100.0f},
    {97, 100.0f}, {98, 1.0f}, {99, 1.0f}, {100, 150.0f}, {101, 160.0f}, {102, 175.0f},
    {103, 200.0f}, {104, 1.0f}, {105, 1.0f}, {106, 1.0f}, {107, 1.0f}, {108, 1.0f},
    {109, 1.0f}, {110, 1.0f}, {111, 1.0f}, {112, 1.0f}, {113, 1.0f}, {114, 1.0f},
    {115, 500.0f}, {116, 100.0f}, {117, 50.0f},
};

}  // namespace blur_unlock
