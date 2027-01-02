// D4Gabungan: BalapD4 + BensinD4 + LayananD4 + RepairD4
#include "d4.hpp"
#include <stdio.h>
using namespace d4;
static bool d4blok=false; // true: tombol plugin ini diblokir karena plugin lain sedang dipakai

namespace bal {
// BalapD4 - 20 supercar, bertahan sampai tersisa satu, plus taruhan dan lelang.

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static const int BALAP=20,POL=15,BLOK=12,HP=3,TARUHAN=2500,HADIAH=25000,JUMLAH=BALAP+POL;
static constexpr uint32_t SUPER[BALAP]={joaat("zentorno"),joaat("t20"),joaat("turismor"),joaat("osiris"),joaat("entityxf"),
    joaat("adder"),joaat("furia"),joaat("emerus"),joaat("thrax"),joaat("krieger"),
    joaat("tyrus"),joaat("fmj"),joaat("reaper"),joaat("tempesta"),joaat("italigtb"),
    joaat("nero"),joaat("prototipo"),joaat("vagner"),joaat("xa21"),joaat("deveste")};
static constexpr uint32_t VAN=joaat("pbus");
// Harga lelang (mobil bekas balapan), urut sama dengan SUPER.
static const int HARGA[BALAP]={250000,350000,770000,175000,680000,
    280000,230000,155000,85000,55000,
    52000,610000,560000,390000,300000,
    420000,900000,480000,600000,450000};
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01"),
    HELIPOL=joaat("polmav"),SMG=joaat("weapon_microsmg"),SENAPAN=joaat("weapon_carbinerifle"),
    POLA=joaat("firing_pattern_full_auto"),ROKET=joaat("weapon_rpg"),SUV=joaat("sheriff2"),MOTOR=joaat("policeb"),DURI=joaat("p_ld_stinger_s");
// 0-11 unit blokade (diam), 12-14 unit pengejar. Ditambah 3 heli; heli 0 punya senjata khusus.
static constexpr uint32_t PISTOL=joaat("weapon_combatpistol");
static uint32_t tembakPol[POL],tembakHeli[HP],ledakRoket=0;
static uint32_t reloadHeli[HP],slotHeli=0,pengejarBerikut=0;
static uint32_t jenisPolisi(int j){return j<8?POLISI:j<12?SUV:j==14?MOTOR:POLISI;}
static constexpr float NGEBUT=250.0f/3.6f,NOS=310.0f/3.6f; // km/jam ke m/detik
// ---------- Rute: 1 keliling map (asli) + 37 rute Street Races 0.7 ----------
namespace street_races_data {
struct Vec3 { float x, y, z; };
struct RaceRoute { const char* name; float heading; Vec3 meet; const Vec3* waypoints; unsigned waypoint_count; };

static constexpr Vec3 route_0_waypoints[] = {
    {1301, 3074, 40},
    {1503, 3129, 40},
    {1573, 3166, 40},
    {1595, 3214, 40},
    {1429, 3177, 40},
    {1108, 3092, 40},
    {1065, 3037, 41},
    {1109, 3022, 40},
};

static constexpr Vec3 route_1_waypoints[] = {
    {156, -2191, 5},
    {268, -2208, 8},
    {91, -2213, 5},
};

static constexpr Vec3 route_2_waypoints[] = {
    {1257, -3250, 5},
    {1214, -3342, 5},
    {1167, -3259, 5},
    {1195, -3091, 5},
};

static constexpr Vec3 route_3_waypoints[] = {
    {-3104, 1138, 20},
    {-3020, 1270, 29},
    {-2856, 1283, 59},
    {-2737, 1424, 91},
    {-2715, 1480, 102},
    {-2626, 1391, 136},
    {-2385, 1031, 195},
    {-2163, 1004, 187},
    {-2015, 885, 169},
    {-1891, 763, 140},
    {-1717, 853, 145},
    {-1635, 1036, 152},
    {-1627, 1275, 138},
    {-1536, 1419, 122},
    {-1485, 1762, 88},
    {-1458, 1991, 68},
    {-1496, 2065, 60},
    {-1526, 2128, 56},
    {-1548, 2269, 53},
    {-1656, 2382, 36},
    {-1847, 2388, 31},
    {-2021, 2338, 34},
    {-2250, 2278, 32},
    {-2385, 2266, 32},
    {-2617, 2286, 26},
    {-2695, 2277, 19},
    {-2751, 2249, 22},
    {-3015, 1940, 28},
    {-3063, 1397, 20},
    {-3201, 1126, 10},
    {-3161, 912, 14},
    {-3135, 1001, 17},
};

static constexpr Vec3 route_4_waypoints[] = {
    {2456, 3816, 40},
    {2508, 3833, 46},
    {2567, 3855, 58},
    {2614, 3833, 75},
    {2618, 3742, 87},
    {2624, 3660, 101},
    {2534, 3610, 97},
    {2417, 3557, 75},
    {2336, 3560, 51},
    {2328, 3632, 43},
    {2386, 3673, 54},
    {2413, 3767, 40},
};

static constexpr Vec3 route_5_waypoints[] = {
    {1349, -2582, 48},
    {1540, -2566, 55},
    {1643, -2458, 86},
    {1684, -2291, 109},
    {1728, -1947, 116},
    {1788, -1693, 118},
    {1883, -1398, 135},
    {1997, -958, 79},
    {1813, -1137, 82},
    {1487, -1495, 67},
    {1356, -1592, 52},
    {1318, -1628, 52},
    {1166, -1712, 35},
    {1079, -1779, 35},
    {1220, -2033, 44},
    {1294, -2211, 50},
    {1183, -2578, 36},
};

static constexpr Vec3 route_6_waypoints[] = {
    {345, -305, 53},
    {439, -75, 72},
    {591, 41, 91},
    {614, -58, 74},
    {501, -265, 47},
    {449, -336, 47},
};

static constexpr Vec3 route_7_waypoints[] = {
    {833, 1278, 360},
    {676, 1365, 327},
    {481, 1311, 279},
    {466, 1103, 231},
    {473, 914, 198},
    {421, 1148, 239},
    {486, 1308, 280},
    {658, 1376, 325},
};

static constexpr Vec3 route_8_waypoints[] = {
    {-390, 1180, 325},
    {-230, 1292, 307},
    {-244, 1483, 288},
    {-446, 1393, 296},
    {-460, 1325, 307},
};

static constexpr Vec3 route_9_waypoints[] = {
    {687, -208, 44},
    {998, 256, 80},
    {1157, 354, 91},
    {1014, 206, 80},
    {811, -70, 80},
    {1000, -228, 69},
    {889, -331, 63},
};

static constexpr Vec3 route_10_waypoints[] = {
    {2584, 4249, 41},
    {2858, 4428, 48},
    {2983, 4559, 51},
    {2852, 4794, 49},
    {2753, 4995, 35},
    {2673, 5124, 44},
    {2575, 5098, 44},
    {2331, 5212, 59},
    {2238, 5196, 60},
    {2038, 5193, 51},
    {1873, 5109, 49},
    {1676, 4949, 42},
    {1664, 4906, 42},
    {1667, 4865, 42},
    {1696, 4670, 43},
    {1867, 4582, 36},
    {2045, 4665, 41},
    {2237, 4736, 39},
    {2380, 4667, 36},
    {2468, 4366, 36},
    {2451, 4225, 37},
    {2525, 4156, 39},
};

static constexpr Vec3 route_11_waypoints[] = {
    {142, -1810, 27},
    {221, -1736, 29},
    {212, -1615, 29},
    {156, -1582, 29},
    {51, -1495, 29},
    {-92, -1496, 33},
    {-166, -1580, 35},
    {-149, -1719, 30},
    {-110, -1760, 29},
    {-25, -1832, 25},
};

static constexpr Vec3 route_12_waypoints[] = {
    {957, -2464, 28},
    {1036, -2402, 29},
    {1047, -2094, 31},
    {857, -2070, 30},
    {746, -2242, 29},
    {764, -2454, 20},
};

static constexpr Vec3 route_13_waypoints[] = {
    {1045, 3246, 38},
    {1115, 3343, 35},
    {1063, 3535, 34},
    {809, 3532, 34},
    {274, 3312, 40},
    {542, 3207, 41},
    {695, 3197, 39},
};

static constexpr Vec3 route_14_waypoints[] = {
    {340, 3414, 36},
    {295, 3347, 45},
    {375, 3335, 62},
    {464, 3323, 77},
    {548, 3361, 99},
    {717, 3360, 64},
    {822, 3379, 77},
    {817, 3481, 36},
    {803, 3531, 34},
    {618, 3514, 34},
    {404, 3476, 34},
};

static constexpr Vec3 route_15_waypoints[] = {
    {-2305, 455, 174},
    {-2175, 525, 150},
    {-2107, 295, 126},
    {-1906, 85, 85},
    {-1745, 34, 67},
    {-1526, -156, 53},
    {-1439, -51, 52},
    {-1486, 54, 53},
    {-1728, 90, 66},
    {-1790, 78, 69},
    {-1919, 92, 87},
    {-2154, 452, 141},
    {-2300, 378, 174},
};

static constexpr Vec3 route_16_waypoints[] = {
    {727, 619, 129},
    {923, 526, 119},
    {1101, 283, 88},
    {960, 141, 80},
    {765, -25, 81},
    {734, 62, 83},
    {969, 370, 91},
    {875, 543, 125},
    {646, 653, 129},
};

static constexpr Vec3 route_17_waypoints[] = {
    {1147, -760, 57},
    {1291, -691, 65},
    {1263, -556, 69},
    {1272, -407, 69},
    {1218, -375, 68},
    {1040, -424, 66},
    {922, -503, 59},
    {946, -620, 57},
    {1011, -719, 57},
};

static constexpr Vec3 route_18_waypoints[] = {
    {-576, -1732, 22},
    {-679, -1684, 25},
    {-534, -1829, 22},
};

static constexpr Vec3 route_19_waypoints[] = {
    {-985, -2613, 14},
    {-1026, -2711, 13},
    {-961, -2629, 13},
    {-865, -2549, 13},
    {-865, -2432, 13},
    {-961, -2486, 13},
};

static constexpr Vec3 route_20_waypoints[] = {
    {1166, 2396, 57},
    {1110, 2478, 50},
    {1030, 2436, 45},
    {967, 2467, 50},
    {894, 2388, 50},
    {899, 2307, 46},
    {1007, 2196, 45},
    {1102, 2156, 53},
    {1170, 2196, 50},
    {1166, 2269, 50},
};

static constexpr Vec3 route_21_waypoints[] = {
    {-1573, 963, 158},
    {-1451, 828, 183},
    {-1282, 832, 189},
    {-1154, 988, 202},
    {-986, 1175, 217},
    {-903, 1067, 221},
    {-715, 1055, 246},
    {-777, 1239, 260},
    {-804, 1427, 241},
    {-777, 1652, 202},
    {-797, 1665, 199},
    {-831, 1672, 194},
    {-860, 1772, 174},
    {-851, 1888, 158},
    {-964, 2086, 115},
    {-1102, 2203, 83},
    {-1239, 2181, 64},
    {-1428, 2148, 53},
    {-1478, 2147, 55},
    {-1511, 2112, 56},
    {-1482, 2033, 63},
    {-1436, 1866, 76},
    {-1491, 1621, 106},
    {-1488, 1498, 115},
    {-1549, 1408, 124},
    {-1627, 1275, 138},
};

static constexpr Vec3 route_22_waypoints[] = {
    {1843, 2852, 43},
    {1743, 2821, 45},
    {1860, 2774, 45},
};

static constexpr Vec3 route_23_waypoints[] = {
    {-1346, -2229, 14},
    {-1652, -2758, 14},
};

static constexpr Vec3 route_24_waypoints[] = {
    {2630, 5030, 44},
    {2692, 4773, 44},
    {2859, 4170, 49},
    {2888, 3708, 52},
    {2715, 3263, 55},
    {2354, 2880, 40},
    {2089, 2672, 50},
    {1857, 2415, 54},
    {1771, 2066, 66},
    {1716, 1606, 83},
    {1652, 1256, 85},
    {1549, 942, 77},
    {1418, 726, 77},
    {1174, 504, 85},
    {1111, 410, 91},
    {1223, 483, 82},
    {1431, 720, 77},
    {1636, 1139, 83},
    {1735, 1615, 83},
    {1837, 2143, 68},
    {1931, 2453, 54},
    {2174, 2708, 47},
    {2607, 3069, 46},
    {2832, 3460, 55},
    {2879, 4193, 49},
    {2779, 4515, 46},
    {2705, 4833, 44},
};

static constexpr Vec3 route_25_waypoints[] = {
    {1960, 3661, 33},
    {2047, 3750, 32},
    {1923, 3939, 32},
    {1842, 3946, 33},
    {1617, 3816, 35},
    {1421, 3693, 34},
    {1061, 3630, 33},
    {777, 3612, 33},
    {564, 3575, 33},
    {411, 3524, 34},
    {561, 3506, 34},
    {977, 3536, 34},
    {1462, 3497, 36},
    {1736, 3531, 36},
};

static constexpr Vec3 route_26_waypoints[] = {
    {2080, 4701, 40},
    {2187, 4778, 41},
    {2177, 4904, 40},
    {2052, 5031, 40},
    {1901, 5131, 45},
    {1669, 4935, 41},
    {1696, 4708, 42},
    {1845, 4579, 35},
};

static constexpr Vec3 route_27_waypoints[] = {
    {2689, 4659, 40},
    {2573, 4850, 35},
    {2450, 5034, 45},
    {2281, 5103, 49},
    {2103, 5046, 41},
    {1979, 4885, 43},
    {2183, 4925, 40},
    {2301, 4966, 41},
    {2601, 4657, 33},
    {2648, 4511, 38},
};

static constexpr Vec3 route_28_waypoints[] = {
    {1559, 6432, 24},
    {1264, 6493, 20},
    {696, 6519, 27},
    {63, 6448, 31},
    {-248, 6134, 31},
    {-418, 6048, 31},
    {-157, 6377, 31},
    {109, 6573, 31},
    {166, 6538, 31},
    {461, 6559, 26},
    {1127, 6481, 20},
    {1674, 6366, 31},
    {2050, 6082, 48},
    {2397, 5727, 45},
    {2400, 5722, 45},
    {2619, 5198, 44},
    {2476, 5631, 44},
    {2011, 6198, 47},
};

static constexpr Vec3 route_29_waypoints[] = {
    {2751, 2753, 42},
    {2875, 2750, 68},
    {3067, 2784, 77},
    {3059, 2937, 79},
    {2969, 2960, 89},
    {2724, 2964, 36},
    {2604, 2871, 36},
    {2549, 2792, 36},
    {2631, 2732, 41},
};

static constexpr Vec3 route_30_waypoints[] = {
    {2230, 3300, 46},
    {2174, 3429, 45},
    {2162, 3676, 36},
    {2436, 3892, 36},
    {2707, 3920, 43},
    {2847, 3726, 48},
    {2847, 3597, 53},
    {2746, 3420, 56},
    {2618, 3327, 54},
    {2314, 3241, 47},
};

static constexpr Vec3 route_31_waypoints[] = {
    {-439, 126, 64},
    {-415, -66, 43},
    {-565, -156, 38},
    {-710, -195, 37},
    {-806, -35, 38},
    {-863, 130, 58},
    {-807, 208, 75},
    {-623, 258, 81},
    {-545, 190, 73},
};

static constexpr Vec3 route_32_waypoints[] = {
    {-1354, 2294, 42},
    {-1409, 2417, 27},
    {-1669, 2395, 33},
    {-1552, 2307, 50},
    {-1518, 2153, 55},
    {-1469, 2148, 55},
};

static constexpr Vec3 route_33_waypoints[] = {
    {2930, 4457, 47},
    {2976, 4641, 52},
    {2860, 4776, 49},
    {2764, 4919, 33},
    {2772, 4626, 45},
};

static constexpr Vec3 route_34_waypoints[] = {
    {480, 869, 198},
    {612, 784, 203},
    {787, 882, 221},
    {959, 830, 199},
    {1032, 699, 159},
    {1071, 760, 154},
    {1236, 1011, 143},
    {1154, 1150, 171},
    {1170, 1364, 151},
    {1039, 1607, 168},
    {954, 1728, 165},
    {902, 1719, 167},
    {661, 1749, 190},
    {390, 1739, 238},
    {198, 1672, 231},
    {146, 1594, 229},
    {193, 1440, 239},
    {362, 998, 210},
};

static constexpr Vec3 route_35_waypoints[] = {
    {1137, 421, 83},
    {1383, 661, 80},
    {1569, 954, 78},
    {1663, 1226, 85},
    {1682, 1279, 86},
    {1731, 1487, 85},
    {2016, 1504, 75},
    {2084, 1404, 75},
    {2319, 1103, 79},
    {2522, 624, 107},
    {2480, -34, 93},
    {2105, -588, 95},
    {1514, -1007, 57},
    {1438, -1043, 55},
    {1334, -1092, 52},
    {1181, -1145, 45},
    {1091, -1075, 40},
    {1069, -1009, 33},
    {824, -646, 41},
    {751, -596, 36},
    {589, -400, 43},
    {614, -353, 43},
    {698, -190, 46},
    {966, 240, 79},
};

static constexpr Vec3 route_36_waypoints[] = {
    {1130, 214, 81},
    {1007, 18, 81},
    {1110, -60, 81},
    {1250, 161, 81},
};

static constexpr RaceRoute routes[37] = {
    {"Airfield Track", 285, {1254, 3020, 43}, route_0_waypoints, sizeof(route_0_waypoints)/sizeof(route_0_waypoints[0])},
    {"Autopia Pkwy", 272, {96, -2212, 5}, route_1_waypoints, sizeof(route_1_waypoints)/sizeof(route_1_waypoints[0])},
    {"Buccaneer Way", 178, {1191, -3202, 6}, route_2_waypoints, sizeof(route_2_waypoints)/sizeof(route_2_waypoints[0])},
    {"CHU", 354, {-3086, 1119, 20}, route_3_waypoints, sizeof(route_3_waypoints)/sizeof(route_3_waypoints[0])},
    {"East Joshua Road", 309, {2448, 3784, 41}, route_4_waypoints, sizeof(route_4_waypoints)/sizeof(route_4_waypoints[0])},
    {"El Burro Blvd", 283, {1401, -2620, 45}, route_5_waypoints, sizeof(route_5_waypoints)/sizeof(route_5_waypoints[0])},
    {"Elgin Ave", 338, {454, -381, 46}, route_6_waypoints, sizeof(route_6_waypoints)/sizeof(route_6_waypoints[0])},
    {"Mt Haan Dr", 281, {786, 1279, 360}, route_7_waypoints, sizeof(route_7_waypoints)/sizeof(route_7_waypoints[0])},
    {"Galileo Park", 249, {-413, 1170, 325}, route_8_waypoints, sizeof(route_8_waypoints)/sizeof(route_8_waypoints[0])},
    {"Glory Way", 333, {717, -349, 42}, route_9_waypoints, sizeof(route_9_waypoints)/sizeof(route_9_waypoints[0])},
    {"GRAPES", 327, {2588, 4296, 41}, route_10_waypoints, sizeof(route_10_waypoints)/sizeof(route_10_waypoints[0])},
    {"Grove St", 319, {169, -1819, 27}, route_11_waypoints, sizeof(route_11_waypoints)/sizeof(route_11_waypoints[0])},
    {"Hanger Way", 263, {1006, -2514, 28}, route_12_waypoints, sizeof(route_12_waypoints)/sizeof(route_12_waypoints[0])},
    {"Joshua Rd", 282, {1054, 3234, 38}, route_13_waypoints, sizeof(route_13_waypoints)/sizeof(route_13_waypoints[0])},
    {"StreetRaces/Joshua Rd - Grand Senora Desert Race", 119, {326, 3423, 36}, route_14_waypoints, sizeof(route_14_waypoints)/sizeof(route_14_waypoints[0])},
    {"Kortz Dr", 353, {-2317, 431, 174}, route_15_waypoints, sizeof(route_15_waypoints)/sizeof(route_15_waypoints[0])},
    {"Marlowe Dr", 249, {657, 679, 129}, route_16_waypoints, sizeof(route_16_waypoints)/sizeof(route_16_waypoints[0])},
    {"MIRR", 271, {1011, -766, 57}, route_17_waypoints, sizeof(route_17_waypoints)/sizeof(route_17_waypoints[0])},
    {"Mutiny Rd", 54, {-558, -1795, 22}, route_18_waypoints, sizeof(route_18_waypoints)/sizeof(route_18_waypoints[0])},
    {"New Empire Way", 149, {-1002, -2530, 14}, route_19_waypoints, sizeof(route_19_waypoints)/sizeof(route_19_waypoints[0])},
    {"Redwood Track Race", 2, {1194, 2399, 63}, route_20_waypoints, sizeof(route_20_waypoints)/sizeof(route_20_waypoints[0])},
    {"RGLEN", 246, {-1459, 913, 180}, route_21_waypoints, sizeof(route_21_waypoints)/sizeof(route_21_waypoints[0])},
    {"StreetRaces/Route 68 - Grand Senora Desert Race", 34, {1941, 2693, 42}, route_22_waypoints, sizeof(route_22_waypoints)/sizeof(route_22_waypoints[0])},
    {"StreetRaces/Runway1 - Los Santos International Airport Race", 150, {-1345, -2380, 14}, route_23_waypoints, sizeof(route_23_waypoints)/sizeof(route_23_waypoints[0])},
    {"SANCHIA", 194, {2583, 4910, 36}, route_24_waypoints, sizeof(route_24_waypoints)/sizeof(route_24_waypoints[0])},
    {"SANDY", 300, {2011, 3665, 33}, route_25_waypoints, sizeof(route_25_waypoints)/sizeof(route_25_waypoints[0])},
    {"Seaview Rd", 312, {2089, 4682, 40}, route_26_waypoints, sizeof(route_26_waypoints)/sizeof(route_26_waypoints[0])},
    {"Senora Fwy", 13, {2676, 4643, 39}, route_27_waypoints, sizeof(route_27_waypoints)/sizeof(route_27_waypoints[0])},
    {"StreetRaces/Senora Fwy - Mount Chiliad Race", 68, {1596, 6448, 25}, route_28_waypoints, sizeof(route_28_waypoints)/sizeof(route_28_waypoints[0])},
    {"StreetRaces/Senora Way - Davis Quartz Race", 293, {2699, 2776, 38}, route_29_waypoints, sizeof(route_29_waypoints)/sizeof(route_29_waypoints[0])},
    {"StreetRaces/Smoke Tree Rd - Grand Senora Desert Race", 11, {2197, 3344, 45}, route_30_waypoints, sizeof(route_30_waypoints)/sizeof(route_30_waypoints[0])},
    {"Spanish Ave", 267, {-416, 106, 64}, route_31_waypoints, sizeof(route_31_waypoints)/sizeof(route_31_waypoints[0])},
    {"Tongva Dr", 359, {-1352, 2161, 52}, route_32_waypoints, sizeof(route_32_waypoints)/sizeof(route_32_waypoints[0])},
    {"Union Rd", 295, {2844, 4469, 48}, route_33_waypoints, sizeof(route_33_waypoints)/sizeof(route_33_waypoints[0])},
    {"BAYTRE", 253, {443, 869, 197}, route_34_waypoints, sizeof(route_34_waypoints)/sizeof(route_34_waypoints[0])},
    {"CHIL", 315, {1141, 327, 90}, route_35_waypoints, sizeof(route_35_waypoints)/sizeof(route_35_waypoints[0])},
    {"StreetRaces/Vinewood Park Dr - Vinewood Racetrack Race", 147, {1138, 278, 80}, route_36_waypoints, sizeof(route_36_waypoints)/sizeof(route_36_waypoints[0])},
};
static constexpr unsigned route_count = 37;
} // namespace street_races_data
static const int JUMLAH_RUTE=int(street_races_data::route_count)+1; // 0 = keliling map
// Lingkar luar searah jarum jam, jalan aspal utama. Koordinat perkiraan.
static street_races_data::Vec3 KELILING[]={
    {-2610,-110,14},                                                        // start, GOH Pacific Bluffs (perkiraan)
    {-2700,-50,16},{-3030,250,14},                                          // Great Ocean Hwy ke utara
    {-3000,800,18},{-3100,1300,20},{-2900,1850,28},{-2680,2300,19},         // pantai barat
    {-2600,2800,6},{-2550,3500,13},{-2300,4100,36},{-2000,4500,57},         // lewat Fort Zancudo
    {-1500,4950,62},{-950,5420,37},{-400,5950,32},{100,6520,31},            // Paleto Bay
    {800,6500,23},{1600,6400,27},{2250,5950,49},{2600,5200,44},             // pantai utara
    {2750,4450,47},{2900,3900,52},{2750,3250,55},{2450,2900,42},            // Senora Fwy
    {2100,2500,52},{1850,1950,63},{1650,1200,84},{2000,700,98},             // turun ke selatan
    {2500,350,97},{2300,-350,93},{1700,-950,70},{1150,-1200,40},            // Palomino Fwy
    {800,-1200,45},{250,-1200,38},{50,-1700,29},{-50,-2100,11},             // lewat pelabuhan
    {-280,-2190,10},{-700,-2100,14},{-1030,-2500,20},{-1030,-2730,14},{-760,-2300,15}, // bandara LSIA
    {-700,-1750,29},{-700,-1150,11},{-1150,-700,11},                        // naik ke Del Perro
    {-1750,-590,11},{-2200,-350,13}};                                       // kembali ke start
static int ruteAktif=0;
static const int MAKS_REKAM=100;
static street_races_data::Vec3 rekam[MAKS_REKAM];
static int nRekam=0; static bool merekam=false;
static bool pakaiRekaman(){return !ruteAktif&&!merekam&&nRekam>=3;}
static street_races_data::RaceRoute ruteTerpilih(){
    if(pakaiRekaman())return {"Rute Rekaman",0,rekam[0],rekam,unsigned(nRekam)};
    if(!ruteAktif)return {"Keliling Map (lingkar luar)",0,KELILING[0],KELILING,unsigned(sizeof(KELILING)/sizeof(KELILING[0]))};
    return street_races_data::routes[ruteAktif-1];
}
// Titik ke-k sepanjang balapan. k terus naik (tidak kembali ke nol tiap putaran).
static const float* titik(int k){
    static float xyz[4][3]; static int giliranBuf=0;
    const auto r=ruteTerpilih(); const int n=int(r.waypoint_count);
    const auto& a=r.waypoints[0];
    // lewati titik pertama kalau menempel di garis start
    const int geser=(a.x-r.meet.x)*(a.x-r.meet.x)+(a.y-r.meet.y)*(a.y-r.meet.y)<40.0f*40.0f?1:0;
    const auto& v=r.waypoints[(k+geser+n)%n];
    float* o=xyz[giliranBuf=(giliranBuf+1)%4];
    o[0]=v.x;o[1]=v.y;o[2]=v.z;return o;
}
static float jarakDatar(const float* a,const float* b){return __builtin_sqrtf((a[0]-b[0])*(a[0]-b[0])+(a[1]-b[1])*(a[1]-b[1]));}
static float panjangRute(){
    const int n=int(ruteTerpilih().waypoint_count); float t=0;
    for(int k=0;k<n;++k)t+=jarakDatar(titik(k),titik(k+1));
    return t;
}
static const float* titikMulai(){
    static float xyz[3]; const auto r=ruteTerpilih();
    xyz[0]=r.meet.x;xyz[1]=r.meet.y;xyz[2]=r.meet.z;return xyz;
}

static int mobil[JUMLAH],sopir[JUMLAH],blip[JUMLAH],tahap[BALAP],kena[BALAP];
static int penembak[POL],sasaran[POL];
static uint32_t mogokSampai[BALAP]; static bool banPecah[BALAP];
static int heli[HP],pilot[HP],gunner[HP],bidik[HP];
static uint32_t pindah[JUMLAH],mulai=0,berikut=0,cek=0,ledakTerakhir=0,menangPada=0;
static bool aktif=false,berhenti=false;
static int tanda=0;
struct V3{float x,y,z;};
// Taruhan & nonton
static const char* const NAMA[BALAP]={"Zarko Velmir","Aurel Kavasta","Nikos Drevanne","Ilya Sorovik","Tavian Orlo",
    "Kaelo Marindu","Renzo Valtieri","Osric Vandhel","Mirae Solunda","Dario Quesvel",
    "Yusra Almazir","Bjorn Kaldvik","Lucan Ferrose","Anzu Hiraveld","Sevka Dunarov",
    "Ravi Ostrander","Mika Torvald","Elio Marchetti","Nadia Vorenko","Kenzo Arumaki"};
enum Fase{SANTAI,PILIH_RUTE,MENU,HITUNG,BALAPAN};
static Fase fase=SANTAI;
static int jawara=-1; // pemenang acak, tidak bisa tersingkir
static int rnd(int n);
static void simpanJuara(int i,int v);
static int bandar=0,pilihan=0,jagoan=-1,nonton=-1,mobilPemain=0;
static uint32_t waktuGo=0,matiSejak=0,pesanSampai=0;
static const char* pesan="";
static bool polisiJalan=false;
static int status[BALAP],sisaElim=0,sisaLedak=0,van=0,sopirVan=0; // status: 0 balapan, 1 menyerah, 2 angkat tangan, 3 meledak
static uint32_t waktuSerah[BALAP],satuSejak=0;
static int lelang[BALAP],arahLelang=0; static int stok[BALAP]; // 0 kosong, 1 sitaan, 2 bangkai

static int dibawa=-1,bangkaiBebas[BALAP]; // bangkai yang diderek pemain
static int blipLelang=0; static bool diam[BALAP]; // mobil asli yang masih dibekukan di lot
static float SITA[3]={-1600.0f,-890.0f,9.0f}; // parkiran Del Perro Beach (perkiraan sampai dikunci)
static int blipSita=0,derek=0,sopirDerek=0,tahapDerek=0,bawaan=0; static uint32_t waktuDerek=0;
static const float LELANG[3]={-1336.0f,-3044.0f,13.9f}; // apron hanggar LSIA, perkiraan
// Adegan hukuman mati di gurun (lapangan terbang Sandy Shores, perkiraan)
static const float GURUN[3]={1700.0f,3250.0f,41.0f};
static const int ALGOJO=8;
static int adegan=0,nTerpidana=0,terpidana[BALAP],algojo[ALGOJO],mobilAdegan=0,mobilJuara=0;
static uint32_t waktuAdegan=0;
static V3 asalAdegan;
// Polisi: pistol memecah satu ban, 1 heli menembak basoka tiap 25 detik.
static uint32_t gelombangBerikut=0;
static int buron=-1;
// Proyektil senjata khusus heli 0
static int khususSasaran=-1; static uint32_t khususMulai=0; static V3 khususAsal;
static const uint32_t KHUSUS_TERBANG=1500;
static uint32_t tertinggal[POL],diamSejak[BALAP],apiBerikut=0;
static uint32_t peringatan[BALAP];
static int duri=0,blokir[2]={-1,-1},giliran=0; static uint32_t duriHabis=0,blokirHabis=0,rintangBerikut=0;
static bool turunKeluar[BALAP]; // sudah disuruh keluar mobil
static uint32_t gugurBerikut=0; // waktu paling cepat untuk tangkap/ledak berikutnya
static const uint32_t JEDA_TANGKAP=90000; // jarak minimal antar penangkapan
static bool bisaTangkap(uint32_t now){return now>=gugurBerikut&&sisaElim>0;}
static const float* tujuan(int i){return titik(tahap[i]);}
// NOS, senjata pelumpuh, dan urutan balap
static const int NEON[10][3]={{30,80,255},{255,20,10},{0,255,60},{150,0,255},{255,60,170},
    {255,185,20},{190,225,255},{0,255,255},{255,110,0},{255,0,255}};
// Cat unik tiap mobil (ID warna GTA) dan RGB-nya untuk notifikasi.
static const int CAT[BALAP]={111,27,38,89,92,64,70,37,135,145,4,53,28,73,88,
    0,55,143,36,141};
static const int CAT_RGB[BALAP][3]={{245,245,245},{230,30,30},{255,130,0},{255,230,0},{140,255,50},
    {40,90,255},{80,190,255},{215,175,80},{255,40,150},{150,70,255},
    {185,190,200},{30,150,80},{210,30,60},{30,120,200},{250,200,40},
    {170,170,170},{130,230,60},{150,30,60},{240,150,60},{60,80,170}};
static uint32_t nosSampai[BALAP],nosBoleh[BALAP],lajuBerikut=0,majuSejak[BALAP];
static int nMacet=0,gagal[BALAP];
static uint32_t jejakSejak[BALAP];
static int sinarUnit=-1,sinarSasaran=-1; static uint32_t sinarSampai=0,sinarBerikut=0;
static float rusak[BALAP][4],rusakLot[BALAP][4];
static V3 lajuLalu[BALAP]; static uint32_t cekTabrak[BALAP];
static int peringkat[BALAP],naik[BALAP]; static float barisY[BALAP]; static uint32_t naikSampai[BALAP],urutCek=0;
// Lelang
static const char* const PENAWAR[7]={"Bos Karta","Madam Ovi","Juragan Seto","Mister Lorne","Bu Tanti","Koh Aliong","Si Brewok"};
static int penawar[7],nPenawar=0,barang=-1,harga=0,jumlahBid=0,targetBid=0,pemegang=-1; // pemegang: -2 = pemain
static uint32_t bidBerikut=0,acak=1;
static const int PENONTON=20;
static int mc=0,penonton[PENONTON];
static V3 asal; // posisi pemain sebelum nonton
static uint64_t ptr(const void* p){return uint64_t(uintptr_t(p));}
static bool ya(uint64_t v){return (v&0xff)!=0;}
static V3 hasil(){return {real(uint32_t(api->result[0])),real(uint32_t(api->result[1])),real(uint32_t(api->result[2]))};}
static V3 posisi(int e){call<GET_ENTITY_COORDS>(e,1);return hasil();}
static bool ada(int e){return e&&ya(call<DOES_ENTITY_EXIST>(e));}
static bool hidup(int e){return ada(e)&&!ya(call<IS_ENTITY_DEAD>(e,0));}
static float jarak2(const V3& a,const V3& b){const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
static bool muat(uint32_t m){call<REQUEST_MODEL>(m);return ya(call<HAS_MODEL_LOADED>(m));}
static void kebal(int e,int v){if(ada(e))call<SET_ENTITY_INVINCIBLE>(e,v);}
static void beriNama(int b,const char* nama){
    call<BEGIN_TEXT_COMMAND_SET_BLIP_NAME>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(nama));
    call<END_TEXT_COMMAND_SET_BLIP_NAME>(b);
}
static void hapusBlip(int& b){if(b&&ya(call<DOES_BLIP_EXIST>(b)))call<REMOVE_BLIP>(ptr(&b));b=0;}
static bool titikJalan(const V3& dekat,V3& pos,float& arah){
    static uint64_t p[3]; static float h; p[0]=p[1]=p[2]=0; h=0;
    if(!ya(call<GET_CLOSEST_VEHICLE_NODE_WITH_HEADING>(bits(dekat.x),bits(dekat.y),bits(dekat.z),ptr(p),ptr(&h),1,bits(3.0f),0)))return false;
    pos={real(uint32_t(p[0])),real(uint32_t(p[1])),real(uint32_t(p[2]))}; arah=h; return true;
}
static V3 offset(int e,float x,float y,float z){
    call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(e,bits(x),bits(y),bits(z));return hasil();
}
static void rawatTanda(){
    if(tanda&&ya(call<DOES_BLIP_EXIST>(tanda)))return;
    tanda=int(call<ADD_BLIP_FOR_COORD>(bits(titikMulai()[0]),bits(titikMulai()[1]),bits(titikMulai()[2])));
    if(!tanda)return;
    call<SET_BLIP_SPRITE>(tanda,38);call<SET_BLIP_COLOUR>(tanda,5);
    beriNama(tanda,"Start Balap Liar");
}

// ---------- Tampilan ----------
static void tulis(const char* t,float x,float y,float skala,int r,int g,int b,int alfa=255){
    call<SET_TEXT_FONT>(4);call<SET_TEXT_SCALE>(bits(0.0f),bits(skala));
    call<SET_TEXT_COLOUR>(r,g,b,alfa);call<SET_TEXT_OUTLINE>();
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(t));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x),bits(y));
}
// Notifikasi tengah layar: diantrekan, satu per satu, 3 detik, warna mengikuti cat mobil (urut WARNA di modif).
static const char* const MOBIL[BALAP]={"PEGASSI ZENTORNO","PROGEN T20","GROTTI TURISMO R","PEGASSI OSIRIS","OVERFLOD ENTITY XF",
    "TRUFFADE ADDER","GROTTI FURIA","PROGEN EMERUS","TRUFFADE THRAX","BENEFACTOR KRIEGER",
    "PROGEN TYRUS","VAPID FMJ","PEGASSI REAPER","PEGASSI TEMPESTA","PROGEN ITALI GTB",
    "TRUFFADE NERO","GROTTI X80 PROTO","DEWBAUCHEE VAGNER","OCELOT XA-21","PRINCIPE DEVESTE EIGHT"};
struct Kabar{int i;const char* judul;};
static Kabar antre[BALAP]; static int kepala=0,isiAntre=0; static uint32_t kabarMulai=0;
static void umumkan(int i,const char* judul){
    if(isiAntre>=BALAP)return;
    antre[(kepala+isiAntre)%BALAP]={i,judul}; ++isiAntre;
}
static void kosongkanKabar(){kepala=isiAntre=0;kabarMulai=0;}
static void gambarKabar(uint32_t now){
    if(!isiAntre)return;
    if(!kabarMulai)kabarMulai=now;
    const uint32_t lama=now-kabarMulai;
    if(lama>=3000){kepala=(kepala+1)%BALAP;--isiAntre;kabarMulai=0;return;}
    // 300 ms masuk, 300 ms keluar: memudar, membesar, dan bergeser.
    float k=lama<300?lama/300.0f:lama>2700?(3000-lama)/300.0f:1.0f;
    k=k*k*(3.0f-2.0f*k);
    const Kabar& a=antre[kepala]; const int* w=CAT_RGB[a.i];
    const int alfa=int(255*k); const float geser=(1.0f-k)*(lama<300?0.06f:-0.06f),besar=0.8f+0.2f*k;
    call<SET_TEXT_CENTRE>(1); tulis(a.judul,0.5f,0.40f+geser,0.65f*besar,255,255,255,alfa);
    call<SET_TEXT_CENTRE>(1); tulis(MOBIL[a.i],0.5f,0.45f+geser,1.0f*besar,w[0],w[1],w[2],alfa);
    call<SET_TEXT_CENTRE>(1); tulis(NAMA[a.i],0.5f,0.52f+geser,0.45f*besar,w[0],w[1],w[2],alfa);
}
static void info(const char* t,uint32_t now){pesan=t;pesanSampai=now+5000;}
static bool balapHidup(int i){return !status[i]&&hidup(mobil[i])&&hidup(sopir[i]);}
// Daftar nama di samping minimap: putih/kuning = hidup, merah = mati.
static void daftarPilih(){
    for(int i=0;i<BALAP;++i){
        const float y=0.24f+i*0.032f;
        const bool hidupKah=fase==MENU||balapHidup(i);
        const bool sorot=fase==MENU?i==pilihan:i==nonton;
        tulis(NAMA[i],0.175f,y,0.33f,hidupKah?255:230,hidupKah?255:40,hidupKah?(sorot?0:255):40);
        if(!hidupKah)tulis(status[i]==1||status[i]==2?"DITANGKAP":"MELEDAK",0.285f,y,0.33f,230,40,40);
        else if(sorot)tulis(fase==MENU?"<":"TONTON",0.285f,y,0.33f,255,255,0);
        if(i==jagoan)tulis("$",0.165f,y,0.33f,80,255,80);
    }
}
static char* sambung(char* d,const char* a);
static char* sambungAngka(char* d,int h);
// Urutan balap: naik/turun bergeser halus seperti papan F1.
static void daftarNama(uint32_t now){
    if(fase==MENU){daftarPilih();return;}
    if(fase==BALAPAN&&now>=urutCek){
        urutCek=now+500;
        float skor[BALAP];
        for(int i=0;i<BALAP;++i){
            skor[i]=-1e9f-i;
            if(!balapHidup(i))continue;
            const V3 m=posisi(mobil[i]); const float* c=tujuan(i);
            skor[i]=tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
        }
        for(int i=0;i<BALAP;++i){
            int r=0;
            for(int k=0;k<BALAP;++k)if(skor[k]>skor[i]||(skor[k]==skor[i]&&k<i))++r;
            if(r!=peringkat[i]&&balapHidup(i)&&now-mulai>3000){naik[i]=peringkat[i]-r;naikSampai[i]=now+2000;}
            peringkat[i]=r;
        }
    }
    for(int i=0;i<BALAP;++i){
        barisY[i]+=(0.24f+peringkat[i]*0.032f-barisY[i])*0.12f;
        const float y=barisY[i]; const bool h=balapHidup(i);
        const bool baru=h&&now<naikSampai[i]; const bool maju=naik[i]>0;
        static char t[BALAP][48];
        sambung(sambung(sambungAngka(sambung(t[i],"P"),peringkat[i]+1),"  "),NAMA[i]);
        const int r=!h?230:baru?(maju?60:255):255,g=!h?40:baru?(maju?255:150):255,bl=!h?40:baru?60:(i==nonton?0:255);
        tulis(t[i],baru?0.182f:0.175f,y,0.33f,r,g,bl);
        if(i==jagoan)tulis("$",0.165f,y,0.33f,80,255,80);
        if(!h)tulis(status[i]==3?"MELEDAK":"DITANGKAP",0.31f,y,0.33f,230,40,40);
        else if(baru){
            static char n[BALAP][16];
            sambungAngka(sambung(n[i],maju?"NAIK +":"TURUN -"),maju?naik[i]:-naik[i]);
            tulis(n[i],0.31f,y,0.33f,r,g,bl);
        }
    }
}
// ---------- Uang ----------
static uint32_t statUang(){
    const uint32_t m=uint32_t(call<GET_ENTITY_MODEL>(ped()));
    if(m==joaat("player_zero"))return joaat("sp0_total_cash");
    if(m==joaat("player_one"))return joaat("sp1_total_cash");
    if(m==joaat("player_two"))return joaat("sp2_total_cash");
    return 0;
}
static int uang(){
    static int n; n=0; const uint32_t s=statUang();
    if(s)call<STAT_GET_INT>(s,ptr(&n),-1);
    return n;
}
static void ubahUang(int selisih){
    const uint32_t s=statUang(); if(s)call<STAT_SET_INT>(s,uang()+selisih,1);
}
// ---------- Nonton sebagai penumpang ----------
static void turun(){
    if(nonton<0)return;
    nonton=-1;
    const int p=ped(); if(!p)return;
    call<SET_ENTITY_COORDS>(p,bits(asal.x),bits(asal.y),bits(asal.z),0,0,0,0);
    if(ada(mobilPemain))call<SET_PED_INTO_VEHICLE>(p,mobilPemain,-1);
    mobilPemain=0; kebal(p,0);
}
static void tonton(int mulaiDari,int arah){
    const int p=ped(); if(!p)return;
    for(int k=0;k<BALAP;++k){
        const int i=((mulaiDari+arah*k)%BALAP+BALAP)%BALAP;
        if(!balapHidup(i))continue;
        if(nonton<0){
            asal=posisi(p);
            mobilPemain=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):0;
            kebal(p,1);
        }
        call<SET_PED_INTO_VEHICLE>(p,mobil[i],0); // kursi penumpang depan
        nonton=i; matiSejak=0; return;
    }
    turun();
}

// ---------- Balapan ----------
static void bersihkanAdegan();
static void hapusDuri();
static void bubarkanBlokir();
static void lepas(){
    turun(); bersihkanAdegan(); hapusDuri(); bubarkanBlokir(); fase=SANTAI; jagoan=-1; polisiJalan=false; satuSejak=0;
    if(ada(sopirVan))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopirVan));
    if(ada(van))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&van));
    van=sopirVan=0;
    for(int i=0;i<JUMLAH;++i){
        if(i>=BALAP&&ada(mobil[i]))call<FREEZE_ENTITY_POSITION>(mobil[i],0);
        hapusBlip(blip[i]); kebal(mobil[i],0); kebal(sopir[i],0);
        if(ada(sopir[i])){
            if(i<BALAP)call<DELETE_ENTITY>(ptr(&sopir[i])); // mobilnya tetap ada
            else call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir[i]));
        }
        if(ada(mobil[i]))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobil[i]));
        sopir[i]=mobil[i]=0;
    }
    for(int j=0;j<POL;++j){
        kebal(penembak[j],0);
        if(ada(penembak[j]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&penembak[j]));
        penembak[j]=0;
    }
    for(int j=0;j<HP;++j){
        kebal(heli[j],0);
        if(ada(pilot[j]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&pilot[j]));
        if(ada(gunner[j]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&gunner[j]));
        if(ada(heli[j]))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&heli[j]));
        heli[j]=pilot[j]=gunner[j]=0;
    }
    aktif=false;
}
static float jelajah[BALAP]; // kecepatan jelajah terakhir yang dikirim ke AI
static float nyata[BALAP][3]; static bool menempel[BALAP]; static uint32_t cobaTempel[BALAP];
// Titik jalan terdekat yang arahnya menuju "arahKe". jenis 0 = jalan besar beraspal saja.
static bool nodeJalan(const float* c,const float* arahKe,int jenis,V3& pos,float& arah){
    static uint64_t p[3]; static float h; p[0]=p[1]=p[2]=0; h=0;
    if(!ya(call<GET_NTH_CLOSEST_VEHICLE_NODE_FAVOUR_DIRECTION>(bits(c[0]),bits(c[1]),bits(c[2]),
        bits(arahKe[0]),bits(arahKe[1]),bits(arahKe[2]),1,ptr(p),ptr(&h),jenis,bits(3.0f),0)))return false;
    pos={real(uint32_t(p[0])),real(uint32_t(p[1])),real(uint32_t(p[2]))}; arah=h; return true;
}
static void jalankan(int i){
    jelajah[i]=NGEBUT;
    const float* c=tujuan(i); const float* n=titik(tahap[i]+1);
    nyata[i][0]=c[0];nyata[i][1]=c[1];nyata[i][2]=c[2];
    V3 q;float arah;
    const float batas=ruteAktif||pakaiRekaman()?40.0f:180.0f;
    menempel[i]=nodeJalan(c,n,ruteAktif||pakaiRekaman()?1:0,q,arah)&&(q.x-c[0])*(q.x-c[0])+(q.y-c[1])*(q.y-c[1])<batas*batas;
    if(menempel[i]){nyata[i][0]=q.x;nyata[i][1]=q.y;nyata[i][2]=q.z;}
    call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir[i],mobil[i],bits(nyata[i][0]),bits(nyata[i][1]),bits(nyata[i][2]),bits(NGEBUT),524348,bits(5.0f));
}
static int orang(int v,uint32_t model,int kursi){
    const int o=int(call<CREATE_PED_INSIDE_VEHICLE>(v,4,model,kursi,0,0));
    if(o){call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(o,1);call<SET_DRIVER_ABILITY>(o,bits(1.0f));
          call<SET_DRIVER_AGGRESSIVENESS>(o,bits(1.0f));}
    return o;
}
static void senjata(int o,uint32_t s){
    if(!o)return;
    call<GIVE_WEAPON_TO_PED>(o,s,9999,0,1);call<SET_PED_ACCURACY>(o,60);kebal(o,1);
}
static void modif(int v,int i){
    call<SET_VEHICLE_MOD_KIT>(v,0);
    call<SET_VEHICLE_WHEEL_TYPE>(v,7); // velg high-end
    // spoiler, bodykit, suspensi (15), velg (23), livery (48). Tanpa mesin/rem/transmisi/turbo.
    const int slotMod[]={0,1,2,3,4,6,7,8,9,10,15,23,48};
    for(int m:slotMod){
        const int n=int(call<GET_NUM_VEHICLE_MODS>(v,m));
        if(n<=0)continue;
        call<SET_VEHICLE_MOD>(v,m,m==0?n-1:(i*3+m)%n,0);
    }
    const int nl=int(call<GET_VEHICLE_LIVERY_COUNT>(v));
    if(nl>0)call<SET_VEHICLE_LIVERY>(v,i%nl);
    call<SET_VEHICLE_COLOURS>(v,CAT[i],CAT[(i+7)%BALAP]);
    for(int k=0;k<4;++k)call<SET_VEHICLE_NEON_ENABLED>(v,k,1);
    const int* c=NEON[i%10];
    call<SET_VEHICLE_NEON_COLOUR>(v,c[0],c[1],c[2]);
}
static int buatKendaraan(uint32_t model,const V3& p,float arah){
    const int v=int(call<CREATE_VEHICLE>(model,bits(p.x),bits(p.y),bits(p.z+0.5f),bits(arah),0,0));
    if(!v)return 0;
    call<SET_ENTITY_AS_MISSION_ENTITY>(v,1,1); // jangan dihapus game
    call<SET_VEHICLE_ENGINE_ON>(v,1,1,0);kebal(v,1);
    return v;
}
static int modelGagal=-1;
static bool muatSemua(){
    bool siap=true;
    modelGagal=-1;
    for(int i=0;i<BALAP;++i)if(!muat(SUPER[i])){siap=false;modelGagal=i;}
    const uint32_t lain[]={POLISI,SOPIR,COP,HELIPOL,VAN};
    for(uint32_t m:lain)siap&=muat(m);
    return siap;
}
// Selisih dua heading, -180..180.
static float selisih(float a,float b){float d=a-b;while(d>180.0f)d-=360.0f;while(d<-180.0f)d+=360.0f;return d;}
// Telusuri jalan ke belakang dari bandar: tiap baris 9 m, mengikuti tikungan.
static void susunGrid(V3* pos,float* hadap){
    V3 c=posisi(bandar);
    float h=real(uint32_t(call<GET_ENTITY_HEADING>(bandar)));
    for(int r=0;r<(BALAP+1)/2;++r){
        const float maju=r?9.0f:7.0f;
        c.x+=__builtin_sinf(h*0.0174533f)*maju;c.y-=__builtin_cosf(h*0.0174533f)*maju;
        V3 n;float a;
        if(titikJalan(c,n,a)&&jarak2(n,c)<40.0f*40.0f){
            float d=selisih(a,h);
            if(d>90.0f||d<-90.0f){a+=180.0f;d=selisih(a,h);}
            if(d<40.0f&&d>-40.0f){ // abaikan jalan simpang
                const float fx=-__builtin_sinf(a*0.0174533f),fy=__builtin_cosf(a*0.0174533f);
                const float t=(c.x-n.x)*fx+(c.y-n.y)*fy;
                float gx=n.x+fx*t-c.x,gy=n.y+fy*t-c.y;
                const float g=__builtin_sqrtf(gx*gx+gy*gy);
                if(g>2.0f){gx*=2.0f/g;gy*=2.0f/g;} // geser halus, tidak melompat jalur
                c.x+=gx;c.y+=gy;c.z=n.z;h+=d*0.6f;
            }
        }
        const float fx=-__builtin_sinf(h*0.0174533f),fy=__builtin_cosf(h*0.0174533f);
        for(int k=0;k<2&&r*2+k<BALAP;++k){
            const float sisi=k?2.6f:-2.6f,mundur=k?2.0f:0.0f;
            pos[r*2+k]={c.x+fy*sisi-fx*mundur,c.y-fx*sisi-fy*mundur,c.z};
            hadap[r*2+k]=h;
        }
    }
}
// Semua mobil muncul di belakang bandar dalam keadaan diam.
static bool munculkan(){
    if(ada(mobilJuara)){call<FREEZE_ENTITY_POSITION>(mobilJuara,0);call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobilJuara));}
    mobilJuara=0;
    int jadi=0;
    static V3 grid[BALAP]; static float hadap[BALAP];
    susunGrid(grid,hadap);
    for(int i=0;i<BALAP;++i){status[i]=0;kena[i]=0;mogokSampai[i]=0;banPecah[i]=false;}
    buron=-1;
    for(int i=0;i<BALAP;++i)peringatan[i]=0;
    blokir[0]=blokir[1]=-1;rintangBerikut=0;khususSasaran=-1;
    gelombangBerikut=pengejarBerikut=0;ledakRoket=0;kosongkanKabar();berhenti=false;apiBerikut=0;
    for(int j=0;j<POL;++j)tembakPol[j]=0;
    for(int j=0;j<HP;++j){tembakHeli[j]=reloadHeli[j]=0;bidik[j]=-1;}
    slotHeli=0;giliran=0;
    nMacet=0;
    for(int i=0;i<BALAP;++i){majuSejak[i]=jejakSejak[i]=cobaTempel[i]=0;gagal[i]=0;}
    for(int i=0;i<BALAP;++i){turunKeluar[i]=false;nosSampai[i]=nosBoleh[i]=naikSampai[i]=0;
        peringkat[i]=i;naik[i]=0;barisY[i]=0.24f+i*0.032f;}
    sinarSasaran=-1;sinarBerikut=0;lajuBerikut=0;urutCek=0;
    for(int i=0;i<BALAP;++i){cekTabrak[i]=0;for(int k=0;k<4;++k)rusak[i][k]=0;}
    for(int i=0;i<BALAP;++i){ // polisi muncul belakangan, bertahap
        mobil[i]=buatKendaraan(SUPER[i],grid[i],hadap[i]);
        if(!mobil[i])continue;
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
        modif(mobil[i],i);
        call<SET_VEHICLE_TYRES_CAN_BURST>(mobil[i],0); // ban tidak mudah pecah
        call<MODIFY_VEHICLE_TOP_SPEED>(mobil[i],bits(80.0f));
        kebal(mobil[i],0); // tanpa armor
        call<FREEZE_ENTITY_POSITION>(mobil[i],1);
        sopir[i]=orang(mobil[i],SOPIR,-1);
        if(!sopir[i])continue;
        kebal(sopir[i],1);
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],1);beriNama(blip[i],NAMA[i]);}
        tahap[i]=0;++jadi;
    }
    // Hanya 6 atau 7 yang meledak, sisanya ditangkap.
    { int ikut[BALAP],n=0;
      for(int i=0;i<BALAP;++i)if(mobil[i]&&sopir[i])ikut[n++]=i;
      acak+=cek*2654435761u;
      jawara=n?ikut[rnd(n)]:-1;
      if(jawara>=0)kebal(mobil[jawara],1); }
    sisaElim=jadi-1; sisaLedak=6+int(cek/1000%2);
    return jadi>=2;
}
// 50 detik setelah start: blokade polisi dipasang, heli polisi datang.
static void mulaiKejar(uint32_t now){
    polisiJalan=true; ledakTerakhir=now; ledakRoket=now;
    slotHeli=now+10000; // tembakan pertama 10 detik setelah heli datang
    const V3 p=offset(bandar,0,-60.0f,0);
    for(int j=0;j<HP;++j){
        heli[j]=buatKendaraan(HELIPOL,{p.x+(j%5-2)*30.0f,p.y-(j/5)*35.0f,p.z+40.0f+(j%5)*8.0f},0);
        if(!heli[j])continue;
        call<SET_HELI_BLADES_FULL_SPEED>(heli[j]);
        call<MODIFY_VEHICLE_TOP_SPEED>(heli[j],bits(80.0f));
        pilot[j]=orang(heli[j],COP,-1); kebal(pilot[j],1); bidik[j]=-1;
        gunner[j]=orang(heli[j],COP,1); kebal(gunner[j],1);
    }
    for(uint32_t m:SUPER)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    const uint32_t lain[]={HELIPOL}; // model polisi & SOPIR masih dipakai
    for(uint32_t m:lain)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
}
// Polisi datang bertahap: 6 unit tiap 15 detik sampai 18.
static int rnd(int n);
static int pilihBuron(uint32_t now);
// Titik jalan di depan pembalap t, di luar pandangan.
static float jarakBlokade(){const float j=panjangRute()*0.3f;return j<180.0f?180.0f:j>400.0f?400.0f:j;}
static bool posDepan(int t,float jauh,V3& p,float& arah){
    const V3 m=posisi(mobil[t]); float a[3]={m.x,m.y,m.z},sisa=jauh;
    for(int k=tahap[t];k<tahap[t]+40;++k){ // telusuri rute sejauh "jauh"
        const float* c=titik(k); const float d=jarakDatar(a,c);
        if(d>=sisa&&d>0.0f){const float f=sisa/d;for(int q=0;q<3;++q)a[q]+=(c[q]-a[q])*f;sisa=0;break;}
        sisa-=d; for(int q=0;q<3;++q)a[q]=c[q];
    }
    if(sisa>0||!titikJalan({a[0],a[1],a[2]},p,arah))return false;
    const float aman=jauh*0.5f;
    if(jarak2(p,posisi(ped()))<aman*aman)return false;
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(p,posisi(mobil[i]))<aman*aman)return false;
    return true;
}
static void hapusUnit(int j){
    const int c=BALAP+j;
    hapusBlip(blip[c]);
    if(ada(penembak[j]))call<DELETE_ENTITY>(ptr(&penembak[j]));
    if(ada(sopir[c]))call<DELETE_ENTITY>(ptr(&sopir[c]));
    if(ada(mobil[c]))call<DELETE_ENTITY>(ptr(&mobil[c]));
    penembak[j]=sopir[c]=mobil[c]=0;sasaran[j]=-1;
}
// Skor kemajuan: makin besar makin di depan.
static float maju(int i){
    const V3 m=posisi(mobil[i]); const float* c=tujuan(i);
    return tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
}
// Pembalap hidup diurutkan dari yang paling tertinggal.
static int urutBelakang(int* u){
    float skor[BALAP]; int n=0;
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const float s=maju(i); int k=n++;
        while(k>0&&skor[k-1]>s){skor[k]=skor[k-1];u[k]=u[k-1];--k;}
        skor[k]=s;u[k]=i;
    }
    return n;
}
static bool modelPolisiSiap(){
    const bool m1=muat(POLISI),m2=muat(SUV),m3=muat(MOTOR),m4=muat(COP);
    return m1&&m2&&m3&&m4;
}
static bool menapak[BLOK];
// Blokade dibuat jauh, saat tanahnya belum dimuat. Begitu dimuat, mobil diturunkan lalu dikunci lagi.
static void tapakkanBlokade(uint32_t now){
    static uint32_t lalu=0; if(now-lalu<300)return; lalu=now;
    for(int j=0;j<BLOK;++j){
        const int v=mobil[BALAP+j];
        if(!ada(v)||menapak[j]||!ya(call<HAS_COLLISION_LOADED_AROUND_ENTITY>(v)))continue;
        call<FREEZE_ENTITY_POSITION>(v,0);
        menapak[j]=ya(call<SET_VEHICLE_ON_GROUND_PROPERLY>(v));
        call<FREEZE_ENTITY_POSITION>(v,1);
    }
}
static bool buatUnit(int j,const V3& p,float arah){
    const int i=BALAP+j;
    mobil[i]=buatKendaraan(jenisPolisi(j),p,arah);
    if(!mobil[i])return false;
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
    sopir[i]=orang(mobil[i],COP,-1);kebal(sopir[i],1);
    call<SET_VEHICLE_SIREN>(mobil[i],1);
    penembak[j]=jenisPolisi(j)!=MOTOR?orang(mobil[i],COP,1):0;senjata(penembak[j],PISTOL);
    blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
    if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],3);beriNama(blip[i],"Polisi");}
    sasaran[j]=-1;pindah[i]=cek;tertinggal[j]=0;
    if(j<BLOK)menapak[j]=false;
    return true;
}
static bool grupKosong(int g){
    return !ada(mobil[BALAP+g*3])&&!ada(mobil[BALAP+g*3+1])&&!ada(mobil[BALAP+g*3+2]);
}
// Blokade: 3 unit melintang jauh di depan, celah di tengah, tidak pernah berpindah.
// Dicoba dari rombongan paling belakang dulu.
static void tambahBlokade(uint32_t now){
    if(now<gelombangBerikut)return;
    int g=-1;
    for(int k=0;k<BLOK/3;++k)if(grupKosong(k)){g=k;break;}
    if(g<0||!modelPolisiSiap())return;
    gelombangBerikut=now+2000;
    int u[BALAP];const int n=urutBelakang(u);
    V3 p;float arah=0;bool dapat=false;
    for(int k=0;k<n&&k<4&&!dapat;++k){
        if(!posDepan(u[k],jarakBlokade(),p,arah))continue;
        dapat=true;
        for(int j=0;j<BLOK;++j) // jangan menumpuk dengan blokade lain
            if(ada(mobil[BALAP+j])&&jarak2(p,posisi(mobil[BALAP+j]))<jarakBlokade()*jarakBlokade()*0.5f){dapat=false;break;}
    }
    if(!dapat)return;
    static const float SAMPING[3]={-5.0f,5.0f,-10.0f};
    V3 pos[3]={p,p,p};
    for(int q=0;q<3;++q){
        const int j=g*3+q,i=BALAP+j;
        if(!buatUnit(j,pos[q],arah))break;
        if(q==0){
            for(int m=0;m<3;++m)pos[m]=offset(mobil[i],SAMPING[m],0,-0.5f);
            call<SET_ENTITY_COORDS>(mobil[i],bits(pos[0].x),bits(pos[0].y),bits(pos[0].z+0.5f),0,0,0,0);
        }
        call<SET_ENTITY_HEADING>(mobil[i],bits(arah+(q%2?-90.0f:90.0f)));
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
        call<FREEZE_ENTITY_POSITION>(mobil[i],1);
    }
    gelombangBerikut=now+6000;
}
// Pengejar: muncul jauh di belakang pembalap paling tertinggal, di luar pandangan.
static void tambahPengejar(uint32_t now){
    if(now<pengejarBerikut||!grupKosong(BLOK/3)||!modelPolisiSiap())return;
    pengejarBerikut=now+3000;
    int u[BALAP];if(!urutBelakang(u))return;
    V3 p;float arah;
    if(!titikJalan(offset(mobil[u[0]],0,-260.0f,0),p,arah)||jarak2(p,posisi(ped()))<220.0f*220.0f)return;
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(p,posisi(mobil[i]))<200.0f*200.0f)return;
    arah=real(uint32_t(call<GET_ENTITY_HEADING>(mobil[u[0]])));
    for(int q=0;q<3;++q){
        const V3 s={p.x,p.y,p.z};
        if(!buatUnit(BLOK+q,s,arah))break;
        if(q){const V3 b=offset(mobil[BALAP+BLOK],0,-12.0f*q,0);
            call<SET_ENTITY_COORDS>(mobil[BALAP+BLOK+q],bits(b.x),bits(b.y),bits(b.z),0,0,0,0);}
    }
    pengejarBerikut=now+20000;
}
// Pembalap terdepan yang masih hidup.
static int terdepan(){
    int t=-1; float skor=-1e12f;
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const V3 m=posisi(mobil[i]); const float* c=titik(tahap[i]);
        const float s=tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
        if(s>skor){skor=s;t=i;}
    }
    return t;
}
static void hentikanPolisi(){
    berhenti=true; hapusDuri(); bubarkanBlokir();
    for(int i=0;i<BALAP;++i)if(mogokSampai[i]&&balapHidup(i)){
        mogokSampai[i]=0;call<SET_VEHICLE_ENGINE_ON>(mobil[i],1,1,0);jalankan(i);
    }
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
        if(ada(mobil[c]))call<FREEZE_ENTITY_POSITION>(mobil[c],0);
        if(ada(penembak[j]))call<CLEAR_PED_TASKS>(penembak[j]);
        if(!hidup(sopir[c]))continue;
        call<SET_VEHICLE_SIREN>(mobil[c],0);
        call<TASK_VEHICLE_DRIVE_WANDER>(sopir[c],mobil[c],bits(15.0f),786603);
    }
    for(int j=0;j<HP;++j){ // heli polisi mundur menjauh
        if(ada(gunner[j]))call<CLEAR_PED_TASKS>(gunner[j]);
        const int t=terdepan();
        if(t>=0&&hidup(pilot[j]))call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits((j%5-2)*150.0f),bits(-800.0f-(j/5)*150.0f),bits(150.0f));
    }
}
// Pembalap yang mogok total keluar mobil dan angkat tangan.
static void adeganTangkap(uint32_t now){
    for(int i=0;i<BALAP;++i){
        if(status[i]!=1||!hidup(sopir[i]))continue;
        const uint32_t lama=now-waktuSerah[i];
        if(lama<2500)continue; // tunggu mobil benar-benar berhenti
        if(!turunKeluar[i]){
            turunKeluar[i]=true;
            call<CLEAR_PED_TASKS>(sopir[i]);
            call<TASK_LEAVE_VEHICLE>(sopir[i],mobil[i],256);
            continue;
        }
        const bool diDalam=ya(call<IS_PED_IN_ANY_VEHICLE>(sopir[i],0));
        if(diDalam&&lama<9000)continue;
        if(diDalam){ // cadangan kalau pintunya terhalang
            const V3 k=offset(mobil[i],-3.0f,0,0);
            call<CLEAR_PED_TASKS_IMMEDIATELY>(sopir[i]);
            call<SET_ENTITY_COORDS>(sopir[i],bits(k.x),bits(k.y),bits(k.z),0,0,0,0);
        }
        status[i]=2; umumkan(i,"RACER CAPTURED");
        call<TASK_HANDS_UP>(sopir[i],-1,0,-1,0);
    }
}
static void singkirkan(int i,uint32_t now,bool ledak=false){
    if(i==jawara)return;
    if(ledak){
        kebal(mobil[i],0); call<SET_ENTITY_PROOFS>(mobil[i],0,0,0,0,0,0,0,0); call<EXPLODE_VEHICLE>(mobil[i],1,0);
        status[i]=3; if(sisaLedak>0)--sisaLedak; umumkan(i,"SUPERCAR ELIMINATED");
    }else{ // mobil gagal menyala: berhenti, lalu pengemudi keluar angkat tangan
        status[i]=1; waktuSerah[i]=now;
        call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(0.0f));
        call<SET_VEHICLE_HANDBRAKE>(mobil[i],1);
        call<SET_VEHICLE_ENGINE_ON>(mobil[i],0,1,1);
        call<SET_VEHICLE_UNDRIVEABLE>(mobil[i],1);
        gugurBerikut=now+JEDA_TANGKAP;
    }
    --sisaElim; buron=-1; mogokSampai[i]=0; hapusBlip(blip[i]);
}
// Buronan dipilih acak, bukan urut nomor atau posisi.
static int pilihBuron(uint32_t now){
    int hidupSemua[BALAP],n=0;
    for(int i=0;i<BALAP;++i)if(i!=jawara&&balapHidup(i))hidupSemua[n++]=i;
    if(!n)return -1;
    acak=(acak^now)*1103515245u+12345u;
    return hidupSemua[(acak>>16)%uint32_t(n)];
}
static int terdekat(const V3& p,float& d){
    int t=-1;d=1e12f;
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const float x=jarak2(p,posisi(mobil[i]));
        if(x<d){d=x;t=i;}
    }
    return t;
}
// Hanya satu ban depan per mobil.
static void pecahBan(int i){
    if(banPecah[i]||rnd(100)>=15)return; // hanya 15% kena ban
    banPecah[i]=true;
    call<SET_VEHICLE_TYRES_CAN_BURST>(mobil[i],1);
    call<SET_VEHICLE_TYRE_BURST>(mobil[i],i%2,0,bits(1000.0f));
    call<SET_VEHICLE_TYRES_CAN_BURST>(mobil[i],0);
}
// Pistol polisi, peluang kena 55%. Kena: satu ban pecah + mogok 3 detik. Kena 3x: mogok total.
static void tembakPistol(int j,int t,uint32_t now){
    const int c=BALAP+j;
    const bool kenaKah=rnd(100)<55;
    const V3 a=offset(mobil[c],0,2.8f,0.8f);V3 b=posisi(mobil[t]);b.z+=0.5f;
    if(!kenaKah)b.x+=2.5f;
    call<SHOOT_SINGLE_BULLET_BETWEEN_COORDS>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),
        0,1,PISTOL,penembak[j]?penembak[j]:sopir[c],1,0,bits(200.0f));
    tembakPol[j]=now;
    if(!kenaKah)return;
    if(!peringatan[t]){peringatan[t]=now;info("Polisi menembaki pembalap",now);}
    if(++kena[t]>=3){
        if(bisaTangkap(now)){singkirkan(t,now);return;}
        kena[t]=2;
    }
    pecahBan(t);
    call<SET_VEHICLE_ENGINE_ON>(mobil[t],0,1,1); // mogok sebentar
    mogokSampai[t]=now+3000;
}
static void hapusDuri(){if(ada(duri))call<DELETE_ENTITY>(ptr(&duri));duri=0;}
// Tiap frame: ban pecah kalau mobil melindas spike strip.
static void cekDuri(uint32_t now){
    if(!duri)return;
    if(now>=duriHabis||!ada(duri)){hapusDuri();return;}
    const V3 d=posisi(duri);
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i)||jarak2(posisi(mobil[i]),d)>4.0f*4.0f)continue;
        pecahBan(i);
        info("Spike strip kena! Ban pecah",now);
        hapusDuri();
        if(++kena[i]>=3){if(bisaTangkap(now))singkirkan(i,now);else kena[i]=2;}
        return;
    }
}
static void bubarkanBlokir(){
    for(int k=0;k<2;++k){
        const int j=blokir[k]; blokir[k]=-1;
        if(j<0||!ada(mobil[BALAP+j]))continue;
        call<SET_VEHICLE_HANDBRAKE>(mobil[BALAP+j],0);
        sasaran[j]=-1;
    }
}
// Bergantian: spike strip, lalu penghalang jalan, 150 m di depan sasaran.
static void pasangRintangan(int t,uint32_t now){
    V3 p;float arah;
    if(!muat(DURI)||!titikJalan(offset(mobil[t],0,150.0f,0),p,arah)||jarak2(p,posisi(mobil[t]))<80.0f*80.0f)return;
    hapusDuri();
    duri=int(call<CREATE_OBJECT>(DURI,bits(p.x),bits(p.y),bits(p.z),0,1,0));
    if(!duri)return;
    call<SET_ENTITY_HEADING>(duri,bits(arah));
    call<PLACE_OBJECT_ON_GROUND_PROPERLY>(duri);
    duriHabis=now+15000;rintangBerikut=now+45000;info("Polisi memasang spike strip di depan",now);
}
// Roket heli biasa sengaja jatuh di samping sasaran: ledakan sinematik, tidak mengeliminasi.
static bool tembakMeleset(int j,int t,uint32_t now){
    const float laju=real(uint32_t(call<GET_ENTITY_SPEED>(mobil[t])));
    const V3 b=offset(mobil[t],(j%2?14.0f:-14.0f),laju,-0.5f);
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(b,posisi(mobil[i]))<11.0f*11.0f)return false;
    const V3 a=offset(heli[j],0,6.0f,-2.0f);
    call<SHOOT_SINGLE_BULLET_BETWEEN_COORDS>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),
        0,1,ROKET,gunner[j],1,0,bits(250.0f));
    tembakHeli[j]=now;
    return true;
}
// Heli tertinggal jauh: pindahkan ke belakang sasaran (tidak saat sasaran di terowongan).
static void susulHeli(int j,int t){
    const V3 a=posisi(heli[j]),b=posisi(mobil[t]);
    if((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)<220.0f*220.0f)return;
    const V3 c=offset(mobil[t],0,0,2.0f),d=offset(mobil[t],0,0,45.0f);
    static int kena_,ent; static uint64_t u[3],n[3]; kena_=0;
    const int h=int(call<START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE>(bits(c.x),bits(c.y),bits(c.z),bits(d.x),bits(d.y),bits(d.z),1,mobil[t],7));
    call<GET_SHAPE_TEST_RESULT>(h,ptr(&kena_),ptr(u),ptr(n),ptr(&ent));
    if(kena_)return;
    const V3 q=offset(mobil[t],(j-1)*25.0f,-90.0f,42.0f+j*8.0f);
    call<SET_ENTITY_COORDS>(heli[j],bits(q.x),bits(q.y),bits(q.z),0,0,0,0);
    call<SET_ENTITY_HEADING>(heli[j],bits(real(uint32_t(call<GET_ENTITY_HEADING>(mobil[t])))));
    call<SET_VEHICLE_FORWARD_SPEED>(heli[j],bits(real(uint32_t(call<GET_ENTITY_SPEED>(mobil[t])))));
}
// Tiga heli bergiliran: satu tembakan tiap 10 detik, reload 15 detik (heli 0: senjata khusus, 30 detik).
static void heliKejar(uint32_t now){
    static const float POSISI[HP][3]={{0.0f,-45.0f,40.0f},{-35.0f,-60.0f,48.0f},{35.0f,-75.0f,56.0f}};
    for(int j=0;j<HP;++j){
        if(!hidup(heli[j])||!hidup(pilot[j]))continue;
        if(bidik[j]>=0&&balapHidup(bidik[j])){susulHeli(j,bidik[j]);continue;}
        const int t=pilihBuron(now+j*7919);
        if(t<0)return;
        bidik[j]=t;
        call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits(POSISI[j][0]),bits(POSISI[j][1]),bits(POSISI[j][2]));
    }
    if(now<slotHeli||khususSasaran>=0)return;
    const int j=giliran;
    if(!hidup(heli[j])||!hidup(gunner[j])){giliran=(j+1)%HP;return;}
    if(now<reloadHeli[j])return;
    float d;const int t=terdekat(posisi(heli[j]),d);
    if(t<0||d>350.0f*350.0f){giliran=(j+1)%HP;return;}
    if(j==0&&sisaElim>0&&sisaLedak>0){
        khususSasaran=t;khususMulai=now;khususAsal=offset(heli[0],0,4.0f,-2.0f);
        info("Senjata khusus heli ditembakkan!",now);
    }else{
        if(!ya(call<HAS_WEAPON_ASSET_LOADED>(ROKET))||!tembakMeleset(j,t,now))return;
    }
    reloadHeli[j]=now+(j==0?30000:15000);
    slotHeli=now+10000;giliran=(j+1)%HP;
}
// Tiap frame: bola energi ungu mengejar sasaran, meledak saat sampai. Plus indikator reload.
static void efekKhusus(uint32_t now){
    if(!polisiJalan||berhenti)return;
    static char t[64];
    if(!sisaLedak)tulis("SENJATA HELI: HABIS",0.76f,0.08f,0.4f,170,170,170);
    else if(now<reloadHeli[0]){
        sambung(sambungAngka(sambung(t,"SENJATA HELI: "),int((reloadHeli[0]-now+999)/1000))," dtk");
        tulis(t,0.76f,0.08f,0.4f,255,140,0);
    }else tulis("SENJATA HELI: SIAP",0.76f,0.08f,0.4f,80,255,80);
    const int s=khususSasaran;
    if(s<0)return;
    if(!balapHidup(s)){khususSasaran=-1;return;}
    const float k=(now-khususMulai)/float(KHUSUS_TERBANG);
    if(k>=1.0f){
        khususSasaran=-1;
        if(sisaElim>0&&sisaLedak>0)singkirkan(s,now,true);
        return;
    }
    const V3 b=posisi(mobil[s]),a=khususAsal;
    const V3 p={a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,a.z+(b.z-a.z)*k};
    const float r=1.2f+0.4f*((now/60)%2);
    const float sb[6][3]={{r,0,0},{0,r,0},{0,0,r},{r*.6f,r*.6f,r*.6f},{-r*.6f,r*.6f,r*.6f},{r*.6f,-r*.6f,r*.6f}};
    for(const auto& v:sb)
        call<DRAW_LINE>(bits(p.x-v[0]),bits(p.y-v[1]),bits(p.z-v[2]),bits(p.x+v[0]),bits(p.y+v[1]),bits(p.z+v[2]),230,80,255,255);
    const float e=k>0.15f?k-0.15f:0.0f; // ekor
    call<DRAW_LINE>(bits(p.x),bits(p.y),bits(p.z),bits(a.x+(b.x-a.x)*e),bits(a.y+(b.y-a.y)*e),bits(a.z+(b.z-a.z)*e),255,200,255,200);
    call<DRAW_LIGHT_WITH_RANGE>(bits(p.x),bits(p.y),bits(p.z),200,60,255,bits(18.0f),bits(12.0f));
}
static void kejar(uint32_t now){
    call<REQUEST_WEAPON_ASSET>(ROKET,31,0);call<REQUEST_WEAPON_ASSET>(PISTOL,31,0);
    for(int i=0;i<BALAP;++i){
        if(!mogokSampai[i]||now<mogokSampai[i])continue;
        mogokSampai[i]=0;
        if(balapHidup(i)){call<SET_VEHICLE_ENGINE_ON>(mobil[i],1,1,0);jalankan(i);}
    }
    const bool pistolSiap=ya(call<HAS_WEAPON_ASSET_LOADED>(PISTOL));
    int u_[BALAP];const int hidupN=urutBelakang(u_);
    if(!hidupN)return;
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
        if(!hidup(sopir[c])||!hidup(mobil[c]))continue;
        const V3 u=posisi(mobil[c]);
        float d;const int t=terdekat(u,d);
        if(t<0)return;
        if(j>=BLOK){ // pengejar: target yang tertinggal, jaga jarak
            const int incar=u_[(j-BLOK)%(hidupN<3?hidupN:3)];
            if(sasaran[j]!=incar){sasaran[j]=incar;call<TASK_VEHICLE_CHASE>(sopir[c],sopir[incar]);
                call<SET_TASK_VEHICLE_CHASE_IDEAL_PURSUIT_DISTANCE>(sopir[c],bits(60.0f));}
            float batas=75.0f;
            if(jarak2(u,posisi(mobil[incar]))<35.0f*35.0f)
                batas=real(uint32_t(call<GET_ENTITY_SPEED>(mobil[incar])))*0.7f;
            call<SET_ENTITY_MAX_SPEED>(mobil[c],bits(batas));
        }
        if(pistolSiap&&d<110.0f*110.0f&&now-tembakPol[j]>=4000)tembakPistol(j,t,now);
        // Tertinggal jauh dan tidak terlihat: dibubarkan, penggantinya dipasang di depan.
        const bool jauhKah=j<BLOK?(now-pindah[c]>30000&&d>450.0f*450.0f):d>500.0f*500.0f;
        if(!jauhKah){tertinggal[j]=0;continue;}
        if(!tertinggal[j])tertinggal[j]=now;
        if(now-tertinggal[j]>5000&&jarak2(u,posisi(ped()))>200.0f*200.0f)hapusUnit(j);
    }
    heliKejar(now);
    const int depan=pilihBuron(now);
    if(depan>=0&&now>=rintangBerikut)pasangRintangan(depan,now);
}
// Satu mobil polisi membawa pemancar pelumpuh ala film Cars.
static void senjataPelumpuh(uint32_t now){
    if(sinarSasaran>=0){
        if(now<sinarSampai)return;
        const int t=sinarSasaran;sinarSasaran=-1;
        if(!balapHidup(t))return;
        if(bisaTangkap(now))singkirkan(t,now);
        else{ // belum jadwalnya: mesin berasap dan mogok 3 detik
            call<SET_VEHICLE_ENGINE_HEALTH>(mobil[t],bits(300.0f));
            call<SET_VEHICLE_ENGINE_ON>(mobil[t],0,1,1);mogokSampai[t]=now+3000;
        }
        return;
    }
    if(now<sinarBerikut)return;
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
        if(!hidup(mobil[c])||!hidup(sopir[c]))continue;
        float d;const int t=terdekat(posisi(mobil[c]),d);
        if(t<0||d>90.0f*90.0f)continue;
        sinarUnit=c;sinarSasaran=t;sinarSampai=now+2000;sinarBerikut=now+20000;
        info("Pemancar polisi mengunci pembalap!",now);
        return;
    }
}
// Kerusakan tabrakan dipaksa tampil: 0 depan, 1 belakang, 2 kiri, 3 kanan.
static void penyokkan(int v,int sisi,float parah){
    static const float T[4][2]={{0.0f,2.2f},{0.0f,-2.2f},{-1.0f,0.2f},{1.0f,0.2f}};
    static const int PINTU[4]={4,5,0,1}; // kap, bagasi, pintu kiri, pintu kanan
    call<SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED>(v,1);
    call<SET_VEHICLE_STRONG>(v,0);
    const float kuat=parah>2000.0f?2000.0f:parah;
    for(int k=-1;k<=1;++k){ // tiga titik supaya penyoknya lebar
        const float x=T[sisi][0]+(sisi<2?k*0.6f:0.0f),y=T[sisi][1]+(sisi<2?0.0f:k*0.8f);
        call<SET_VEHICLE_DAMAGE>(v,bits(x),bits(y),bits(0.2f),bits(kuat),bits(120.0f),1);
    }
    if(parah>900.0f){call<SMASH_VEHICLE_WINDOW>(v,sisi<2?6+sisi:sisi-2);}
    if(parah>1400.0f)call<SET_VEHICLE_DOOR_BROKEN>(v,PINTU[sisi],0);
}
// Tiap 100 ms: bentrok + perubahan laju mendadak = tabrakan di sisi itu.
static void cekBenturan(int i,uint32_t now){
    if(now-cekTabrak[i]<100)return;
    const bool baru=now-cekTabrak[i]>500; cekTabrak[i]=now;
    call<GET_ENTITY_SPEED_VECTOR>(mobil[i],1);
    const V3 l=hasil(),d={l.x-lajuLalu[i].x,l.y-lajuLalu[i].y,0}; lajuLalu[i]=l;
    if(baru||!ya(call<HAS_ENTITY_COLLIDED_WITH_ANYTHING>(mobil[i])))return;
    const float ax=d.x<0?-d.x:d.x,ay=d.y<0?-d.y:d.y,keras=ax>ay?ax:ay;
    if(keras<4.0f)return;
    const int sisi=ay>=ax?(d.y<0?0:1):(d.x>0?2:3);
    rusak[i][sisi]+=250.0f+keras*50.0f; // menumpuk: makin sering makin parah
    penyokkan(mobil[i],sisi,rusak[i][sisi]);
}
// Bantuan setir: "mata" di depan dan samping, lalu mobil didorong halus ke sisi kosong.
static uint32_t cekSetir[BALAP];
static bool adaBenda(int v,float x0,float y0,float x1,float y1,int jenis){
    const V3 a=offset(v,x0,y0,0.3f),b=offset(v,x1,y1,0.3f);
    static int kenaSinar,entitas; static uint64_t ujung[3],normal[3]; kenaSinar=0;
    const int h=int(call<START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),jenis,v,7));
    call<GET_SHAPE_TEST_RESULT>(h,ptr(&kenaSinar),ptr(ujung),ptr(normal),ptr(&entitas));
    return kenaSinar!=0;
}
static void bantuSetir(int i,uint32_t now){
    if(now-cekSetir[i]<300||mogokSampai[i])return;
    cekSetir[i]=now;
    const int v=mobil[i];
    const float laju=real(uint32_t(call<GET_ENTITY_SPEED>(v)));
    if(laju<8.0f)return;
    const float pandang=10.0f+laju*0.6f; // makin kencang makin jauh melihat
    float dorong=0.0f;
    // Pembatas atau tembok di samping / serong depan.
    const bool kiri=adaBenda(v,0,1.0f,-2.6f,1.0f,1|16)||adaBenda(v,-0.9f,2.0f,-2.6f,pandang*0.6f,1|16);
    const bool kanan=adaBenda(v,0,1.0f,2.6f,1.0f,1|16)||adaBenda(v,0.9f,2.0f,2.6f,pandang*0.6f,1|16);
    if(kiri&&!kanan)dorong=0.5f;
    else if(kanan&&!kiri)dorong=-0.5f;
    if(dorong!=0.0f)
        call<APPLY_FORCE_TO_ENTITY>(v,1,bits(dorong),bits(0.0f),bits(0.0f),bits(0.0f),bits(0.0f),bits(0.0f),0,1,1,1,0,1);
}
// ---------- AI lalu lintas: antre, menyalip, jalur sempit ----------
// Gaya: 0 agresif, 1 seimbang, 2 defensif, 3 pengejar.
static int salip[BALAP],salipTarget[BALAP];
static uint32_t salipSampai[BALAP],salipBoleh[BALAP],cekSempit[BALAP],mundurSampai[BALAP],laluBerikut=0;
static bool sempit[BALAP]; static float dasar[BALAP]; static V3 zonaMacet[8];
static void resetLalu(){
    for(int i=0;i<BALAP;++i){salip[i]=0;sempit[i]=false;salipSampai[i]=salipBoleh[i]=cekSempit[i]=mundurSampai[i]=0;
        dasar[i]=(190+(i*7)%16)/3.6f;jelajah[i]=NGEBUT;diamSejak[i]=0;}
    laluBerikut=0;
}
static bool diZona(const V3& p,float radius){
    for(int k=0;k<nMacet&&k<8;++k)if(jarak2(p,zonaMacet[k])<radius*radius)return true;
    return false;
}
static bool diJalan(const V3& p){return ya(call<IS_POINT_ON_ROAD>(bits(p.x),bits(p.y),bits(p.z),0));}
static void aturJelajah(int i,float v){
    const float beda=v-jelajah[i];
    if(beda<1.0f&&beda>-1.0f)return;
    jelajah[i]=v;call<SET_DRIVE_TASK_CRUISE_SPEED>(sopir[i],bits(v));
}
// Lurus kalau jalan sampai 260 m di depan searah dengan mobil.
static bool lurus(int v){
    static const float JARAK[3]={60.0f,150.0f,260.0f};
    const float h=real(uint32_t(call<GET_ENTITY_HEADING>(v)));
    for(float jauh:JARAK){
        V3 n;float a;const V3 d=offset(v,0,jauh,0);
        if(!titikJalan(d,n,a)||(n.x-d.x)*(n.x-d.x)+(n.y-d.y)*(n.y-d.y)>22.0f*22.0f)return false;
        float s=selisih(a,h);
        if(s>90.0f)s-=180.0f;else if(s<-90.0f)s+=180.0f;
        if(s>10.0f||s<-10.0f)return false;
    }
    return true;
}
static bool lurusKah[BALAP],kosongKah[BALAP],buntut[BALAP];
static void aturLalu(uint32_t now){
    if(now<laluBerikut)return;
    laluBerikut=now+200;
    const bool ganti=now>=lajuBerikut; if(ganti)lajuBerikut=now+8000;
    V3 p[BALAP];float fx[BALAP],fy[BALAP],laju[BALAP];bool ikut[BALAP];
    for(int i=0;i<BALAP;++i){
        ikut[i]=balapHidup(i);if(!ikut[i])continue;
        p[i]=posisi(mobil[i]);
        const float h=real(uint32_t(call<GET_ENTITY_HEADING>(mobil[i])))*0.0174533f;
        fx[i]=-__builtin_sinf(h);fy[i]=__builtin_cosf(h);
        laju[i]=real(uint32_t(call<GET_ENTITY_SPEED>(mobil[i])));
    }
    int sedangSalip=0;for(int i=0;i<BALAP;++i)if(ikut[i]&&salip[i])++sedangSalip;
    for(int i=0;i<BALAP;++i){
        if(!ikut[i]||mogokSampai[i])continue;
        const int v=mobil[i],gaya=i%4;
        // Mobil terdekat di depan (jalur sama) dan pengejar di belakang.
        int depan=-1,diam_=0;float fd=60.0f;bool dikejar=false;
        for(int k=0;k<BALAP;++k){
            if(k==i||!ikut[k])continue;
            const float dx=p[k].x-p[i].x,dy=p[k].y-p[i].y,dz=p[k].z-p[i].z;
            if(dz>6.0f||dz<-6.0f)continue;
            if(dx*dx+dy*dy<30.0f*30.0f&&laju[k]<4.0f)++diam_;
            const float f=dx*fx[i]+dy*fy[i],l=dx*fy[i]-dy*fx[i]; // l positif = kanan
            if(l<-2.8f||l>2.8f)continue;
            if(f>0&&f<fd){fd=f;depan=k;}
            if(f<0&&f>-12.0f)dikejar=true;
        }
        // Titik macet (mis. jembatan) diingat dan berikutnya dilewati satu per satu.
        if(diam_>=4&&laju[i]<4.0f&&now-mulai>15000&&!diZona(p[i],150.0f))zonaMacet[nMacet++%8]=p[i];
        if(now>=cekSempit[i]){ // pagar dekat di kiri DAN kanan = jalur sempit
            cekSempit[i]=now+600;
            sempit[i]=adaBenda(v,0,0,-7.0f,0,1|16)&&adaBenda(v,0,0,7.0f,0,1|16);
        }
        const bool rapat=sempit[i]||diZona(p[i],120.0f);
        if(ganti)dasar[i]=(190+(i*7)%16+rnd(20)+peringkat[i])/3.6f;
        lurusKah[i]=lurus(v);
        kosongKah[i]=!adaBenda(v,0,3.0f,0,110.0f,2); // tidak ada mobil di depan
        int hidupN=0;for(int k=0;k<BALAP;++k)if(ikut[k])++hidupN;
        buntut[i]=peringkat[i]>=hidupN-3&&hidupN>4; // 3 posisi paling belakang
        float target=dasar[i];
        if(nosSampai[i])target=NOS;
        if(buntut[i])target=lurusKah[i]?NOS:NGEBUT;
        if(!lurusKah[i]&&target>50.0f)target=50.0f; // belokan: sekitar 180 km/jam
        if(gaya==2&&dikejar)target+=2.0f;
        if(gaya==3&&peringkat[i]>4)target+=3.0f;
        if(rapat&&target>32.0f)target=32.0f;
        else if(diZona(p[i],260.0f)&&target>40.0f)target=40.0f; // melambat bertahap sebelum titik sempit
        // Selesai atau batal menyalip.
        if(salip[i]){
            const int k=salipTarget[i];
            bool selesai=rapat||now>=salipSampai[i]||!ikut[k];
            if(!selesai)selesai=(p[k].x-p[i].x)*fx[i]+(p[k].y-p[i].y)*fy[i]<-6.0f
                ||adaBenda(v,0,1.0f,salip[i]*3.0f,5.0f,1|2|16);
            if(selesai){salip[i]=0;--sedangSalip;}
        }
        // Mulai menyalip: maksimal 3 mobil sekaligus, peluang sesuai gaya.
        static const int PELUANG[4]={60,35,12,50};
        static const uint32_t JEDA[4]={4000,7000,11000,5000};
        if(!salip[i]&&!rapat&&sedangSalip<3&&depan>=0&&fd>6.0f&&fd<30.0f&&laju[i]>12.0f
            &&now>=salipBoleh[i]&&rnd(100)<PELUANG[gaya]){
            salipBoleh[i]=now+JEDA[gaya];
            const int awal=rnd(2)?1:-1;
            for(int n=0;n<2;++n){
                const int sisi=n?-awal:awal;
                bool kosong=true;
                for(int k=0;k<BALAP&&kosong;++k){
                    if(k==i||!ikut[k])continue;
                    const float dx=p[k].x-p[i].x,dy=p[k].y-p[i].y;
                    const float f=dx*fx[i]+dy*fy[i],l=(dx*fy[i]-dy*fx[i])*sisi;
                    if(l>2.0f&&l<6.5f&&f>-8.0f&&f<35.0f)kosong=false;
                }
                if(!kosong||!diJalan(offset(v,sisi*4.0f,12.0f,0))||!diJalan(offset(v,sisi*4.0f,25.0f,0))
                    ||adaBenda(v,sisi*1.0f,1.0f,sisi*4.5f,25.0f,1|2|16))continue;
                salip[i]=sisi;salipTarget[i]=depan;salipSampai[i]=now+5000;++sedangSalip;
                break;
            }
        }
        bool menyamping=false;
        if(salip[i]){
            target+=4.0f;
            const int k=salipTarget[i];
            const float l=((p[k].x-p[i].x)*fy[i]-(p[k].y-p[i].y)*fx[i])*salip[i];
            menyamping=l<-2.2f; // sudah cukup ke samping
            if(l>-3.2f)call<APPLY_FORCE_TO_ENTITY>(v,1,bits(salip[i]*0.6f),bits(0.0f),bits(0.0f),
                bits(0.0f),bits(0.0f),bits(0.0f),0,1,1,1,0,1);
        }
        // Antre: makin dekat mobil depan, makin pelan (tidak mendorong).
        const float aman=rapat?26.0f:16.0f;
        if(depan>=0&&fd<aman&&!menyamping){
            float ikuti=laju[depan]+(fd-9.0f)*0.6f;
            if(ikuti<2.0f)ikuti=2.0f;
            if(ikuti<target)target=ikuti;
        }
        // Rem halus: turun sedikit demi sedikit, lebih kuat hanya kalau hampir menabrak.
        const float turunMaks=depan>=0&&fd<8.0f?4.0f:2.5f;
        if(target<laju[i]-turunMaks)target=laju[i]-turunMaks;
        aturJelajah(i,target);
        call<SET_ENTITY_MAX_SPEED>(v,bits(target));
        const bool aman_=kosongKah[i]||salip[i]||buntut[i];
        if(nosSampai[i]){
            if(!lurusKah[i]||!aman_)nosSampai[i]=0; // belokan atau ada mobil: NOS mati
            else if(nosSampai[i]<now+500)nosSampai[i]=now+1500; // masih lurus: lanjut terus
        }
        // Dorongan supaya benar-benar sampai kecepatan target, hanya di jalan lurus.
        if(lurusKah[i]&&aman_&&!rapat&&!mundurSampai[i]&&now-mulai>5000&&laju[i]>20.0f&&target>laju[i]+2.0f
            &&(depan<0||fd>40.0f||menyamping)){
            const float naikkan=laju[i]+(nosSampai[i]?5.0f:3.0f);
            call<SET_VEHICLE_FORWARD_SPEED>(v,bits(naikkan>target?target:naikkan));
        }
        // Pemulihan macet tanpa teleport.
        if(mundurSampai[i]){
            if(now>=mundurSampai[i]){mundurSampai[i]=0;call<CLEAR_PED_TASKS>(sopir[i]);jalankan(i);}
            continue;
        }
        if(laju[i]>2.0f||now-mulai<6000){diamSejak[i]=0;continue;}
        if(!diamSejak[i]){diamSejak[i]=now;continue;}
        const uint32_t lama=now-diamSejak[i];
        if(lama<4000)continue;
        // Tertahan blokade atau antrean terlalu lama: tabrakan pasangan itu dimatikan supaya bisa lewat.
        for(int j=0;j<POL;++j){
            const int c=mobil[BALAP+j];
            if(!ada(c)||jarak2(p[i],posisi(c))>12.0f*12.0f)continue;
            call<SET_ENTITY_NO_COLLISION_ENTITY>(v,c,0);call<SET_ENTITY_NO_COLLISION_ENTITY>(c,v,0);
        }
        if(depan>=0&&fd<9.0f){ // sedang antre: tunggu giliran
            if(lama<12000)continue;
            call<SET_ENTITY_NO_COLLISION_ENTITY>(v,mobil[depan],0);
            call<SET_ENTITY_NO_COLLISION_ENTITY>(mobil[depan],v,0);
        }
        diamSejak[i]=0;
        call<SET_VEHICLE_ENGINE_ON>(v,1,1,0);
        if(adaBenda(v,0,2.0f,0,7.0f,1|2|16)&&!adaBenda(v,0,-2.0f,0,-7.0f,1|2|16)){ // mundur dulu
            call<TASK_VEHICLE_TEMP_ACTION>(sopir[i],v,rnd(2)?13:14,1500);
            mundurSampai[i]=now+1800;
        }else jalankan(i);
    }
}
// Api buatan mirip backfire: letupan pendek putus-putus, warna neon, inti putih.
static void segitiga(const V3& a,const V3& b,const V3& c,int r,int g,int bl,int alfa){
    call<DRAW_POLY>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),bits(c.x),bits(c.y),bits(c.z),r,g,bl,alfa);
    call<DRAW_POLY>(bits(c.x),bits(c.y),bits(c.z),bits(b.x),bits(b.y),bits(b.z),bits(a.x),bits(a.y),bits(a.z),r,g,bl,alfa);
}
// Satu lidah api: kerucut bersisi empat dari (x,y,z) ke belakang mobil.
static void lidah(int v,const V3& o,float jari,float panjang,float ex,float ez,int r,int g,int b,int alfa){
    const V3 a=offset(v,o.x-jari,o.y,o.z),t=offset(v,o.x,o.y,o.z+jari),
        k=offset(v,o.x+jari,o.y,o.z),d=offset(v,o.x,o.y,o.z-jari),u=offset(v,o.x+ex,o.y-panjang,o.z+ez);
    segitiga(a,t,u,r,g,b,alfa);segitiga(t,k,u,r,g,b,alfa);segitiga(k,d,u,r,g,b,alfa);segitiga(d,a,u,r,g,b,alfa);
}
static void apiKnalpot(int v,const int* w){
    static const char* const KNALPOT[4]={"exhaust","exhaust_2","exhaust_3","exhaust_4"};
    V3 o[4];int n=0;
    for(const char* nama:KNALPOT){
        const int b=int(call<GET_ENTITY_BONE_INDEX_BY_NAME>(v,ptr(nama)));
        if(b<0)continue;
        call<GET_WORLD_POSITION_OF_ENTITY_BONE>(v,b);const V3 q=hasil();
        call<GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS>(v,bits(q.x),bits(q.y),bits(q.z));o[n++]=hasil();
    }
    if(!n){o[0]={-0.45f,-2.3f,0.1f};o[1]={0.45f,-2.3f,0.1f};n=2;}
    for(int k=0;k<n;++k){
        if(!rnd(3))continue; // letupan putus-putus
        const float p=0.35f+rnd(50)*0.01f;
        for(int j=0;j<3;++j) // tepi api berwarna, arah acak
            lidah(v,o[k],0.08f,p*(0.7f+rnd(60)*0.01f),(rnd(11)-5)*0.025f,(rnd(11)-5)*0.02f,w[0],w[1],w[2],130);
        lidah(v,o[k],0.045f,p*0.5f,0,0,(w[0]+765)/4,(w[1]+765)/4,(w[2]+765)/4,230); // inti
    }
}
// Tes api: di mobil sendiri (tidak balapan), tahan D-pad bawah. Warna ganti tiap 2 detik.
static void tesApi(uint32_t now){
    const int p=ped(); if(!p||fase!=SANTAI||merekam||!ya(call<IS_PED_IN_ANY_VEHICLE>(p,0)))return;
    call<DISABLE_CONTROL_ACTION>(0,19,1);
    if(!ya(call<IS_DISABLED_CONTROL_PRESSED>(0,19)))return;
    const int v=int(call<GET_VEHICLE_PED_IS_IN>(p,0)); const int* w=NEON[(now/2000)%10];
    apiKnalpot(v,w);
    const V3 k=offset(v,0,-2.8f,0.2f);
    call<DRAW_LIGHT_WITH_RANGE>(bits(k.x),bits(k.y),bits(k.z),w[0],w[1],w[2],bits(4.0f),bits(6.0f));
}
// Dipanggil tiap frame: sinar, NOS, dan AI tiap pembalap.
static void efekBalap(uint32_t now){
    if(sinarSasaran>=0&&hidup(mobil[sinarUnit])&&balapHidup(sinarSasaran)){
        const V3 a=posisi(mobil[sinarUnit]),b=posisi(mobil[sinarSasaran]);
        for(int n=-1;n<=1;++n)
            call<DRAW_LINE>(bits(a.x+n*0.15f),bits(a.y),bits(a.z+1.2f),bits(b.x+n*0.15f),bits(b.y),bits(b.z),120,255,120,255);
        call<DRAW_LIGHT_WITH_RANGE>(bits(b.x),bits(b.y),bits(b.z+1.0f),120,255,120,bits(8.0f),bits(6.0f));
    }
    aturLalu(now);
    const V3 saya=posisi(ped());
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const int v=mobil[i];
        cekBenturan(i,now);
        bantuSetir(i,now);
        if(!nosSampai[i]&&(now>=nosBoleh[i]||buntut[i])&&!mogokSampai[i]&&!sempit[i]&&!mundurSampai[i]
            &&lurusKah[i]&&(kosongKah[i]||salip[i]||buntut[i])&&now-mulai>5000
            &&real(uint32_t(call<GET_ENTITY_SPEED>(v)))>25.0f&&!diZona(posisi(v),260.0f)){
            nosSampai[i]=now+8000;nosBoleh[i]=now+11000;
        }
        if(!nosSampai[i])continue;
        if(now>=nosSampai[i]){nosSampai[i]=0;continue;}
        if(jarak2(saya,posisi(v))>120.0f*120.0f)continue; // terlalu jauh untuk terlihat
        const int* w=NEON[i%10]; const V3 k=offset(v,0,-2.8f,0.2f);
        call<DRAW_LIGHT_WITH_RANGE>(bits(k.x),bits(k.y),bits(k.z),w[0],w[1],w[2],bits(4.0f),bits(6.0f));
        apiKnalpot(v,w);
    }
}
// Waypoint di peta dekat start (radius 700 m) dipakai sekali sebagai titik start persisnya.
static void ambilStart(){
    static bool terkunci=false;
    if(terkunci||ruteAktif||fase!=SANTAI||merekam||nRekam)return;
    const int w=int(call<GET_FIRST_BLIP_INFO_ID>(8));
    if(!w||!ya(call<DOES_BLIP_EXIST>(w)))return;
    call<GET_BLIP_INFO_ID_COORD>(w); const V3 c=hasil();
    const float dx=c.x-KELILING[0].x,dy=c.y-KELILING[0].y;
    if(dx*dx+dy*dy>700.0f*700.0f)return;
    V3 q;float arah;
    if(!titikJalan({c.x,c.y,KELILING[0].z},q,arah))return;
    KELILING[0]={q.x,q.y,q.z};terkunci=true;
    if(ada(bandar)){call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&bandar));bandar=0;}
    hapusBlip(tanda);
}
// Bandar taruhan berdiri di bendera start.
static void rawatBandar(const V3& v){
    const float* awal=titikMulai();
    const float dx=v.x-awal[0],dy=v.y-awal[1],d=dx*dx+dy*dy;
    if(ada(bandar)){
        if(fase==SANTAI&&d>400.0f*400.0f){call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&bandar));bandar=0;}
        return;
    }
    bandar=0;
    V3 p; float arah;
    if(d>150.0f*150.0f||!muat(SOPIR)||!titikJalan({awal[0],awal[1],awal[2]},p,arah))return;
    const float* c=titik(0);
    if(-__builtin_sinf(arah*0.0174533f)*(c[0]-p.x)+__builtin_cosf(arah*0.0174533f)*(c[1]-p.y)<0)arah+=180.0f;
    bandar=int(call<CREATE_PED>(4,SOPIR,bits(p.x),bits(p.y),bits(p.z),bits(arah),0,0));
    if(!bandar)return;
    kebal(bandar,1);call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(bandar,1);
    call<FREEZE_ENTITY_POSITION>(bandar,1);
    if(tanda&&ya(call<DOES_BLIP_EXIST>(tanda)))call<REMOVE_BLIP>(ptr(&tanda));
    tanda=int(call<ADD_BLIP_FOR_COORD>(bits(p.x),bits(p.y),bits(p.z)));
    if(tanda){call<SET_BLIP_SPRITE>(tanda,38);call<SET_BLIP_COLOUR>(tanda,5);beriNama(tanda,"Start Balap Liar");}
}
static void daftarRute(){
    static char t[64];
    sambungAngka(sambung(sambungAngka(sambung(t,"PILIH LOKASI  "),ruteAktif+1),"/"),JUMLAH_RUTE);
    tulis(t,0.30f,0.16f,0.48f,255,220,0);
    tulis("Atas/bawah: ganti. Kanan: pilih. Kiri: batal",0.30f,0.21f,0.34f,255,255,255);
    const int awal=(ruteAktif/8)*8,simpan=ruteAktif;
    for(int j=0;j<8&&awal+j<JUMLAH_RUTE;++j){
        ruteAktif=awal+j;const char* nama=ruteTerpilih().name;ruteAktif=simpan;
        const bool s=awal+j==simpan;
        tulis(nama,0.30f,0.27f+j*0.045f,0.38f,s?255:210,s?220:210,s?0:210);
        if(s)tulis(">",0.27f,0.27f+j*0.045f,0.38f,255,220,0);
    }
}
static int ruteBandar=0; // rute tempat bandar sekarang berdiri
static void kontrol(uint32_t now){
    const int p=ped(); if(!p||adegan||merekam)return;
    const bool dekat=fase==SANTAI&&ada(bandar)&&jarak2(posisi(p),posisi(bandar))<8.0f*8.0f;
    if(fase==SANTAI&&!dekat)return;
    // D-pad: atas, bawah, kiri, kanan. Fungsi bawaan game dimatikan.
    const int T[4]={27,19,47,51}; bool t[4];
    for(int i=0;i<4;++i){
        call<DISABLE_CONTROL_ACTION>(0,T[i],1);
        t[i]=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,T[i]));
    }
    const bool atas=t[0],bawah=t[1],kiri=t[2],kanan=t[3];
    if(fase==SANTAI){
        if(now<berikut)return;
        tulis("D-pad kanan: pilih rute & taruhan",0.35f,0.12f,0.45f,255,255,255);
        muatSemua();
        if(kanan){fase=PILIH_RUTE;ruteBandar=ruteAktif;}
        return;
    }
    if(fase==PILIH_RUTE){
        const int simpan=ruteAktif;
        if(atas)ruteAktif=(ruteAktif+JUMLAH_RUTE-1)%JUMLAH_RUTE;
        if(bawah)ruteAktif=(ruteAktif+1)%JUMLAH_RUTE;
        daftarRute();
        if(kiri||!ada(bandar)||jarak2(posisi(p),posisi(bandar))>20.0f*20.0f){ruteAktif=ruteBandar;fase=SANTAI;return;}
        if(!kanan||simpan!=ruteAktif)return;
        if(ruteAktif==ruteBandar){fase=MENU;pilihan=0;return;} // sudah di lokasinya: lanjut taruhan
        call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&bandar));bandar=0;hapusBlip(tanda);
        fase=SANTAI;berikut=now+1000;
        info("Rute dipilih. Pergi ke bendera start di peta, lalu tekan D-pad kanan lagi",now);
        return;
    }
    if(fase==MENU){
        tulis("Atas/bawah: pilih. Kanan: bayar $2500. Kiri: batal",0.28f,0.12f,0.45f,255,255,255);
        const bool siap=muatSemua();
        if(!siap)tulis(modelGagal>=0?MOBIL[modelGagal]:"Memuat model...",0.35f,0.17f,0.4f,255,80,80);
        if(atas)pilihan=(pilihan+BALAP-1)%BALAP;
        if(bawah)pilihan=(pilihan+1)%BALAP;
        if(kiri||!ada(bandar)||jarak2(posisi(p),posisi(bandar))>20.0f*20.0f){fase=SANTAI;return;}
        if(!kanan||!siap)return;
        if(!statUang()){info("Taruhan hanya bisa dengan Michael, Franklin, atau Trevor",now);return;}
        if(uang()<TARUHAN){info("Uang kamu kurang",now);return;}
        if(!munculkan()){lepas();info("Gagal memunculkan mobil, uang tidak dipotong",now);return;}
        ubahUang(-TARUHAN); jagoan=pilihan; fase=HITUNG; waktuGo=now+5000; menangPada=0; berhenti=false;
        call<TASK_START_SCENARIO_IN_PLACE>(bandar,ptr("WORLD_HUMAN_CHEERING"),0,1);
        return;
    }
    // Nonton (HITUNG dan BALAPAN)
    if(nonton>=0&&balapHidup(nonton)){ // nomor titik tujuan, untuk melaporkan titik yang bermasalah
        static char t[40];
        sambungAngka(sambung(t,"Menuju titik "),tahap[nonton]%int(ruteTerpilih().waypoint_count)+1);
        tulis(t,0.45f,0.08f,0.35f,120,220,255);
    }
    tulis("D-pad kiri/kanan: ganti pembalap. Atas: berhenti nonton",0.28f,0.04f,0.35f,255,255,255);
    if(atas){turun();return;}
    if(kanan)tonton(nonton<0?jagoan:nonton+1,1);
    if(kiri)tonton(nonton<0?jagoan:nonton-1,-1);
    if(nonton>=0&&!balapHidup(nonton)){ // lihat ledakan 3 detik, lalu pindah
        if(!matiSejak)matiSejak=now;
        else if(now-matiSejak>6000)tonton(nonton+1,1);
    }
}
static void hitungMundur(uint32_t now){
    static const char* const ANGKA[6]={"GO!","1","2","3","4","5"};
    if(fase==HITUNG){
        const int sisa=now<waktuGo?int((waktuGo-now+999)/1000):0;
        tulis(ANGKA[sisa>5?5:sisa],0.48f,0.3f,1.6f,255,220,0);
        if(sisa)return;
        fase=BALAPAN; aktif=true; mulai=now; resetLalu(); gugurBerikut=now+JEDA_TANGKAP;
        for(int i=0;i<BALAP;++i){
            if(!balapHidup(i))continue;
            call<FREEZE_ENTITY_POSITION>(mobil[i],0);
            call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(20.0f));
            call<SET_DRIVER_ABILITY>(sopir[i],bits(0.75f+(i*3%6)*0.05f));
            call<SET_DRIVER_AGGRESSIVENESS>(sopir[i],bits(0.15f+(i*7%10)*0.06f));
            call<SET_ENTITY_MAX_SPEED>(mobil[i],bits(NGEBUT));
            jalankan(i);
        }
    }else if(now-waktuGo<1500)tulis("GO!",0.47f,0.3f,1.6f,80,255,80);
}

static bool init(){return engine==1611||engine==1730;}
static int rnd(int n);
static char* sambung(char* d,const char* a);
static char* sambungAngka(char* d,int h);
// Satu baris petak parkir: titik petak pertama + jarak ke petak sebelahnya.
// Setelah dikunci di game, angka di layar bisa ditulis tetap di sini.
static float geserX=3.4f,geserY=0.0f,arahParkir=0.0f;
static bool tempatSiap=false; static int langkahKunci=0;
// Mobil sitaan (utuh): mencar di seluruh map. Koordinat perkiraan, ubah di sini.
static const float SEBAR[BALAP][3]={
 {215.0f,-810.0f,30.7f},{-1183.0f,-1510.0f,4.4f},{-340.0f,-775.0f,33.9f},{1137.0f,-990.0f,46.0f},{-1600.0f,-890.0f,9.0f},
 {364.0f,278.0f,103.4f},{-2030.0f,-480.0f,11.5f},{-3040.0f,590.0f,7.9f},{1700.0f,3600.0f,35.3f},{1960.0f,3750.0f,32.2f},
 {1700.0f,4940.0f,42.1f},{150.0f,6600.0f,31.8f},{-90.0f,6340.0f,31.5f},{2560.0f,380.0f,108.5f},{1210.0f,2700.0f,38.0f},
 {580.0f,2730.0f,42.1f},{-1050.0f,-2720.0f,13.8f},{1000.0f,-3100.0f,5.9f},{-560.0f,-920.0f,23.8f},{2680.0f,3280.0f,55.2f}};
// Mobil terbakar: satu lokasi rongsokan (Rogers Salvage), berpasangan dan berjarak, tidak ditumpuk.
static const float RONGSOK[3]={-470.0f,-1705.0f,18.8f};
static V3 slot(int i){
    if(stok[i]==2){const int k=i/2;return {RONGSOK[0]+(k%5)*9.0f+(i%2)*3.8f,RONGSOK[1]+(k/5)*8.0f,RONGSOK[2]+0.5f};}
    return {SEBAR[i][0],SEBAR[i][1],SEBAR[i][2]+0.5f};
}
// Tanda ? hitam untuk tiap mobil sitaan, satu tanda untuk rongsokan.
static int blipSebar[BALAP],blipRongsok=0;
static void rawatTandaSita(){
    bool adaBangkai=false;
    for(int i=0;i<BALAP;++i){
        if(stok[i]==2)adaBangkai=true;
        if(stok[i]!=1){hapusBlip(blipSebar[i]);continue;}
        if(blipSebar[i]&&ya(call<DOES_BLIP_EXIST>(blipSebar[i])))continue;
        blipSebar[i]=int(call<ADD_BLIP_FOR_COORD>(bits(SEBAR[i][0]),bits(SEBAR[i][1]),bits(SEBAR[i][2])));
        if(blipSebar[i]){call<SET_BLIP_SPRITE>(blipSebar[i],66);call<SET_BLIP_COLOUR>(blipSebar[i],40);call<SET_BLIP_SCALE>(blipSebar[i],bits(1.3f));beriNama(blipSebar[i],"Mobil Sitaan");}
    }
    if(!adaBangkai){hapusBlip(blipRongsok);return;}
    if(blipRongsok&&ya(call<DOES_BLIP_EXIST>(blipRongsok)))return;
    blipRongsok=int(call<ADD_BLIP_FOR_COORD>(bits(RONGSOK[0]),bits(RONGSOK[1]),bits(RONGSOK[2])));
    if(blipRongsok){call<SET_BLIP_SPRITE>(blipRongsok,225);call<SET_BLIP_COLOUR>(blipRongsok,40);call<SET_BLIP_SCALE>(blipRongsok,bits(1.3f));beriNama(blipRongsok,"Rongsokan");}
}
// Mobil sitaan dan bangkai asli dipindah ke lot, kerusakannya ikut.
static void kecepatanNormal(int v){
    call<MODIFY_VEHICLE_TOP_SPEED>(v,bits(0.0f));
    call<SET_ENTITY_MAX_SPEED>(v,bits(540.0f));
}
static void sita(int i){
    if(!ada(mobil[i]))return;
    kecepatanNormal(mobil[i]);
    for(int k=0;k<4;++k){rusakLot[i][k]=rusak[i][k];if(rusak[i][k]>0)penyokkan(mobil[i],k,rusak[i][k]);}
    if(ada(lelang[i]))call<DELETE_ENTITY>(ptr(&lelang[i]));
    const int v=mobil[i]; const V3 q=slot(i);
    hapusBlip(blip[i]);
    call<SET_ENTITY_COORDS>(v,bits(q.x),bits(q.y),bits(q.z),0,0,0,0);
    call<SET_ENTITY_HEADING>(v,bits(0.0f));
    call<FREEZE_ENTITY_POSITION>(v,1);
    call<SET_VEHICLE_UNDRIVEABLE>(v,0);
    call<SET_VEHICLE_HANDBRAKE>(v,0);
    call<SET_VEHICLE_ENGINE_ON>(v,0,1,1);
    call<SET_VEHICLE_DOORS_SHUT>(v,1);
    call<SET_VEHICLE_DOORS_LOCKED>(v,2);
    kebal(v,1);
    lelang[i]=v;diam[i]=true;mobil[i]=0; // tidak ikut dilepas
}
// ---------- Hukuman mati di gurun ----------
static void bersihkanAdegan(){
    for(int k=0;k<BALAP;++k){if(ada(terpidana[k]))call<DELETE_ENTITY>(ptr(&terpidana[k]));terpidana[k]=0;}
    for(int k=0;k<ALGOJO;++k){if(ada(algojo[k]))call<DELETE_ENTITY>(ptr(&algojo[k]));algojo[k]=0;}
    if(adegan>=2){ // pemain dikembalikan ke posisi semula
        const int p=ped();
        if(p){
            call<FREEZE_ENTITY_POSITION>(p,0);
            call<SET_ENTITY_COORDS>(p,bits(asalAdegan.x),bits(asalAdegan.y),bits(asalAdegan.z),0,0,0,0);
            if(ada(mobilAdegan))call<SET_PED_INTO_VEHICLE>(p,mobilAdegan,-1);
            kebal(p,0);
        }
    }
    adegan=0;nTerpidana=0;mobilAdegan=0;
}
static int orangGurun(uint32_t model,float x,float y,float z,float arah){
    const int o=int(call<CREATE_PED>(4,model,bits(x),bits(y),bits(z),bits(arah),0,0));
    if(o)call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(o,1);
    return o;
}
// true kalau adegan sudah selesai.
static bool adeganHukum(uint32_t now){
    const uint32_t lama=now-waktuAdegan;
    if(!adegan){
        for(int i=0;i<BALAP;++i)if(!status[i]&&ada(mobil[i])){ // mobil juara berhenti & diam di tempat
            call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(0.0f));
            call<FREEZE_ENTITY_POSITION>(mobil[i],1);
        }
        nTerpidana=0;
        for(int i=0;i<BALAP;++i)if(status[i]==1||status[i]==2){
            ++nTerpidana;
            if(ada(sopir[i]))call<DELETE_ENTITY>(ptr(&sopir[i]));
            sopir[i]=0;
        }
        if(!nTerpidana)return true;
        turun();
        adegan=1;waktuAdegan=now;
    }else if(adegan==1){
        const int p=ped();if(!p)return false;
        asalAdegan=posisi(p);
        mobilAdegan=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):0;
        kebal(p,1);
        call<SET_ENTITY_COORDS>(p,bits(GURUN[0]),bits(GURUN[1]-17.0f),bits(GURUN[2]+1.0f),0,0,0,0);
        call<SET_ENTITY_HEADING>(p,bits(0.0f));
        call<FREEZE_ENTITY_POSITION>(p,1);
        adegan=2;waktuAdegan=now;
    }else if(adegan==2){
        call<REQUEST_COLLISION_AT_COORD>(bits(GURUN[0]),bits(GURUN[1]),bits(GURUN[2]));
        const bool m1=muat(SOPIR),m2=muat(COP);
        static float z; z=0;
        const bool tanah=ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(GURUN[0]),bits(GURUN[1]),bits(GURUN[2]+10.0f),ptr(&z),0));
        if(lama<2000||((!m1||!m2||!tanah)&&lama<10000))return false;
        if(!tanah)z=GURUN[2];
        for(int k=0;k<nTerpidana;++k){ // berbaris, menghadap regu
            terpidana[k]=orangGurun(SOPIR,GURUN[0]+(k-(nTerpidana-1)*0.5f)*1.6f,GURUN[1],z,180.0f);
            if(terpidana[k])call<TASK_HANDS_UP>(terpidana[k],-1,0,-1,0);
        }
        for(int k=0;k<ALGOJO;++k){
            algojo[k]=orangGurun(COP,GURUN[0]+(k-(ALGOJO-1)*0.5f)*3.0f,GURUN[1]-10.0f,z,0.0f);
            senjata(algojo[k],SENAPAN);
        }
        const int p=ped();if(p)call<FREEZE_ENTITY_POSITION>(p,0);
        info("Hukuman mati para pembalap",now);
        adegan=3;waktuAdegan=now;
    }else if(adegan==3&&lama>=3000){
        for(int k=0;k<ALGOJO;++k){
            const int sasar=terpidana[k*nTerpidana/ALGOJO];
            if(hidup(algojo[k])&&hidup(sasar))call<TASK_SHOOT_AT_ENTITY>(algojo[k],sasar,4000,POLA);
        }
        adegan=4;waktuAdegan=now;
    }else if(adegan==4&&lama>=2000){
        for(int k=0;k<nTerpidana;++k)if(ada(terpidana[k])){kebal(terpidana[k],0);call<SET_ENTITY_HEALTH>(terpidana[k],0,0);}
        adegan=5;waktuAdegan=now;
    }else if(adegan==5&&lama>=6000){
        bersihkanAdegan();
        return true;
    }
    return false;
}
static float jarakBaik[BALAP];
static V3 jejak[BALAP];
static void lanjutCheckpoint(int i,uint32_t now){
    ++tahap[i];majuSejak[i]=0;
    jalankan(i);
}
// Upaya terakhir untuk mobil nyangkut/berputar: taruh di jalan besar terdekat ke arah tujuan.
// Hanya di luar pandangan, kecuali sudah sangat lama.
static bool selamatkan(int i,bool paksa){
    const V3 m=posisi(mobil[i]);
    if(!paksa&&(nonton==i||jarak2(m,posisi(ped()))<150.0f*150.0f||ya(call<IS_ENTITY_ON_SCREEN>(mobil[i]))))return false;
    const float* c=nyata[i];
    const float dx=c[0]-m.x,dy=c[1]-m.y,d=__builtin_sqrtf(dx*dx+dy*dy);
    if(d<1.0f)return false;
    const float jauh=d<70.0f?d:70.0f;
    const float titikAju[3]={m.x+dx/d*jauh,m.y+dy/d*jauh,m.z};
    V3 q;float arah;
    if(!nodeJalan(titikAju,c,ruteAktif?1:0,q,arah)||jarak2(q,m)>250.0f*250.0f)return false;
    for(int k=0;k<BALAP;++k)if(k!=i&&balapHidup(k)&&jarak2(q,posisi(mobil[k]))<8.0f*8.0f)return false;
    call<CLEAR_PED_TASKS>(sopir[i]);
    call<SET_ENTITY_COORDS>(mobil[i],bits(q.x),bits(q.y),bits(q.z+0.5f),0,0,0,0);
    call<SET_ENTITY_HEADING>(mobil[i],bits(arah));
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
    call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(20.0f));
    mundurSampai[i]=0;jalankan(i);
    return true;
}
// Radius menyesuaikan jarak antar titik. Lewat kalau masuk radius atau sudah melampauinya.
static void cekCheckpoint(int i,uint32_t now){
    // titik jalan baru bisa ditemukan setelah dekat: arahkan ulang sekali
    if(!menempel[i]&&now>=cobaTempel[i]){
        cobaTempel[i]=now+3000;
        const float* t=tujuan(i); const V3 m=posisi(mobil[i]);
        if((m.x-t[0])*(m.x-t[0])+(m.y-t[1])*(m.y-t[1])<500.0f*500.0f)jalankan(i);
    }
    const float* b=titik(tahap[i]-1); const float* c=nyata[i]; const float* n=titik(tahap[i]+1);
    const V3 m=posisi(mobil[i]); const float mm[3]={m.x,m.y,m.z};
    const float d=jarakDatar(mm,c),masuk=jarakDatar(b,c),keluar=jarakDatar(c,n);
    float radius=0.35f*(masuk<keluar?masuk:keluar);
    radius=radius<30.0f?30.0f:radius>300.0f?300.0f:radius;
    float batas=0.5f*masuk; batas=batas<radius?radius:batas>800.0f?800.0f:batas;
    if(pakaiRekaman()){radius=30.0f;batas=80.0f;} // ikuti titik buatan dengan ketat
    if(pakaiRekaman()){ // rute buatan: titik 1, 2, 3 ... tidak boleh dilompati
        if(d<35.0f){gagal[i]=0;lanjutCheckpoint(i,now);return;}
        if(mogokSampai[i]){majuSejak[i]=jejakSejak[i]=0;return;}
        if(!majuSejak[i]||d<jarakBaik[i]-25.0f){jarakBaik[i]=d;majuSejak[i]=now;return;}
        if(now-majuSejak[i]<12000)return;
        majuSejak[i]=now; ++gagal[i];
        if(gagal[i]>=6){gagal[i]=0;lanjutCheckpoint(i,now);return;} // titik benar-benar tak bisa dicapai
        if(!selamatkan(i,gagal[i]>=2))jalankan(i);
        return;
    }
    if(d<radius||(d<batas&&(m.x-c[0])*(c[0]-b[0])+(m.y-c[1])*(c[1]-b[1])>0)){gagal[i]=0;lanjutCheckpoint(i,now);return;}
    if(mogokSampai[i]){majuSejak[i]=jejakSejak[i]=0;return;}
    // Titik tujuan sudah di belakang: jangan putar balik, lanjut ke titik berikutnya.
    const float h=real(uint32_t(call<GET_ENTITY_HEADING>(mobil[i])))*0.0174533f;
    if(d<150.0f&&real(uint32_t(call<GET_ENTITY_SPEED>(mobil[i])))>5.0f
        &&-__builtin_sinf(h)*(c[0]-m.x)+__builtin_cosf(h)*(c[1]-m.y)<0){gagal[i]=0;lanjutCheckpoint(i,now);return;}
    // Nyangkut: 12 detik hampir tidak berpindah.
    if(!jejakSejak[i]||jarak2(m,jejak[i])>60.0f*60.0f){jejak[i]=m;jejakSejak[i]=now;}
    else if(now-jejakSejak[i]>12000){
        if(selamatkan(i,now-jejakSejak[i]>25000)){jejakSejak[i]=0;majuSejak[i]=0;return;}
    }
    // Berputar-putar: 15 detik tidak mendekat. Lewati titik, kalau terulang pindahkan ke jalan.
    if(!majuSejak[i]||d<jarakBaik[i]-25.0f){jarakBaik[i]=d;majuSejak[i]=now;return;}
    if(now-majuSejak[i]>15000){
        if(++gagal[i]>=2&&selamatkan(i,gagal[i]>=3)){gagal[i]=0;majuSejak[i]=0;return;}
        lanjutCheckpoint(i,now);
    }
}
static void balapan(uint32_t now){
    if(menangPada){ // 5 detik bertahan sudah lewat: hukuman di gurun
        if(!adeganHukum(now))return;
        for(int i=0;i<BALAP;++i){
            if(status[i]){stok[i]=status[i]==3?2:1;sita(i);}
            else if(ada(mobil[i])){ // mobil juara dipindah ke pelosok
                const int v=mobil[i];mobil[i]=0;hapusBlip(blip[i]);kecepatanNormal(v);
                simpanJuara(i,v);
            }
        }
        lepas();berikut=now+60000; // lepas() menghapus semua sopir
        return;
    }
    if(!polisiJalan&&now-mulai>=50000)mulaiKejar(now);
    int sisa=0,akhir=-1;
    for(int i=0;i<BALAP;++i){
        if(balapHidup(i)){++sisa;akhir=i;}
    }
    for(int i=0;i<BALAP;++i){ // rusak sungguhan: hancur = meledak, mesin mati = ditangkap
        if(status[i]||!ada(mobil[i]))continue;
        if(!hidup(mobil[i])){
            status[i]=3;--sisaElim;if(sisaLedak>0)--sisaLedak;hapusBlip(blip[i]);umumkan(i,"RACER ELIMINATED");
        }else if(!mogokSampai[i]&&sisaElim>0&&!ya(call<IS_VEHICLE_DRIVEABLE>(mobil[i],0)))singkirkan(i,now);
    }
    adeganTangkap(now);
    if(polisiJalan&&sisa>1){
        tambahBlokade(now);tambahPengejar(now);senjataPelumpuh(now);
        // Cadangan: 30 detik lewat jadwal belum ada yang kena, pilih satu secara acak.
        if(now>=gugurBerikut+30000&&sisaElim>0){
            const int k=pilihBuron(now);
            if(k>=0)singkirkan(k,now);
        }
    }
    for(int i=0;i<BALAP;++i){ // rute diputari terus sampai tersisa satu
        if(!balapHidup(i))continue;
    }
    if(sisa==1){
        if(!satuSejak){satuSejak=now;hentikanPolisi();}
        if(now-satuSejak<5000)return;
        menangPada=now;
        if(akhir==jagoan){ubahUang(HADIAH);info("Jagoanmu menang! Kamu dapat $25000",now);}
        else info("Jagoanmu kalah. Taruhan hangus",now);
        if(blip[akhir])call<SET_BLIP_COLOUR>(blip[akhir],2);
        return;
    }
    if(!sisa||now-mulai>2700000){
        ubahUang(TARUHAN);info("Balapan batal, taruhan dikembalikan",now);
        lepas();berikut=now+60000;
    }
}
// ---------- Lelang mobil sitaan ----------
static int rnd(int n){acak=acak*1103515245u+12345u;return int((acak>>16)%uint32_t(n));}
static char* sambung(char* d,const char* a){while(*a)*d++=*a++;*d=0;return d;}
static char* sambungAngka(char* d,int h){
    char t[12];int n=0;do{t[n++]=char('0'+h%10);h/=10;}while(h);
    while(n)*d++=t[--n];*d=0;return d;
}
static int hargaAwal(int i){return HARGA[i]/(stok[i]==2?10:3);}
static void lepasPed(int& o){if(ada(o))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&o));o=0;}
static void bereskanPenawar(){
    lepasPed(mc);
    for(int k=0;k<PENONTON;++k)lepasPed(penonton[k]);
    for(int k=0;k<7;++k){if(ada(penawar[k]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&penawar[k]));penawar[k]=0;}
    nPenawar=0;barang=-1;
}
// NPC acara lelang: diam di tempat dan kebal.
static int orangLelang(float dx,float dy,float arah,const char* gaya){
    const int o=int(call<CREATE_PED>(4,SOPIR,bits(LELANG[0]+dx),bits(LELANG[1]+dy),bits(LELANG[2]),bits(arah),0,0));
    if(!o)return 0;
    call<SET_PED_RANDOM_COMPONENT_VARIATION>(o,0);
    call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(o,1);kebal(o,1);
    call<TASK_START_SCENARIO_IN_PLACE>(o,ptr(gaya),0,1);
    return o;
}
static void siapkanPenawar(){
    if(nPenawar||!muat(SOPIR))return;
    nPenawar=7;
    for(int k=0;k<nPenawar;++k)
        penawar[k]=orangLelang(-14.0f,-9.0f+k*3.0f,270.0f,"WORLD_HUMAN_STAND_IMPATIENT");
    mc=orangLelang(1.0f,-3.0f,90.0f,"WORLD_HUMAN_CLIPBOARD"); // MC menghadap peserta
    for(int k=0;k<PENONTON;++k) // 2 baris x 10 orang di belakang penawar
        penonton[k]=orangLelang(-17.5f-(k/10)*2.0f,-13.5f+(k%10)*3.0f,270.0f,
            k%3?"WORLD_HUMAN_STAND_MOBILE":"WORLD_HUMAN_CHEERING");
}
static void pajang(int i){
    if(!muat(SUPER[i]))return;
    const V3 q=slot(i);
    const int v=buatKendaraan(SUPER[i],q,0);
    if(!v)return;
    lelang[i]=v;
    modif(v,i);
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(v);
    call<SET_VEHICLE_DOORS_LOCKED>(v,2);
    call<SET_VEHICLE_ENGINE_ON>(v,0,1,1);
    kebal(v,0); // bekas balapan: penyok, tidak diperbaiki
    // Sama seperti saat balapan, ditambah lecet bekas sitaan.
    for(int k=0;k<4;++k)if(rusakLot[i][k]>0||k==0||k==3)penyokkan(v,k,rusakLot[i][k]+400.0f);
    if(stok[i]==2){call<EXPLODE_VEHICLE>(v,0,1);return;} // jadi bangkai gosong
    kebal(v,1);
}
// ---------- Mobil derek ----------
static void suara(int k,const char* kata){
    if(k>=0&&ada(penawar[k]))call<PLAY_PED_AMBIENT_SPEECH_NATIVE>(penawar[k],ptr(kata),ptr("SPEECH_PARAMS_FORCE_SHOUTED"));
}
static void lepasDerek(){
    if(ada(bawaan))call<DELETE_ENTITY>(ptr(&bawaan));
    if(ada(sopirDerek))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopirDerek));
    if(ada(derek))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&derek));
    bawaan=sopirDerek=derek=0;tahapDerek=0;
}
static void panggilDerek(int i,uint32_t now){
    const uint32_t m=joaat("flatbed");
    const bool m1=muat(m),m2=muat(SOPIR);
    if(!m1||!m2){info("Mobil derek sedang disiapkan, tekan lagi",now);return;}
    if(!ada(lelang[i]))pajang(i);
    if(!ada(lelang[i]))return;
    derek=buatKendaraan(m,{LELANG[0]-6.0f,LELANG[1]-45.0f,LELANG[2]},0);
    if(!derek)return;
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(derek);
    sopirDerek=orang(derek,SOPIR,-1);
    call<FREEZE_ENTITY_POSITION>(lelang[i],0);diam[i]=false;
    call<ATTACH_ENTITY_TO_ENTITY>(lelang[i],derek,0,bits(0.0f),bits(-2.2f),bits(1.1f),
        bits(0.0f),bits(0.0f),bits(0.0f),0,0,0,0,2,1);
    if(sopirDerek)call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopirDerek,derek,bits(LELANG[0]-6.0f),bits(LELANG[1]),bits(LELANG[2]),bits(8.0f),786603,bits(3.0f));
    barang=i;tahapDerek=1;waktuDerek=now;
}
// Lelang dibatalkan (pemain pergi): mobil dikembalikan ke lot sita.
static void batalLelang(){
    if(tahapDerek==3||!derek){lepasDerek();return;}
    const int i=barang;
    if(i>=0&&ada(lelang[i])){
        call<DETACH_ENTITY>(lelang[i],1,1);
        const V3 q=slot(i);
        call<SET_ENTITY_COORDS>(lelang[i],bits(q.x),bits(q.y),bits(q.z),0,0,0,0);
        call<FREEZE_ENTITY_POSITION>(lelang[i],1);diam[i]=true;
    }
    lepasDerek();
}
static void tutupLelang(uint32_t now){
    const int i=barang;barang=-1;
    if(ada(mc))call<PLAY_PED_AMBIENT_SPEECH_NATIVE>(mc,ptr("GENERIC_THANKS"),ptr("SPEECH_PARAMS_FORCE_SHOUTED"));
    for(int k=0;k<PENONTON;++k)if(ada(penonton[k]))call<TASK_START_SCENARIO_IN_PLACE>(penonton[k],ptr("WORLD_HUMAN_CHEERING"),0,1);
    tahapDerek=3;waktuDerek=now;
    if(pemegang==-2&&statUang()&&uang()>=harga){ // diturunkan dari derek, jadi milikmu
        ubahUang(-harga);
        if(ada(lelang[i])){
            call<DETACH_ENTITY>(lelang[i],1,1);
            call<SET_ENTITY_COORDS>(lelang[i],bits(LELANG[0]),bits(LELANG[1]+6.0f),bits(LELANG[2]+0.5f),0,0,0,0);
            call<SET_VEHICLE_ON_GROUND_PROPERLY>(lelang[i]);
            kebal(lelang[i],0);
            call<SET_VEHICLE_DOORS_LOCKED>(lelang[i],1);
            call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&lelang[i]));
        }
        info("DEAL! Mobil itu milikmu",now);
        lelang[i]=0;stok[i]=0;
    }else if(pemegang>=0){ // dibawa pergi pemenangnya
        static char t[96];sambung(sambung(t,PENAWAR[pemegang])," menang lelang");info(t,now);
        suara(pemegang,"GENERIC_THANKS");
        bawaan=lelang[i];lelang[i]=0;stok[i]=0;
    }else{info("Uang tidak cukup, lelang batal",now);barang=i;batalLelang();barang=-1;return;}
    if(ada(sopirDerek))call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopirDerek,derek,bits(LELANG[0]-6.0f),bits(LELANG[1]+70.0f),bits(LELANG[2]),bits(8.0f),786603,bits(3.0f));
}
static void tawar(int siapa,uint32_t now){
    harga+=HARGA[barang]/20;++jumlahBid;pemegang=siapa;
    bidBerikut=now+3000+rnd(1500);
    if(siapa>=0&&ada(penawar[siapa])){
        call<TASK_START_SCENARIO_IN_PLACE>(penawar[siapa],ptr("WORLD_HUMAN_CHEERING"),0,1);
        static const char* const KATA[4]={"GENERIC_HI","GENERIC_THANKS","GENERIC_INSULT_MED","GENERIC_CURSE_MED"};
        suara(siapa,KATA[rnd(4)]);
    }else if(nPenawar)suara(rnd(nPenawar),"GENERIC_CURSE_MED"); // mereka kesal kamu menawar
}
static int penawarLain(){
    int k=rnd(nPenawar);if(k==pemegang)k=(k+1)%nPenawar;return k;
}
static void tandaPeta(int& b,const float* t,int ikon,const char* nama){
    if(b&&ya(call<DOES_BLIP_EXIST>(b)))return;
    b=int(call<ADD_BLIP_FOR_COORD>(bits(t[0]),bits(t[1]),bits(t[2])));
    if(b){call<SET_BLIP_SPRITE>(b,ikon);call<SET_BLIP_COLOUR>(b,2);beriNama(b,nama);}
}
// Lot sita: mobil tangkapan dan bangkai, hanya dipajang.
// Mobil juara: tiap pemenang dipajang di pelosok, tandanya tetap ada di balapan berikutnya.
static const int IKON_JUARA=38,WARNA_JUARA=17; // 17 = oranye // ganti IKON_JUARA kalau mau bentuk ikon lain
static const float PELOSOK[BALAP][3]={
 {-2200.0f,4260.0f,47.0f},{3310.0f,5180.0f,19.0f},{1430.0f,6550.0f,17.0f},{-1580.0f,5160.0f,19.5f},{2440.0f,4960.0f,46.0f},
 {-1110.0f,4920.0f,218.0f},{2950.0f,2790.0f,40.0f},{67.0f,3710.0f,39.7f},{-2900.0f,3150.0f,11.0f},{1390.0f,3600.0f,35.0f},
 {3800.0f,4460.0f,4.5f},{2220.0f,5600.0f,54.0f},{-750.0f,5540.0f,33.5f},{-1900.0f,2030.0f,141.0f},{2480.0f,1580.0f,32.5f},
 {500.0f,5590.0f,795.0f},{-1600.0f,4470.0f,2.0f},{900.0f,2120.0f,51.0f},{3500.0f,3760.0f,30.0f},{-2300.0f,430.0f,174.0f}};
static int menang[BALAP],blipMenang[BALAP]; static bool menangBeku[BALAP];
static void simpanJuara(int i,int v){
    if(ada(menang[i]))call<DELETE_ENTITY>(ptr(&menang[i])); // menang lagi: ganti yang lama
    hapusBlip(blipMenang[i]);
    call<SET_ENTITY_COORDS>(v,bits(PELOSOK[i][0]),bits(PELOSOK[i][1]),bits(PELOSOK[i][2]+0.5f),0,0,0,0);
    call<FREEZE_ENTITY_POSITION>(v,1);
    call<SET_VEHICLE_ENGINE_ON>(v,0,1,1);
    kebal(v,0);
    menang[i]=v;menangBeku[i]=true;
}
static void juaraTick(){
    const int p=ped();if(!p)return;
    const V3 v=posisi(p);
    for(int i=0;i<BALAP;++i){
        if(!ada(menang[i])){menang[i]=0;hapusBlip(blipMenang[i]);continue;}
        if(ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))&&int(call<GET_VEHICLE_PED_IS_IN>(p,0))==menang[i]){ // diambil pemain
            hapusBlip(blipMenang[i]);call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&menang[i]));menang[i]=0;continue;
        }
        if(!blipMenang[i]||!ya(call<DOES_BLIP_EXIST>(blipMenang[i]))){
            blipMenang[i]=int(call<ADD_BLIP_FOR_COORD>(bits(PELOSOK[i][0]),bits(PELOSOK[i][1]),bits(PELOSOK[i][2])));
            if(blipMenang[i]){call<SET_BLIP_SPRITE>(blipMenang[i],IKON_JUARA);call<SET_BLIP_COLOUR>(blipMenang[i],WARNA_JUARA);call<SET_BLIP_SCALE>(blipMenang[i],bits(1.3f));beriNama(blipMenang[i],"Mobil Juara");}
        }
        const float dx=v.x-PELOSOK[i][0],dy=v.y-PELOSOK[i][1],d=dx*dx+dy*dy;
        if(d>200.0f*200.0f){if(!menangBeku[i]){call<FREEZE_ENTITY_POSITION>(menang[i],1);menangBeku[i]=true;}continue;}
        if(d<60.0f*60.0f){ // tanda ! emas melayang di atas mobil
            const V3 m=posisi(menang[i]);
            call<SET_DRAW_ORIGIN>(bits(m.x),bits(m.y),bits(m.z+1.8f),0);
            tulis("!",0.0f,0.0f,1.2f,255,140,0);
            call<CLEAR_DRAW_ORIGIN>();
        }
        if(d>150.0f*150.0f||!menangBeku[i])continue;
        static float z; z=0;
        if(!ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(PELOSOK[i][0]),bits(PELOSOK[i][1]),bits(PELOSOK[i][2]+20.0f),ptr(&z),0)))continue;
        call<SET_ENTITY_COORDS>(menang[i],bits(PELOSOK[i][0]),bits(PELOSOK[i][1]),bits(z+0.5f),0,0,0,0);
        call<FREEZE_ENTITY_POSITION>(menang[i],0);
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(menang[i]);
        menangBeku[i]=false;
    }
}
static void sitaTick(){
    rawatTandaSita();
    const int p=ped();if(!p)return;
    const V3 v=posisi(p);
    for(int i=0;i<BALAP;++i){
        if(!stok[i]||i==dibawa||(i==barang&&tahapDerek))continue;
        const V3 q=slot(i);
        const float dx=v.x-q.x,dy=v.y-q.y,d=dx*dx+dy*dy;
        if(d>200.0f*200.0f){ // jauh: bekukan supaya tidak jatuh menembus tanah
            if(ada(lelang[i])&&!diam[i]){call<FREEZE_ENTITY_POSITION>(lelang[i],1);diam[i]=true;}
            continue;
        }
        if(d>150.0f*150.0f)continue;
        if(!ada(lelang[i])){pajang(i);diam[i]=true;}
        if(!ada(lelang[i])||!diam[i])continue;
        static float z; z=0;
        if(!ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(q.x),bits(q.y),bits(q.z+(stok[i]==2?6.0f:20.0f)),ptr(&z),0)))continue;
        call<SET_ENTITY_COORDS>(lelang[i],bits(q.x),bits(q.y),bits(z+0.5f),0,0,0,0);
        call<FREEZE_ENTITY_POSITION>(lelang[i],0);
        call<SET_ENTITY_HEADING>(lelang[i],bits(stok[i]==2?0.0f:float(i*37%360)));
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(lelang[i]);
        diam[i]=false;
    }
}
static void lelangTick(uint32_t now){
    tandaPeta(blipLelang,LELANG,225,"Lelang Mobil Sitaan");
    const int p=ped();if(!p)return;
    const V3 v=posisi(p);
    const float dx=v.x-LELANG[0],dy=v.y-LELANG[1],d=dx*dx+dy*dy;
    if(d>150.0f*150.0f){if(tahapDerek)batalLelang();if(nPenawar)bereskanPenawar();return;}
    acak+=now;
    siapkanPenawar();
    if(tahapDerek==3){if(now-waktuDerek>10000)lepasDerek();return;}
    if(!nPenawar)return;
    int pilih=-1;
    for(int i=0;i<BALAP;++i)if(stok[i]==1){pilih=i;break;} // bangkai tidak dilelang
    if(!tahapDerek&&(pilih<0||d>25.0f*25.0f))return;
    call<DISABLE_CONTROL_ACTION>(0,51,1);call<DISABLE_CONTROL_ACTION>(0,47,1);
    const bool kanan=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,51));
    const bool kiri=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,47));
    static char t[128];
    if(!tahapDerek){
        sambungAngka(sambung(t,"D-pad kanan: panggil derek, harga awal $"),hargaAwal(pilih));
        tulis(t,0.3f,0.12f,0.45f,255,255,255);
        if(kanan)panggilDerek(pilih,now);
        return;
    }
    if(tahapDerek==1){
        tulis("Mobil derek sedang datang...",0.35f,0.12f,0.45f,255,255,255);
        const V3 tuju={LELANG[0]-6.0f,LELANG[1],LELANG[2]};
        const bool sampai=ada(derek)&&jarak2(posisi(derek),tuju)<7.0f*7.0f;
        if(!sampai&&now-waktuDerek<15000)return;
        if(!sampai){ // tersangkut di gurun: pindahkan
            call<SET_ENTITY_COORDS>(derek,bits(tuju.x),bits(tuju.y),bits(tuju.z+0.5f),0,0,0,0);
            call<SET_VEHICLE_ON_GROUND_PROPERLY>(derek);
        }
        if(ada(sopirDerek))call<CLEAR_PED_TASKS>(sopirDerek);
        call<SET_VEHICLE_FORWARD_SPEED>(derek,bits(0.0f));
        tahapDerek=2;harga=hargaAwal(barang);jumlahBid=0;pemegang=-1;targetBid=10+rnd(11);
        tawar(rnd(nPenawar),now); // NPC menawar duluan
        return;
    }
    char* u=sambungAngka(sambung(t,"Bid "),jumlahBid);
    u=sambungAngka(sambung(u,": $"),harga);
    sambung(sambung(u," oleh "),pemegang==-2?"KAMU":PENAWAR[pemegang]);
    tulis(t,0.3f,0.12f,0.5f,255,220,0);
    tulis("MC: Ada yang berani menawar lebih tinggi?",0.32f,0.07f,0.4f,80,255,80);
    tulis("D-pad kanan: naikkan tawaran. Kiri: mundur",0.32f,0.17f,0.38f,255,255,255);
    if(kiri){
        if(pemegang==-2)pemegang=rnd(nPenawar);
        tutupLelang(now);return;
    }
    if(kanan&&pemegang!=-2&&jumlahBid<20){
        if(uang()<harga+HARGA[barang]/20)info("Uang kamu tidak cukup",now);
        else tawar(-2,now);
        return;
    }
    if(now<bidBerikut)return;
    const bool timpa=jumlahBid<targetBid||(pemegang==-2&&jumlahBid<20&&rnd(2));
    if(timpa)tawar(penawarLain(),now);
    else tutupLelang(now);
}
// Selama balapan pemain tidak bisa mati dan tidak bisa jadi buronan.
static void lindungiPemain(){
    static bool dilindungi=false;
    const bool perlu=fase==HITUNG||fase==BALAPAN||adegan;
    if(!perlu&&!dilindungi)return;
    const int p=ped(); if(!p)return;
    const int id=int(call<PLAYER_ID>());
    kebal(p,perlu);
    call<SET_POLICE_IGNORE_PLAYER>(id,perlu);
    call<SET_MAX_WANTED_LEVEL>(perlu?0:5);
    if(perlu)call<CLEAR_PLAYER_WANTED_LEVEL>(id);
    dilindungi=perlu;
}
// Rute buatan sendiri: titik dipasang satu per satu, tampil kuning di peta.
static int blipTitik[MAKS_REKAM];
// Garis GPS kuning (warna HUD 12).
static void titikGaris(float x,float y,float z){call<ADD_POINT_TO_GPS_CUSTOM_ROUTE>(bits(x),bits(y),bits(z));}
static void info(const char* t,uint32_t now);
static char* sambung(char* d,const char* a);
static char* sambungAngka(char* d,int h);
static void hapusGaris(){call<SET_GPS_CUSTOM_ROUTE_RENDER>(0,18,30);call<CLEAR_GPS_CUSTOM_ROUTE>();}
// Bentuk garis diambil dari GPS game ruas demi ruas (PERCOBAAN), lalu digambar sebagai satu garis.
// Ruas yang tidak berhasil diambil tetap lurus.
static const int MAKS_JALUR=900;
static street_races_data::Vec3 jalur[MAKS_JALUR];
static int nJalur=0,ruas=0,ruasJalan=0; static uint32_t tandaRute=0,mintaRuas=0;
static uint32_t cirian(){
    uint32_t h=2166136261u^uint32_t(nRekam)^(merekam?0x9000u:0u);
    for(int k=0;k<nRekam;++k){h=(h^bits(rekam[k].x))*16777619u;h=(h^bits(rekam[k].y))*16777619u;}
    return h;
}
static int jumlahRuas(){return nRekam<2?0:(!merekam&&nRekam>=3?nRekam:nRekam-1);}
static bool jalurSiap(){return tandaRute==cirian()&&ruas>=jumlahRuas()&&nJalur>1;}
static void gambarRute(){} // garis kuning dihapus
static float jauh2(float x,float y,const street_races_data::Vec3& b){return (x-b.x)*(x-b.x)+(y-b.y)*(y-b.y);}
static bool contohRuas(const street_races_data::Vec3& a,const street_races_data::Vec3& b,int jenis){
    const int awal=nJalur;
    const float lurus=__builtin_sqrtf(jauh2(a.x,a.y,b));
    float langkah=panjangRute()/500.0f; if(langkah<25.0f)langkah=25.0f;
    bool sampai=false;
    for(float d=0;d<lurus*3.0f+300.0f&&nJalur<MAKS_JALUR-1;d+=langkah){
        static uint64_t p[3]; p[0]=p[1]=p[2]=0;
        if(!ya(call<GET_POS_ALONG_GPS_TYPE_ROUTE>(ptr(p),0,bits(d),jenis)))break;
        const float x=real(uint32_t(p[0])),y=real(uint32_t(p[1])),z=real(uint32_t(p[2]));
        if(d==0&&jauh2(x,y,a)>80.0f*80.0f)break; // rute lain (misalnya waypoint pemain)
        jalur[nJalur++]={x,y,z};
        if(jauh2(x,y,b)<(langkah+15.0f)*(langkah+15.0f)){sampai=true;break;}
    }
    if(!sampai)nJalur=awal;
    return sampai;
}
static void susunJalur(uint32_t now){
    const uint32_t c=cirian();
    if(c!=tandaRute){tandaRute=c;nJalur=ruas=ruasJalan=0;mintaRuas=0;}
    const int n=jumlahRuas(); if(ruas>=n)return;
    const auto& a=rekam[ruas]; const auto& b=rekam[(ruas+1)%nRekam];
    if(!mintaRuas){
        call<CLEAR_GPS_MULTI_ROUTE>(); call<START_GPS_MULTI_ROUTE>(12,0,0);
        call<ADD_POINT_TO_GPS_MULTI_ROUTE>(bits(a.x),bits(a.y),bits(a.z));
        call<ADD_POINT_TO_GPS_MULTI_ROUTE>(bits(b.x),bits(b.y),bits(b.z));
        call<SET_GPS_MULTI_ROUTE_RENDER>(1);
        mintaRuas=now;return;
    }
    if(now-mintaRuas<400)return;
    if(contohRuas(a,b,0)||contohRuas(a,b,1)||contohRuas(a,b,2))++ruasJalan;
    else if(nJalur<MAKS_JALUR-1){jalur[nJalur++]=a;jalur[nJalur++]=b;}
    call<SET_GPS_MULTI_ROUTE_RENDER>(0); call<CLEAR_GPS_MULTI_ROUTE>();
    ++ruas;mintaRuas=0;
    if(ruas>=n){
        static char t[48]; sambung(sambungAngka(sambung(sambungAngka(sambung(t,"Garis ikut jalan: "),ruasJalan),"/"),n)," ruas");
        info(t,now); gambarRute();
    }
}
// 5 slot peta, disimpan di penyimpanan aplikasi game.
static const int SLOT=5; static int slotPeta=0,isiSlot[SLOT]; static bool pilihSlot=false;
static const char* berkasRute(int k){
    static char jalur[200],pkg[128];
    if(!pkg[0]){
        FILE* f=fopen("/proc/self/cmdline","rb");
        if(f){size_t n=fread(pkg,1,sizeof(pkg)-1,f);pkg[n]=0;fclose(f);}
        for(char* c=pkg;*c;++c)if(*c==':'){*c=0;break;}
    }
    snprintf(jalur,sizeof jalur,"/data/data/%s/files/d4_peta%d.bin",pkg,k+1);
    return jalur;
}
static bool simpanRute(){
    FILE* f=fopen(berkasRute(slotPeta),"wb"); if(!f)return false;
    const int kepala[2]={0x44345231,nRekam};
    bool ok=fwrite(kepala,sizeof(int),2,f)==2&&fwrite(rekam,sizeof(rekam[0]),nRekam,f)==size_t(nRekam);
    return fclose(f)==0&&ok;
}
// Jumlah titik di slot k; kalau muat=true, titiknya dibaca ke editor.
static int bacaSlot(int k,bool muat){
    FILE* f=fopen(berkasRute(k),"rb"); if(!f)return 0;
    int kepala[2]={0,0},n=0;
    if(fread(kepala,sizeof(int),2,f)==2&&kepala[0]==0x44345231&&kepala[1]>0&&kepala[1]<=MAKS_REKAM)n=kepala[1];
    if(muat&&n&&fread(rekam,sizeof(rekam[0]),n,f)!=size_t(n))n=0;
    fclose(f); return n;
}
static void pinTitik(int k){
    const int b=int(call<ADD_BLIP_FOR_COORD>(bits(rekam[k].x),bits(rekam[k].y),bits(rekam[k].z)));
    if(b){call<SET_BLIP_SPRITE>(b,162);call<SET_BLIP_COLOUR>(b,5);
          call<SHOW_NUMBER_ON_BLIP>(b,k+1);beriNama(b,"Titik Balapan");}
    blipTitik[k]=b;
}
// Game memotong/menghapus garis GPS saat dilewati, jadi digambar ulang tiap detik.
// Setelah balapan berakhir garis dihapus; muncul lagi saat balapan berikutnya.
static void rawatGaris(uint32_t now){
    static uint32_t lalu=0; static bool tampil=true,tadiBalap=false; static int nLama=0;
    const bool balap=fase==HITUNG||fase==BALAPAN;
    if(merekam||nRekam!=nLama||balap)tampil=true;
    else if(tadiBalap){tampil=false;hapusGaris();}
    tadiBalap=balap;nLama=nRekam;
    if(tampil)susunJalur(now);
    if(tampil&&now-lalu>=1000){lalu=now;gambarRute();}
}
// Waypoint ungu di peta asli diubah jadi pin kuning.
static void tambahTitik(uint32_t now){
    if(nRekam>=MAKS_REKAM){info("Titik sudah penuh",now);return;}
    const int w=int(call<GET_FIRST_BLIP_INFO_ID>(8));
    if(!w||!ya(call<DOES_BLIP_EXIST>(w))){info("Pasang waypoint dulu di peta, lalu tekan B",now);return;}
    call<GET_BLIP_INFO_ID_COORD>(w);const V3 c=hasil();
    V3 v={c.x,c.y,nRekam?rekam[nRekam-1].z:posisi(ped()).z},q;float arah;
    if(titikJalan(v,q,arah)&&(q.x-v.x)*(q.x-v.x)+(q.y-v.y)*(q.y-v.y)<80.0f*80.0f)v=q;
    call<SET_WAYPOINT_OFF>();
    rekam[nRekam]={v.x,v.y,v.z};pinTitik(nRekam);++nRekam;
    gambarRute();
}
static bool tekan(int c){return ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,c));}
// Buka: tahan D-pad atas. Peta asli tetap bisa dibuka. B pin, X hapus, tahan A selesai.
static bool ditahan=false;
static void matikanPonsel(){for(int g=0;g<3;++g){call<DISABLE_CONTROL_ACTION>(g,27,1);call<DISABLE_CONTROL_ACTION>(g,172,1);}}
static void rekamRute(uint32_t now){
    static uint32_t tahanSejak=0,tahanA=0,selesaiSampai=0;
    if(now<selesaiSampai)tulis("DONE",0.46f,0.3f,1.6f,255,220,0);
    const int p=ped(); if(!p||fase!=SANTAI||adegan||ditahan){tahanSejak=0;return;}
    if(!merekam){
        const int e=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):p;
        if(real(uint32_t(call<GET_ENTITY_SPEED>(e)))>2.0f){tahanSejak=0;return;} // harus diam
        if(tahapDerek){tahanSejak=0;return;}
        matikanPonsel();
        if(!ya(call<IS_DISABLED_CONTROL_PRESSED>(0,27))){tahanSejak=0;return;} // tahan D-pad atas
        call<DESTROY_MOBILE_PHONE>();
        if(!tahanSejak)tahanSejak=now;
        if(now-tahanSejak<1500)return;
        tahanSejak=tahanA=0; // titik lama tetap ada, bisa dilanjutkan
        merekam=pilihSlot=true;ruteAktif=0;selesaiSampai=0;
        for(int k=0;k<SLOT;++k)isiSlot[k]=bacaSlot(k,false);
        return;
    }
    matikanPonsel(); call<DESTROY_MOBILE_PHONE>(); // selama edit map ponsel ditutup
    if(pilihSlot){
        const int T[4]={27,19,47,51}; for(int c:T)call<DISABLE_CONTROL_ACTION>(0,c,1);
        if(tekan(27))slotPeta=(slotPeta+SLOT-1)%SLOT;
        if(tekan(19))slotPeta=(slotPeta+1)%SLOT;
        tulis("PETA SAYA",0.35f,0.16f,0.48f,255,220,0);
        tulis("Atas/bawah: pilih. Kanan: buka. Kiri: batal",0.30f,0.21f,0.34f,255,255,255);
        for(int k=0;k<SLOT;++k){
            static char b[SLOT][48];
            if(isiSlot[k])sambung(sambungAngka(sambung(sambungAngka(sambung(b[k],"Peta "),k+1),"  ("),isiSlot[k])," titik)");
            else sambung(sambungAngka(sambung(b[k],"Peta "),k+1),"  (kosong)");
            tulis(b[k],0.35f,0.27f+k*0.045f,0.4f,255,k==slotPeta?220:255,k==slotPeta?0:255);
        }
        tulis(">",0.32f,0.27f+slotPeta*0.045f,0.4f,255,220,0);
        if(tekan(47)){merekam=pilihSlot=false;gambarRute();return;}
        if(!tekan(51))return;
        pilihSlot=false;
        for(int k=0;k<nRekam;++k)hapusBlip(blipTitik[k]);
        nRekam=bacaSlot(slotPeta,true);
        for(int k=0;k<nRekam;++k)pinTitik(k);
        gambarRute();
        return;
    }
    for(int c=201;c<=203;++c)call<DISABLE_CONTROL_ACTION>(0,c,1);
    static char t[64];
    sambungAngka(sambung(t,"BUAT RUTE. Titik: "),nRekam);
    tulis(t,0.35f,0.07f,0.45f,255,220,0);
    tulis("Buka peta, pasang waypoint. B: pin. X: hapus (tahan: semua). Tahan A: simpan ke slot ini",0.22f,0.11f,0.35f,255,255,255);
    if(tekan(202))tambahTitik(now);
    if(nRekam&&tekan(203)){hapusBlip(blipTitik[--nRekam]);gambarRute();}
    static uint32_t tahanX=0; // tahan X 2 detik: hapus semua
    if(ya(call<IS_DISABLED_CONTROL_PRESSED>(0,203))){
        if(!tahanX)tahanX=now;
        if(nRekam&&now-tahanX>=2000){for(int k=0;k<nRekam;++k)hapusBlip(blipTitik[k]);nRekam=0;gambarRute();}
    }else tahanX=0;
    // A ditahan, supaya tekan A di peta tidak ikut menutup editor.
    if(!ya(call<IS_DISABLED_CONTROL_PRESSED>(0,201))){tahanA=0;return;}
    if(!tahanA)tahanA=now;
    if(now-tahanA<1000)return;
    merekam=false;
    if(nRekam<3){
        for(int k=0;k<nRekam;++k)hapusBlip(blipTitik[k]);
        nRekam=0;info("Minimal 3 titik, tidak disimpan",now);
    }else if(simpanRute()){selesaiSampai=now+3000;info("Peta tersimpan",now);}
    else info("Gagal menyimpan peta",now);
    gambarRute();
    if(ada(bandar)){call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&bandar));bandar=0;}
    hapusBlip(tanda);
}
static void tick(uint32_t now){
    kontrol(now); // tiap frame
    lindungiPemain();
    rekamRute(now);
    if(fase==BALAPAN&&!berhenti)tapakkanBlokade(now);
    tesApi(now);
    if(fase!=SANTAI&&fase!=PILIH_RUTE&&!adegan)daftarNama(now);
    if(fase==HITUNG||fase==BALAPAN)hitungMundur(now);
    if(fase==HITUNG||fase==BALAPAN){
        call<SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME>(bits(0.1f));
        call<SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME>(bits(0.1f));
    }
    if(fase==BALAPAN){cekDuri(now);efekBalap(now);efekKhusus(now);}
    if(fase==SANTAI){juaraTick();sitaTick();lelangTick(now);}
    gambarKabar(now);
    if(now<pesanSampai)tulis(pesan,0.3f,0.22f,0.5f,255,220,0);
    static uint32_t cekTitik=0;
    if(fase==BALAPAN&&now-cekTitik>=200){cekTitik=now;for(int i=0;i<BALAP;++i)if(balapHidup(i))cekCheckpoint(i,now);}
    static uint32_t cekKejar=0;
    if(fase==BALAPAN&&polisiJalan&&!berhenti&&now-cekKejar>=250){cekKejar=now;kejar(now);}
    if(now-cek<1000)return;
    cek=now;
    const int p=ped(); if(!p)return;
    ambilStart();
    rawatTanda();
    if(ada(mobilJuara)&&jarak2(posisi(p),posisi(mobilJuara))<100.0f*100.0f)call<FREEZE_ENTITY_POSITION>(mobilJuara,0);
    rawatBandar(posisi(p));
    if(fase==BALAPAN)balapan(now);
}

static bool sibuk(){
    if(merekam||fase!=SANTAI||adegan||tahapDerek)return true;
    const int p=ped(); if(!p)return false;
    const V3 v=posisi(p);
    if(ada(bandar)&&jarak2(v,posisi(bandar))<8.0f*8.0f)return true;
    const float dx=v.x-LELANG[0],dy=v.y-LELANG[1];
    return nPenawar&&dx*dx+dy*dy<25.0f*25.0f;
}

} // namespace bal

namespace bsn {

struct Spot{float x,y,z;};
static const Spot SPBU[]={
 {49.4f,2778.8f,58.0f},{263.9f,2606.5f,45.0f},{1039.9f,2671.1f,39.5f},{1207.3f,2660.2f,37.8f},
 {2539.7f,2594.2f,37.9f},{2679.9f,3263.9f,55.2f},{2005.1f,3773.9f,32.4f},{1687.2f,4929.4f,42.1f},
 {1701.3f,6416.0f,32.8f},{179.9f,6602.8f,31.9f},{-94.5f,6419.6f,31.5f},{-2555.0f,2334.4f,33.1f},
 {-1800.4f,803.7f,138.7f},{-1437.6f,-276.7f,46.2f},{-2096.2f,-320.3f,13.2f},{-724.6f,-935.2f,19.2f},
 {-526.0f,-1211.0f,18.2f},{-70.2f,-1761.8f,29.5f},{265.6f,-1261.3f,29.3f},{819.7f,-1029.0f,26.4f},
 {1209.0f,-1402.6f,35.2f},{1181.4f,-330.8f,69.3f},{620.8f,269.1f,103.1f},{2581.3f,362.0f,108.5f},
 {176.6f,-1562.0f,29.3f},{-319.3f,-1471.7f,30.5f},{1784.3f,3330.6f,41.3f}};

// Bensin per mobil (selama game berjalan saja, belum disimpan).
struct Rec{int car;float fuel;};
static Rec rec[32]; static int nextRec=0;
static bool isi=false,blipDibuat=false;
static uint32_t lalu=0;

// EMP Launcher: kena 2x, tangki bocor.
static const uint32_t EMP=0xDB26713Au;
struct Kena{int car;int kali;bool ditandai;};
static Kena kena[16]; static int nextKena=0;
static int bidik=0;

static uint64_t str(const char* s){return uint64_t(uintptr_t(s));}
static float& tangki(int car){
    for(auto& r:rec) if(r.car==car) return r.fuel;
    Rec& r=rec[nextRec++%32]; r={car,60.0f}; return r.fuel;
}
static bool dekatSpbu(int car){
    if(!api->result)return false;
    call<GET_ENTITY_COORDS>(car,1);
    float x=real(uint32_t(api->result[0])),y=real(uint32_t(api->result[1])),z=real(uint32_t(api->result[2]));
    for(const Spot& s:SPBU){
        float dx=x-s.x,dy=y-s.y,dz=z-s.z;
        if(dx*dx+dy*dy<144.0f && dz>-6 && dz<6)return true;
    }
    return false;
}
static void teks(const char* s,float x,float y){
    call<SET_TEXT_FONT>(0); call<SET_TEXT_SCALE>(bits(0),bits(.28f));
    call<SET_TEXT_COLOUR>(255,255,255,255);
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(str("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(str(s));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x),bits(y));
}
static void kotak(float x,float y,float w,float h,int r,int g,int b){
    call<DRAW_RECT>(bits(x),bits(y),bits(w),bits(h),r,g,b,220,0);
}
static Kena* cari(int car){
    for(auto& k:kena) if(k.car==car) return &k;
    return nullptr;
}
static void bocor(int p,float dt){
    int pl=int(call<PLAYER_ID>());
    if(uint32_t(call<GET_SELECTED_PED_WEAPON>(p))==EMP){
        static int sasaran=0; sasaran=0;
        if(call<GET_ENTITY_PLAYER_IS_FREE_AIMING_AT>(pl,uint64_t(uintptr_t(&sasaran)))&0xff){
            if(call<IS_ENTITY_A_PED>(sasaran)&0xff)sasaran=int(call<GET_VEHICLE_PED_IS_IN>(sasaran,0));
            if(sasaran&&(call<IS_ENTITY_A_VEHICLE>(sasaran)&0xff))bidik=sasaran;
        }
        static bool tadi=false;
        bool tembak=call<IS_PED_SHOOTING>(p)&0xff;
        if(tembak&&!tadi&&bidik){
            Kena* k=cari(bidik);
            if(!k){k=&kena[nextKena++%16];*k={bidik,0};}
            k->kali++;
        }
        tadi=tembak;
    }else bidik=0;

    for(auto& k:kena){
        if(!k.car||k.kali<2)continue;
        if(!(call<DOES_ENTITY_EXIST>(k.car)&0xff)){k={0,0};continue;}
        float& f=tangki(k.car);
        // Tangki bocor ditandai di game (800). Kalau bengkel mengembalikan ke 1000, sudah ditambal.
        if(!k.ditandai){call<SET_VEHICLE_PETROL_TANK_HEALTH>(k.car,bits(800.0f));k.ditandai=true;}
        else if(real(uint32_t(call<GET_VEHICLE_PETROL_TANK_HEALTH>(k.car)))>=999.0f){
            if(f<15)f=15; // bensin cadangan untuk ke SPBU
            call<SET_VEHICLE_UNDRIVEABLE>(k.car,0);
            call<SET_VEHICLE_ENGINE_ON>(k.car,1,1,0);
            k={0,0};continue;
        }
        f-=3.0f*dt; // penuh habis kira-kira 33 detik
        if(f<=0){
            f=0;
            call<SET_VEHICLE_ENGINE_ON>(k.car,0,1,1);
            call<SET_VEHICLE_UNDRIVEABLE>(k.car,1);
        }
    }
}
// Petugas berjaga di SPBU, mendatangi mobil saat diisi.
static int mobilIsi=0,petugas=0,pos=-1,fase=0; // fase: 0 jaga, 1 jalan, 2 menuang
static float rumahX,rumahY,rumahZ,tujuanX,tujuanY,tujuanZ; static uint32_t mulaiJalan=0;
static void koordinat(int e,float& x,float& y,float& z){
    call<GET_ENTITY_COORDS>(e,1);
    x=real(uint32_t(api->result[0]));y=real(uint32_t(api->result[1]));z=real(uint32_t(api->result[2]));
}
static void jalan(float x,float y,float z,float arah){
    call<TASK_GO_STRAIGHT_TO_COORD>(petugas,bits(x),bits(y),bits(z),bits(1.0f),-1,bits(arah),bits(.2f));
}
static void hapusPetugas(){
    if(petugas&&(call<DOES_ENTITY_EXIST>(petugas)&0xff))call<DELETE_PED>(uint64_t(uintptr_t(&petugas)));
    petugas=0;pos=-1;fase=0;
}
static void jaga(int p){
    const uint32_t model=0x040EABE3u;
    float x,y,z; koordinat(p,x,y,z);
    int dekat=-1,n=0;
    for(const Spot& s:SPBU){float dx=x-s.x,dy=y-s.y; if(dx*dx+dy*dy<4900.0f){dekat=n;break;} ++n;}
    if(petugas&&(dekat!=pos||!(call<DOES_ENTITY_EXIST>(petugas)&0xff)||(call<IS_ENTITY_DEAD>(petugas,0)&0xff))){
        if(dekat!=pos)hapusPetugas(); else return; // mati: biarkan sampai kita pergi
    }
    if(petugas||dekat<0)return;
    call<REQUEST_MODEL>(model); call<REQUEST_ANIM_DICT>(str("weapon@w_sp_jerrycan"));
    if(!(call<HAS_MODEL_LOADED>(model)&0xff))return;
    const Spot& s=SPBU[dekat];
    rumahX=s.x+3.0f; rumahY=s.y+3.0f;
    static float tanah=0; tanah=0;
    if(!(call<GET_GROUND_Z_FOR_3D_COORD>(bits(rumahX),bits(rumahY),bits(s.z+2.0f),uint64_t(uintptr_t(&tanah)),0,0)&0xff))return;
    rumahZ=tanah;
    petugas=int(call<CREATE_PED>(4,model,bits(rumahX),bits(rumahY),bits(rumahZ),bits(0),0,0));
    if(!petugas)return;
    pos=dekat;fase=0;
    call<SET_MODEL_AS_NO_LONGER_NEEDED>(model);
    call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(petugas,1);
}
static bool hidupPetugas(){
    return petugas&&(call<DOES_ENTITY_EXIST>(petugas)&0xff)&&!(call<IS_ENTITY_DEAD>(petugas,0)&0xff);
}
static void pulang(){
    if(fase&&hidupPetugas()){
        call<CLEAR_PED_TASKS>(petugas);
        call<REMOVE_ALL_PED_WEAPONS>(petugas,1);
        jalan(rumahX,rumahY,rumahZ,0);
    }
    fase=0;
}
// true kalau petugas sudah sampai dan sedang menuang.
static bool layani(int car,uint32_t now){
    if(!hidupPetugas())return false;
    float arah=real(uint32_t(call<GET_ENTITY_HEADING>(car)))-90.0f;
    if(fase==0){
        call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(car,bits(-1.6f),bits(-1.4f),bits(0));
        tujuanX=real(uint32_t(api->result[0]));tujuanY=real(uint32_t(api->result[1]));tujuanZ=real(uint32_t(api->result[2]));
        jalan(tujuanX,tujuanY,tujuanZ,arah);
        fase=1;mulaiJalan=now;
    }
    if(fase==1){
        float x,y,z; koordinat(petugas,x,y,z);
        float dx=x-tujuanX,dy=y-tujuanY;
        bool sampai=dx*dx+dy*dy<0.8f;
        if(!sampai&&now-mulaiJalan<10000)return false;
        if(!(call<HAS_ANIM_DICT_LOADED>(str("weapon@w_sp_jerrycan"))&0xff)){call<REQUEST_ANIM_DICT>(str("weapon@w_sp_jerrycan"));return false;}
        if(!sampai)call<SET_ENTITY_COORDS>(petugas,bits(tujuanX),bits(tujuanY),bits(tujuanZ-1.0f),0,0,0,0); // tersangkut
        call<SET_ENTITY_HEADING>(petugas,bits(arah));
        call<GIVE_WEAPON_TO_PED>(petugas,0x34A67B97u,100,0,1); // jeriken
        call<TASK_PLAY_ANIM>(petugas,str("weapon@w_sp_jerrycan"),str("fire"),bits(8),bits(-8),-1,1,bits(0),0,0,0);
        fase=2;
    }
    return true;
}
// Uang tokoh utama; 0 kalau modelnya bukan Michael/Franklin/Trevor.
static uint32_t statUang(int p){
    uint32_t m=uint32_t(call<GET_ENTITY_MODEL>(p));
    if(m==0x0D7114C9u)return 0x0324C31Du;
    if(m==0x9B22DBAFu)return 0x44BD6982u;
    if(m==0x9B810FA2u)return 0x8D75047Du;
    return 0;
}
static bool init(){return (engine==1611||engine==1730);}
static void tick(uint32_t now){
    float dt=lalu?(now-lalu)/1000.0f:0; lalu=now;
    if(dt>0.25f)dt=0.25f;
    if(!blipDibuat){
        for(const Spot& s:SPBU){
            int b=int(call<ADD_BLIP_FOR_COORD>(bits(s.x),bits(s.y),bits(s.z)));
            if(b){call<SET_BLIP_SPRITE>(b,361);call<SET_BLIP_AS_SHORT_RANGE>(b,1);}
        }
        blipDibuat=true;
    }
    if(!isi)pulang();
    int p=ped(); if(!p){isi=false;return;}
    jaga(p);
    bocor(p,dt);
    int car=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
    if(!car||int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=p){isi=false;return;}
    int kelas=int(call<GET_VEHICLE_CLASS>(car));
    if(kelas==13||kelas==14||kelas==15||kelas==16||kelas==21){isi=false;return;}

    // RB (rem tangan / frontend RB) = mulai/berhenti isi.
    if(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,76)&0xff || call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,206)&0xff)isi=!isi;

    float& f=tangki(car);
    float laju=real(uint32_t(call<GET_ENTITY_SPEED>(car)));
    bool hidup=call<GET_IS_VEHICLE_ENGINE_RUNNING>(car)&0xff;
    bool spbu=dekatSpbu(car);
    static int biaya=0; static bool kurang=false; static uint32_t pop=0;
    if(isi&&spbu&&laju<1.0f){
        if(mobilIsi!=car){mobilIsi=car;biaya=0;}
        kurang=false;
        bool kosong=f<=0;
        float tambah=0;
        int sebelum=fase;
        if(layani(car,now)){
            tambah=8.0f*dt; if(f+tambah>100)tambah=100-f;
            uint32_t st=statUang(p);
            // $10 tiap satu kotak (1 liter) menyala.
            const int lama=int(f*9.0f/100.0f+0.999f),baru=int((f+tambah)*9.0f/100.0f+0.999f);
            if(st&&baru>lama){
                const int harga=10*(baru-lama);
                static int uang=0; uang=0;
                call<STAT_GET_INT>(st,uint64_t(uintptr_t(&uang)),-1);
                if(uang<harga){tambah=0;isi=false;kurang=true;}
                else{call<STAT_SET_INT>(st,uang-harga,1);biaya+=harga;pop=now;}
            }
            (void)sebelum;
        }
        if(tambah>0)if(Kena* k=cari(car)){*k={0,0};call<SET_VEHICLE_UNDRIVEABLE>(car,0);}
        f+=tambah; if(f>=100){f=100;isi=false;}
        if(kosong&&f>0)call<SET_VEHICLE_ENGINE_ON>(car,1,1,0);
    }else{
        isi=false; mobilIsi=0;
        if(!spbu)kurang=false;
        // Penuh habis kira-kira 5 menit ngebut, 15 menit diam.
        if(hidup)f-=(0.11f+0.008f*laju)*dt;
    }
    if(f<=0){f=0;call<SET_VEHICLE_ENGINE_ON>(car,0,1,1);}

    // Ikon pompa bensin (dari kotak putih).
    kotak(.6045f,.771f,.0070f,.030f,255,255,255);
    kotak(.6045f,.764f,.0048f,.008f,30,30,30);
    kotak(.6045f,.787f,.0100f,.003f,255,255,255);
    kotak(.6100f,.773f,.0018f,.018f,255,255,255);
    // Bar 9 segmen beranimasi.
    static int carLama=0; static float tampil=0;
    if(car!=carLama){carLama=car;tampil=0;} // naik mobil: bar terisi dari kosong
    float maju=dt*5.0f; if(maju>1)maju=1;
    tampil+=(f-tampil)*maju;
    Kena* kb=cari(car);
    bool lagiBocor=kb&&kb->kali>=2&&!isi&&f>0;
    int nyala=int(tampil*9.0f/100.0f+0.999f);
    bool kedip=(now/300)%2;
    for(int i=0;i<9;++i){
        float x=.6647f+i*.0091f;
        int cr=235,cg=235,cb=235;
        if(f<20){cr=220;cg=50;cb=50; if(kedip){cr=110;cg=30;cb=30;}}
        if(isi&&i==int((now/90)%9)){cr=60;cg=220;cb=90;}             // hijau jalan ke kanan
        else if(lagiBocor&&i==8-int((now/70)%9)){cr=255;cg=140;cb=0;} // oranye jalan ke kiri
        else if(i>=nyala){cr=70;cg=70;cb=70;}
        kotak(x,.7705f,.0077f,.0143f,cr,cg,cb);
    }
    teks("BENSIN",.621f,.758f);
    Kena* k=cari(car);
    if(k&&k->kali>=2&&!isi){if((now/300)%2)teks("Tangki bocor!",.621f,.807f);}
    else if(isi){if(fase==2){static char t[40]; snprintf(t,sizeof t,"Mengisi... -$%d",biaya); teks(t,.621f,.807f);}else teks("Menunggu petugas...",.621f,.807f);}
    else if(kurang&&spbu)teks("Uang tidak cukup!",.621f,.807f);
    // Animasi uang berkurang: angka naik dari samping bar (-$10, -$20, ...).
    if(pop&&now-pop<1200){
        static char u[16]; snprintf(u,sizeof u,"-$%d",biaya);
        const float naik=(now-pop<500?(now-pop)/500.0f:1.0f)*.035f;
        call<SET_TEXT_FONT>(4); call<SET_TEXT_SCALE>(bits(0.0f),bits(.55f)); call<SET_TEXT_COLOUR>(255,60,60,255);
        call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(str("STRING"));
        call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(str(u));
        call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(.76f),bits(.765f-naik),0);
    }
    else if(spbu)teks("SPBU: berhenti lalu tekan RB",.621f,.807f);
    else if(f<=0)teks("Bensin habis!",.621f,.807f);
    else if(f<15)teks("Bensin hampir habis",.621f,.807f);
}


} // namespace bsn

namespace lyn {
// LayananD4 - panggil derek NPC (Slamtruck) untuk antar mobil mogok ke pin peta.

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){uint8_t c=*s; if(c>='A'&&c<='Z')c+=32; h+=c;h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static constexpr uint32_t TRUK=joaat("slamtruck"),SOPIR=joaat("s_m_m_trucker_01");
static int harga=200; static float pinX=0,pinY=0; // biaya $200 + $1 per 2 meter
enum {SIAGA,PILIH,DATANG,MUAT,ANTAR};
static uint32_t diam=0,ulang=0;
static int fase=SIAGA,mobil=0,truk=0,sopir=0; static bool diMobil=false;
static float tx=0,ty=0,tz=0; static uint32_t lalu=0,mulai=0,tahanAtas=0,tahanBawah=0,pesanSampai=0;
static const char* pesan="";

static uint64_t ptr(const void* p){return uint64_t(uintptr_t(p));}
static bool ya(uint64_t v){return (v&0xff)!=0;}
static bool ada(int e){return e&&ya(call<DOES_ENTITY_EXIST>(e));}
struct V3{float x,y,z;};
static V3 hasil(){return {real(uint32_t(api->result[0])),real(uint32_t(api->result[1])),real(uint32_t(api->result[2]))};}
static V3 posisi(int e){call<GET_ENTITY_COORDS>(e,1);return hasil();}
static V3 offset(int e,float x,float y,float z){call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(e,bits(x),bits(y),bits(z));return hasil();}
static float jarak2(const V3& a,float x,float y){float dx=a.x-x,dy=a.y-y;return dx*dx+dy*dy;}
static void teks(const char* s,float y){
    call<SET_TEXT_FONT>(0); call<SET_TEXT_SCALE>(bits(0),bits(.36f)); call<SET_TEXT_COLOUR>(255,255,255,255);
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(.30f),bits(y),0);
}
static void kabari(const char* s,uint32_t now){pesan=s;pesanSampai=now+4000;}
static void matikan(int c){call<DISABLE_CONTROL_ACTION>(0,c,1);}
static bool baru(int c){return ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,c));}
static bool tekan(int c){return ya(call<IS_DISABLED_CONTROL_PRESSED>(0,c));}

static bool titikJalan(float x,float y,float z,V3& pos,float& arah){
    static uint64_t p[3]; static float h; p[0]=p[1]=p[2]=0; h=0;
    if(!ya(call<GET_CLOSEST_VEHICLE_NODE_WITH_HEADING>(bits(x),bits(y),bits(z),ptr(p),ptr(&h),1,bits(3.0f),0)))return false;
    pos={real(uint32_t(p[0])),real(uint32_t(p[1])),real(uint32_t(p[2]))}; arah=h; return true;
}
static uint32_t statUang(int p){
    const uint32_t m=uint32_t(call<GET_ENTITY_MODEL>(p));
    if(m==joaat("player_zero"))return joaat("SP0_TOTAL_CASH");
    if(m==joaat("player_one"))return joaat("SP1_TOTAL_CASH");
    if(m==joaat("player_two"))return joaat("SP2_TOTAL_CASH");
    return 0;
}
static int uang(uint32_t st){static int u;u=0;call<STAT_GET_INT>(st,ptr(&u),-1);return u;}

// Lepas semua: mobil diturunkan di belakang truk, truk pergi sendiri.
static void selesai(int p,bool bayar,uint32_t now,const char* alasan){
    if(ada(truk))call<FREEZE_ENTITY_POSITION>(truk,0);
    if(ada(mobil))call<SET_VEHICLE_HANDBRAKE>(mobil,0);
    if(ada(mobil)&&ada(truk)&&fase==ANTAR){
        call<DETACH_ENTITY>(mobil,1,1);
        const V3 v=offset(truk,0,-9.0f,0.5f);
        call<SET_ENTITY_COORDS>(mobil,bits(v.x),bits(v.y),bits(v.z),0,0,0,0);
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil,bits(5.0f));
    }
    if(!diMobil&&ada(truk)&&int(call<GET_VEHICLE_PED_IS_IN>(p,0))==truk)call<TASK_LEAVE_VEHICLE>(p,truk,0);
    if(bayar){const uint32_t st=statUang(p);if(st){int s=uang(st)-harga;call<STAT_SET_INT>(st,s>0?s:0,1);}}
    if(bayar&&ada(mobil)){ // antar sampai titik pin, bukan cuma pinggir jalan
        static float tanah=0; tanah=0;
        call<REQUEST_COLLISION_AT_COORD>(bits(pinX),bits(pinY),bits(tz));
        float z=tz+1.0f;
        if(ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(pinX),bits(pinY),bits(1000.0f),ptr(&tanah),0,0)))z=tanah+0.8f;
        call<SET_ENTITY_COORDS>(mobil,bits(pinX),bits(pinY),bits(z),0,0,0,0);
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil,bits(5.0f));
        if(!diMobil)call<SET_ENTITY_COORDS>(p,bits(pinX+3.0f),bits(pinY),bits(z),0,0,0,0);
    }
    if(ada(sopir)){
        if(ada(truk))call<TASK_VEHICLE_DRIVE_WANDER>(sopir,truk,bits(15.0f),786603);
        call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir));
    }
    if(ada(truk))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&truk));
    if(bal::dibawa>=0){
        const int i=bal::dibawa;
        if(bayar){bal::bangkaiBebas[i]=mobil;bal::lelang[i]=0;bal::stok[i]=0;}
        else bal::diam[i]=true; // batal: balik ke rongsokan
        bal::dibawa=-1;
    }
    sopir=truk=mobil=0;fase=SIAGA;kabari(alasan,now);
}

static void antar(){
    call<SET_DRIVER_ABILITY>(sopir,bits(1.0f));
    call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir,truk,bits(tx),bits(ty),bits(tz),bits(18.0f),786603,bits(15.0f));
}
static bool panggil(){
    call<REQUEST_MODEL>(TRUK);call<REQUEST_MODEL>(SOPIR);
    if(!ya(call<HAS_MODEL_LOADED>(TRUK))||!ya(call<HAS_MODEL_LOADED>(SOPIR)))return false;
    const V3 d=offset(mobil,0,-45.0f,0);V3 pos;float arah;
    if(!titikJalan(d.x,d.y,d.z,pos,arah))return false;
    truk=int(call<CREATE_VEHICLE>(TRUK,bits(pos.x),bits(pos.y),bits(pos.z+0.5f),bits(arah),0,0));
    if(!truk)return false;
    sopir=int(call<CREATE_PED_INSIDE_VEHICLE>(truk,4,SOPIR,-1,0,0));
    if(!sopir)return false;
    call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(sopir,1);
    const V3 m=posisi(mobil);
    call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir,truk,bits(m.x),bits(m.y),bits(m.z),bits(10.0f),786603,bits(9.0f));
    call<SET_MODEL_AS_NO_LONGER_NEEDED>(TRUK);call<SET_MODEL_AS_NO_LONGER_NEEDED>(SOPIR);
    return true;
}

static bool init(){return engine==1611||engine==1730;}
static void tick(uint32_t now){
    uint32_t dt=lalu?now-lalu:0;lalu=now;if(dt>250)dt=250;
    const int p=ped();if(!p)return;
    if(now<pesanSampai)teks(pesan,.20f);

    if(fase==SIAGA){
        if(d4blok){tahanAtas=0;return;}
        int rk=-1; // bangkai di samping / di bawah kaki
        if(!ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))){
            const V3 q=posisi(p);
            for(int i=0;i<bal::BALAP;++i){
                if(bal::stok[i]!=2||!ada(bal::lelang[i]))continue;
                const V3 m=posisi(bal::lelang[i]);
                if(jarak2(q,m.x,m.y)<16.0f&&q.z-m.z>-1.5f&&q.z-m.z<4.0f){rk=i;break;}
            }
        }
        if(rk>=0){
            if(!ya(call<IS_WAYPOINT_ACTIVE>())){tahanAtas=0;teks("Pasang waypoint dulu untuk angkut bangkai",.24f);return;}
            teks("Tahan A: angkut bangkai",.24f);
            tahanAtas=(tekan(201)||tekan(191))?tahanAtas+dt:0;
            if(tahanAtas<1500)return;
            tahanAtas=0;
            call<GET_BLIP_INFO_ID_COORD>(int(call<GET_FIRST_BLIP_INFO_ID>(8)));const V3 t=hasil();
            tx=pinX=t.x;ty=pinY=t.y;tz=t.z;
            const V3 m=posisi(bal::lelang[rk]);
            harga=200+int(__builtin_sqrtf(jarak2(m,pinX,pinY))/2.0f);
            const uint32_t st=statUang(p);
            if(st&&uang(st)<harga){kabari("Uang tidak cukup untuk jarak ini",now);return;}
            mobil=bal::lelang[rk];bal::dibawa=rk;bal::diam[rk]=false;
            call<FREEZE_ENTITY_POSITION>(mobil,0);
            fase=PILIH;mulai=now;
            return;
        }
        int c=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
        if(!c)c=int(call<GET_VEHICLE_PED_IS_IN>(p,1)); // mobil terakhir
        if(!ada(c)){tahanAtas=0;return;}
        const V3 a=posisi(p),b=posisi(c);
        if(jarak2(a,b.x,b.y)>64.0f||real(uint32_t(call<GET_ENTITY_SPEED>(p)))>1.0f){tahanAtas=0;return;}
        if(!ya(call<IS_WAYPOINT_ACTIVE>())){tahanAtas=0;return;}
        teks("Tahan A: panggil layanan antar",.24f);
        tahanAtas=(tekan(201)||tekan(191))?tahanAtas+dt:0;
        if(tahanAtas<1500)return;
        tahanAtas=0;
        const int blip=int(call<GET_FIRST_BLIP_INFO_ID>(8));
        call<GET_BLIP_INFO_ID_COORD>(blip);const V3 w=hasil();
        tx=pinX=w.x;ty=pinY=w.y;tz=w.z;
        harga=200+int(__builtin_sqrtf(jarak2(b,pinX,pinY))/2.0f);
        const uint32_t st=statUang(p);
        if(st&&uang(st)<harga){kabari("Uang tidak cukup untuk jarak ini",now);return;}
        mobil=c;fase=PILIH;mulai=now;
        return;
    }
    if(!ada(mobil)||(fase!=PILIH&&fase!=DATANG&&(!ada(truk)||!ada(sopir)))){selesai(p,false,now,"Derek dibatalkan");return;}

    if(fase==PILIH){
        matikan(74);matikan(85);matikan(19);
        teks("Kiri: naik di truk   Kanan: tetap di mobil",.24f);
        static char t[24]; snprintf(t,sizeof t,"Biaya $%d",harga); teks(t,.28f);
        if(baru(189)){diMobil=false;fase=DATANG;mulai=now;kabari("Menghubungi layanan derek...",now);}
        else if(baru(190)){diMobil=bal::dibawa<0;fase=DATANG;mulai=now;kabari("Menghubungi layanan derek...",now);}
        else if(now-mulai>15000)selesai(p,false,now,"Panggilan ditutup");
        return;
    }
    if(fase==DATANG){
        teks("Menunggu derek...",.24f);
        if(!truk){ if(!panggil()&&now-mulai>8000)selesai(p,false,now,"Derek tidak bisa dipanggil di sini"); return; }
        if(!ada(truk)||!ada(sopir)){selesai(p,false,now,"Derek dibatalkan");return;}
        const V3 m=posisi(mobil),t=posisi(truk);
        if(jarak2(t,m.x,m.y)>15.0f*15.0f&&now-mulai<40000)return;
        // Taruh sedikit di atas bak, biarkan roda menapak sendiri, baru dikunci.
        call<SET_VEHICLE_FORWARD_SPEED>(truk,bits(0));
        call<FREEZE_ENTITY_POSITION>(truk,1);
        const V3 atas=offset(truk,0,-2.8f,2.0f);
        call<GET_ENTITY_ROTATION>(truk,2);const V3 rot=hasil();
        call<SET_ENTITY_COORDS_NO_OFFSET>(mobil,bits(atas.x),bits(atas.y),bits(atas.z),0,0,0);
        call<SET_ENTITY_ROTATION>(mobil,bits(rot.x+8.0f),bits(rot.y),bits(rot.z),2,1);
        call<SET_VEHICLE_HANDBRAKE>(mobil,1);
        call<ACTIVATE_PHYSICS>(mobil);
        call<SET_PED_INTO_VEHICLE>(p,diMobil?mobil:truk,diMobil?-1:0);
        fase=MUAT;mulai=now;
        return;
    }
    if(fase==MUAT){
        teks("Menaikkan mobil...",.24f);
        call<ACTIVATE_PHYSICS>(mobil);
        if(now-mulai<2500)return;
        const V3 m=posisi(mobil);
        call<GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS>(truk,bits(m.x),bits(m.y),bits(m.z));V3 o=hasil();
        call<GET_ENTITY_ROTATION>(mobil,2);const V3 rm=hasil();
        call<GET_ENTITY_ROTATION>(truk,2);const V3 rt=hasil();
        float px=rm.x-rt.x,py=rm.y-rt.y;
        // Kalau mobilnya jatuh dari bak, pakai posisi cadangan.
        if(o.x<-1.0f||o.x>1.0f||o.y<-6.0f||o.y>0.0f||o.z<0.3f||o.z>2.5f){o={0,-2.8f,0.75f};px=8.0f;py=0;}
        call<SET_VEHICLE_HANDBRAKE>(mobil,0);
        call<ATTACH_ENTITY_TO_ENTITY>(mobil,truk,0,bits(o.x),bits(o.y),bits(o.z),bits(px),bits(py),bits(0),0,0,0,0,2,1);
        call<FREEZE_ENTITY_POSITION>(truk,0);
        // Tujuan dipindah ke jalan terdekat dari pin, supaya bisa dicapai truk.
        V3 jalan;float arah; if(titikJalan(tx,ty,tz,jalan,arah)){tx=jalan.x;ty=jalan.y;tz=jalan.z;}
        antar();
        fase=ANTAR;mulai=now;tahanBawah=0;diam=0;ulang=0;
        return;
    }
    // ANTAR
    matikan(19);
    teks("Diantar ke tujuan. Tahan D-pad bawah: lewati",.24f);
    tahanBawah=tekan(19)?tahanBawah+dt:0;
    // Sopir berhenti di jalan: suruh jalan lagi; kalau tetap macet, langsung dipindah ke tujuan.
    if(real(uint32_t(call<GET_ENTITY_SPEED>(truk)))<1.0f)diam+=dt; else diam=0;
    if(diam>6000){diam=0; if(++ulang>=3)tahanBawah=2000; else antar();}
    if(tahanBawah>1500){
        call<SET_ENTITY_COORDS>(truk,bits(tx),bits(ty),bits(tz),0,0,0,0);
        tahanBawah=0;
    }
    if(jarak2(posisi(truk),tx,ty)<30.0f*30.0f||jarak2(posisi(truk),pinX,pinY)<30.0f*30.0f){
        call<SET_VEHICLE_FORWARD_SPEED>(truk,bits(0));
        selesai(p,true,now,"Sudah sampai di titik tujuan");
    }
}


} // namespace lyn

namespace rpr {
// RepairD4 - servis kendaraan di bengkel pedesaan GTA 5 Android.
// D4 Plugin V2 | RC132 | ARM64 | engine 1.73 (1730). Enhanced RepairD4.

// ================================================================ Lokasi bengkel
// Daftar bengkel RepairD4. Ubah koordinat di sini, atau tanpa build ulang lewat RepairD4.ini (opsional).
// PENTING: koordinat ini belum diverifikasi di dalam game (cek: menu tertutup, tekan PILIH).

struct Bengkel { float x, y, z; const char* nama; };

static const int JUMLAH_BENGKEL = 14;
static Bengkel BENGKEL[JUMLAH_BENGKEL] = {
    { 1767.0f, 3325.0f, 41.4f, "Bengkel Sandy Airfield"   }, //  1 Sandy Shores (Flywheels)
    { 1698.0f, 4792.7f, 41.9f, "Bengkel Grapeseed"        }, //  2 Grapeseed
    {  -26.9f, 6396.1f, 31.5f, "Bengkel Paleto Bay"       }, //  3 Paleto Bay
    { 1224.0f, 2727.0f, 38.0f, "Bengkel Harmony"          }, //  4 Harmony (area Larry's RV)
    { 2340.9f, 3052.2f, 48.2f, "Bengkel Grand Senora"     }, //  5 Grand Senora (scrapyard)
    { -567.0f, 5253.0f, 70.5f, "Bengkel Kaki Chiliad"     }, //  6 Mount Chiliad (sawmill)
    {  905.5f, 3643.4f, 32.7f, "Bengkel Joshua Road"      }, //  7 Blaine County
    { 2135.0f, 4790.0f, 41.0f, "Bengkel Desa McKenzie"    }, //  8 Pedesaan (hanggar)
    { 2672.0f, 3280.0f, 55.2f, "Bengkel Tepi Senora Fwy"  }, //  9 Pinggir jalan
    {   66.0f, 3711.0f, 39.7f, "Bengkel Terpencil Alamo"  }, // 10 Terpencil (Stab City)
    // Dalam kota Los Santos (belum diverifikasi di game).
    { -1417.0f, -446.0f, 35.9f, "Bengkel Del Perro"        }, // 11
    {  -205.0f,-1310.0f, 31.3f, "Bengkel Strawberry"       }, // 12
    {   -42.0f,-1680.0f, 29.4f, "Bengkel Davis"            }, // 13
    {   485.0f,-1315.0f, 29.2f, "Bengkel La Mesa"          }, // 14
};

// ================================================================ Pengaturan
namespace cfg {
constexpr float RADIUS      = 12.0f;   // jarak mendatar dari titik bengkel (meter)
constexpr float TINGGI      = 10.0f;   // toleransi beda ketinggian
constexpr float DEKAT_MOBIL = 6.0f;    // pemain di luar mobil: jarak maksimum
constexpr float DIAM        = 0.5f;    // kecepatan yang dianggap berhenti (m/s)
constexpr uint32_t LAMA_SERVIS = 3000; // cadangan ms; durasi per jenis ada di bawah
constexpr uint32_t JEDA_CEK    = 200;  // ms, cek posisi saat menu tertutup
constexpr int BLIP_SPRITE = 402;       // radar_repair (kunci inggris)
constexpr int BLIP_WARNA  = 17;        // oranye
constexpr float BLIP_SKALA = 1.4f;
// ID tombol: "RD" + nomor. ID D4 berlaku per plugin, ini sekadar pembeda.
constexpr uint32_t BTN_SERVIS = 0x52440001u, BTN_PILIH = 0x52440002u, BTN_TUTUP = 0x52440003u;
}

// ================================================================ Utilitas
static uint64_t ptr(const char* s) { return uint64_t(uintptr_t(s)); }
static bool ya(uint64_t v) { return (v & 0xff) != 0; }
static float hasilFloat(uint64_t v) { return real(uint32_t(v)); }

struct Vec { float x, y, z; };
static Vec posisi(int entity) {
    call<GET_ENTITY_COORDS>(entity, 1);
    return { hasilFloat(api->result[0]), hasilFloat(api->result[1]), hasilFloat(api->result[2]) };
}

static void notif(const char* s) {
    call<BEGIN_TEXT_COMMAND_THEFEED_POST>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s));
    call<END_TEXT_COMMAND_THEFEED_POST_TICKER>(0, 1);
}

static void teks(const char* s, float x, float y) {
    call<SET_TEXT_FONT>(0);
    call<SET_TEXT_SCALE>(bits(0.0f), bits(0.30f));
    call<SET_TEXT_COLOUR>(255, 255, 255, 255);
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x), bits(y));
}

static void kotak(float x, float y, float w, float h, int r, int g, int b, int a) {
    call<DRAW_RECT>(bits(x), bits(y), bits(w), bits(h), r, g, b, a, 0);
}

// ================================================================ Koordinat opsional
// RepairD4.ini, satu baris per bengkel:  nomor x y z     (# = komentar)
static void bacaIni() {
    if (!api->directory || !api->directory[0]) return;
    char path[512];
    int n = snprintf(path, sizeof path, "%s/RepairD4.ini", api->directory);
    if (n <= 0 || n >= int(sizeof path)) return;
    FILE* f = fopen(path, "r");
    if (!f) return;
    char baris[128];
    for (int i = 0; i < 200 && fgets(baris, sizeof baris, f); ++i) {
        int no; float x, y, z;
        if (sscanf(baris, "%d %f %f %f", &no, &x, &y, &z) != 4) continue;
        if (no < 1 || no > JUMLAH_BENGKEL) continue;
        // Perbandingan ini juga menolak NaN.
        if (!(x > -10000 && x < 10000 && y > -10000 && y < 10000 && z > -500 && z < 2000)) continue;
        BENGKEL[no - 1].x = x; BENGKEL[no - 1].y = y; BENGKEL[no - 1].z = z;
    }
    fclose(f);
}

// ================================================================ Ikon peta
static int blip[JUMLAH_BENGKEL];
static uint32_t cekBlip = 0;
static bool blipPernah = false;

static void rawatBlip(uint32_t now) {
    if (blipPernah && now - cekBlip < 5000) return;
    blipPernah = true; cekBlip = now;
    for (int i = 0; i < JUMLAH_BENGKEL; ++i) {
        if (blip[i] && ya(call<DOES_BLIP_EXIST>(blip[i]))) continue;
        const Bengkel& s = BENGKEL[i];
        int b = int(call<ADD_BLIP_FOR_COORD>(bits(s.x), bits(s.y), bits(s.z)));
        blip[i] = b;
        if (!b) continue;
        call<SET_BLIP_SPRITE>(b, cfg::BLIP_SPRITE);
        call<SET_BLIP_COLOUR>(b, cfg::BLIP_WARNA);
        call<SET_BLIP_SCALE>(b, bits(cfg::BLIP_SKALA));
        call<SET_BLIP_AS_SHORT_RANGE>(b, 1); // tetap tampak di peta besar, tidak menumpuk di tepi radar
        call<BEGIN_TEXT_COMMAND_SET_BLIP_NAME>(ptr("STRING"));
        call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s.nama));
        call<END_TEXT_COMMAND_SET_BLIP_NAME>(b);
    }
}

// ================================================================ Deteksi kendaraan
enum Status { JAUH, TANPA_MOBIL, BUKAN_SOPIR, KELAS_LAIN, BERGERAK, SIAP };
struct Konteks { Status status; int car; int bengkel; };

static int bengkelDekat(const Vec& v) {
    for (int i = 0; i < JUMLAH_BENGKEL; ++i) {
        float dx = v.x - BENGKEL[i].x, dy = v.y - BENGKEL[i].y, dz = v.z - BENGKEL[i].z;
        if (dx * dx + dy * dy <= cfg::RADIUS * cfg::RADIUS && dz > -cfg::TINGGI && dz < cfg::TINGGI) return i;
    }
    return -1;
}

static Konteks periksa(int p) {
    int car = int(call<GET_VEHICLE_PED_IS_IN>(p, 0));
    const bool diDalam = car != 0;
    if (!diDalam) car = int(call<GET_VEHICLE_PED_IS_IN>(p, 1)); // kendaraan terakhir

    if (car && !ya(call<DOES_ENTITY_EXIST>(car))) car = 0;
    if (car && ya(call<IS_ENTITY_DEAD>(car, 0))) car = 0;

    const Vec pp = posisi(p);
    if (car && !diDalam) {
        const Vec c = posisi(car);
        float dx = c.x - pp.x, dy = c.y - pp.y, dz = c.z - pp.z;
        if (dx * dx + dy * dy + dz * dz > cfg::DEKAT_MOBIL * cfg::DEKAT_MOBIL) car = 0;
    }
    if (!car) {
        int b = bengkelDekat(pp);
        return { b < 0 ? JAUH : TANPA_MOBIL, 0, b };
    }
    const int b = bengkelDekat(posisi(car));
    if (b < 0) return { JAUH, car, -1 };

    const int sopir = int(call<GET_PED_IN_VEHICLE_SEAT>(car, -1, 0));
    if (diDalam ? sopir != p : (sopir != 0 && sopir != p)) return { BUKAN_SOPIR, car, b };

    const int kelas = int(call<GET_VEHICLE_CLASS>(car));
    // sepeda, perahu, helikopter, pesawat, kereta
    if (kelas == 13 || kelas == 14 || kelas == 15 || kelas == 16 || kelas == 21) return { KELAS_LAIN, car, b };
    if (hasilFloat(call<GET_ENTITY_SPEED>(car)) > cfg::DIAM) return { BERGERAK, car, b };
    return { SIAP, car, b };
}

static const char* pesanStatus(Status s) {
    switch (s) {
        case JAUH:        return "Dekati bengkel (ikon kunci inggris) dulu";
        case TANPA_MOBIL: return "Bawa kendaraanmu ke bengkel";
        case BUKAN_SOPIR: return "Kursi pengemudi harus kamu atau kosong";
        case KELAS_LAIN:  return "Kendaraan ini tidak bisa diservis";
        case BERGERAK:    return "Hentikan kendaraan dulu";
        default:          return "D-pad kanan: servis";
    }
}

// ================================================================ Perbaikan
enum Jenis { MESIN, BODI, BAN, LENGKAP, TANGKI, JUMLAH_JENIS };
static const char* const NAMA_JENIS[JUMLAH_JENIS] = {
    "Mesin  $5", "Bodi  $5", "Ban  $5", "Lengkap  $50", "Tambal tangki  $5" };

// Durasi berbeda agar servis terasa lebih masuk akal.
static const uint32_t DURASI_SERVIS[JUMLAH_JENIS] = {
    3500, 4500, 2500, 6000, 4000
};

static const int RODA[] = { 0, 1, 2, 3, 4, 5, 45, 47 };
static const int JUMLAH_RODA = sizeof(RODA) / sizeof(RODA[0]);

static void perbaikiMesin(int car) {
    call<SET_VEHICLE_ENGINE_HEALTH>(car, bits(1000.0f));
    call<SET_VEHICLE_PETROL_TANK_HEALTH>(car, bits(1000.0f));
    call<SET_VEHICLE_UNDRIVEABLE>(car, 0);
}

static void perbaikiBan(int car) {
    for (int r : RODA) call<SET_VEHICLE_TYRE_FIXED>(car, r);
}

// SET_VEHICLE_FIXED memperbaiki semuanya, jadi kondisi mesin dan ban disimpan lalu dikembalikan.
static void perbaikiBodi(int car) {
    const float mesin  = hasilFloat(call<GET_VEHICLE_ENGINE_HEALTH>(car));
    const float tangki = hasilFloat(call<GET_VEHICLE_PETROL_TANK_HEALTH>(car));
    int ban[JUMLAH_RODA]; // 0 utuh, 1 pecah, 2 tinggal pelek
    for (int i = 0; i < JUMLAH_RODA; ++i) {
        ban[i] = 0;
        if (ya(call<IS_VEHICLE_TYRE_BURST>(car, RODA[i], 1))) ban[i] = 2;
        else if (ya(call<IS_VEHICLE_TYRE_BURST>(car, RODA[i], 0))) ban[i] = 1;
    }
    call<SET_VEHICLE_FIXED>(car);
    call<SET_VEHICLE_DEFORMATION_FIXED>(car);
    call<SET_VEHICLE_ENGINE_HEALTH>(car, bits(mesin));
    call<SET_VEHICLE_PETROL_TANK_HEALTH>(car, bits(tangki));
    for (int i = 0; i < JUMLAH_RODA; ++i)
        if (ban[i]) call<SET_VEHICLE_TYRE_BURST>(car, RODA[i], ban[i] == 2 ? 1 : 0, bits(1000.0f));
}

static void perbaiki(int car, Jenis j) {
    switch (j) {
        case MESIN: perbaikiMesin(car); break;
        case BODI:  perbaikiBodi(car); break;
        case BAN:   perbaikiBan(car); break;
        case TANGKI:
            call<SET_VEHICLE_PETROL_TANK_HEALTH>(car, bits(1000.0f));
            call<SET_VEHICLE_UNDRIVEABLE>(car, 0);
            break;
        default:
            call<SET_VEHICLE_FIXED>(car);
            call<SET_VEHICLE_DEFORMATION_FIXED>(car);
            perbaikiMesin(car);
            perbaikiBan(car);
            break;
    }
}

// ================================================================ Oli dan HUD kondisi
// Oli hanya simulasi plugin (GTA 5 tidak punya oli), belum disimpan setelah game ditutup.
struct Oli { int car; float isi; };
static Oli oli[32]; static int oliBerikut = 0;
static float& oliMobil(int car) {
    for (auto& o : oli) if (o.car == car) return o.isi;
    Oli& o = oli[oliBerikut++ % 32]; o = { car, 80.0f }; return o.isi;
}

static void barKondisi(const char* nama, float persen, float y) {
    teks(nama, 0.150f, y - 0.018f);
    int nyala = int(persen / 10.0f + 0.999f);
    for (int i = 0; i < 10; ++i) {
        const float x = 0.1975f + 0.0068f * i;
        if (i >= nyala)       kotak(x, y, 0.0054f, 0.016f, 75, 75, 75, 220);
        else if (persen < 25) kotak(x, y, 0.0054f, 0.016f, 220, 50, 50, 255);
        else                  kotak(x, y, 0.0054f, 0.016f, 245, 245, 245, 255);
    }
}

static float batas(float v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }

// Tampil di bawah peta saat pemain menyetir.
static void hudKondisi(int p, uint32_t dt) {
    const int car = int(call<GET_VEHICLE_PED_IS_IN>(p, 0));
    if (!car || int(call<GET_PED_IN_VEHICLE_SEAT>(car, -1, 0)) != p) return;
    const int kelas = int(call<GET_VEHICLE_CLASS>(car));
    if (kelas == 13 || kelas == 14 || kelas == 15 || kelas == 16 || kelas == 21) return;

    const float detik = dt / 1000.0f;
    float& o = oliMobil(car);
    float mesin = hasilFloat(call<GET_VEHICLE_ENGINE_HEALTH>(car));
    if (ya(call<GET_IS_VEHICLE_ENGINE_RUNNING>(car))) {
        o = batas(o - (0.02f + 0.002f * hasilFloat(call<GET_ENTITY_SPEED>(car))) * detik);
        // Oli habis: mesin aus pelan-pelan, tapi tidak sampai hancur.
        if (o <= 0 && mesin > 300.0f) {
            mesin -= 5.0f * detik;
            call<SET_VEHICLE_ENGINE_HEALTH>(car, bits(mesin));
        }
    }
    const float pm = batas(mesin / 10.0f);
    const float pb = batas(hasilFloat(call<GET_VEHICLE_BODY_HEALTH>(car)) / 10.0f);
    barKondisi("MESIN", pm, 0.250f);
    barKondisi("OLI",   o,  0.282f);
    barKondisi("BODI",  pb, 0.314f);
    if (pm < 40)      teks("Mesin rusak! Ke bengkel", 0.150f, 0.330f);
    else if (o < 20)  teks("Oli menipis! Ke bengkel", 0.150f, 0.330f);
    else if (pb < 60) teks("Bodi rusak", 0.150f, 0.330f);
}

// ================================================================ Proses servis
struct Servis { bool jalan; bool mesinTadiHidup; int car; Jenis jenis; uint32_t berlalu; };
static Servis servis = {};
static bool menu = false;
static int pilihan = 0;

static uint32_t durasiAktif() {
    const int i = int(servis.jenis);
    return (i >= 0 && i < JUMLAH_JENIS) ? DURASI_SERVIS[i] : cfg::LAMA_SERVIS;
}

// ---- Montir: berjaga di bengkel, mendatangi mobil saat servis.
static int montir = 0, montirDi = -1, montirFase = 0; // 0 jaga, 1 jalan, 2 kerja
static Vec rumah, tujuan; static uint32_t mulaiJalan = 0;
static bool montirHidup() {
    return montir && ya(call<DOES_ENTITY_EXIST>(montir)) && !ya(call<IS_ENTITY_DEAD>(montir, 0));
}
static void suruhJalan(const Vec& v) {
    call<TASK_GO_STRAIGHT_TO_COORD>(montir, bits(v.x), bits(v.y), bits(v.z), bits(1.0f), -1, bits(0.0f), bits(0.2f));
}
static void jagaMontir(int p) {
    const uint32_t model = 0xF06B849Du;
    const Vec v = posisi(p);
    int dekat = -1;
    for (int i = 0; i < JUMLAH_BENGKEL; ++i) {
        float dx = v.x - BENGKEL[i].x, dy = v.y - BENGKEL[i].y;
        if (dx * dx + dy * dy < 70.0f * 70.0f) { dekat = i; break; }
    }
    if (montir && dekat != montirDi) {
        if (ya(call<DOES_ENTITY_EXIST>(montir))) call<DELETE_PED>(uint64_t(uintptr_t(&montir)));
        montir = 0; montirDi = -1; montirFase = 0;
    }
    if (montir || dekat < 0) return;
    call<REQUEST_MODEL>(model);
    if (!ya(call<HAS_MODEL_LOADED>(model))) return;
    const Bengkel& b = BENGKEL[dekat];
    static float tanah = 0; tanah = 0;
    if (!ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(b.x + 3.0f), bits(b.y + 3.0f), bits(b.z + 2.0f),
                                            uint64_t(uintptr_t(&tanah)), 0, 0))) return;
    rumah = { b.x + 3.0f, b.y + 3.0f, tanah };
    montir = int(call<CREATE_PED>(4, model, bits(rumah.x), bits(rumah.y), bits(rumah.z), bits(0.0f), 0, 0));
    if (!montir) return;
    montirDi = dekat; montirFase = 0;
    call<SET_MODEL_AS_NO_LONGER_NEEDED>(model);
    call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(montir, 1);
}
static void montirPulang() {
    if (montirFase && montirHidup()) { call<CLEAR_PED_TASKS>(montir); suruhJalan(rumah); }
    montirFase = 0;
}
// true kalau servis boleh berjalan (montir sudah bekerja, atau tidak ada montir).
static bool montirKerja(int car, uint32_t now) {
    if (!montirHidup()) return true;
    call<REQUEST_ANIM_DICT>(ptr("mini@repair"));
    if (montirFase == 0) { // datangi bagian depan mobil
        call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(car, bits(0.0f), bits(2.6f), bits(0.0f));
        tujuan = { hasilFloat(api->result[0]), hasilFloat(api->result[1]), hasilFloat(api->result[2]) };
        suruhJalan(tujuan); montirFase = 1; mulaiJalan = now;
    }
    if (montirFase == 1) {
        const Vec m = posisi(montir);
        const float dx = m.x - tujuan.x, dy = m.y - tujuan.y;
        const bool sampai = dx * dx + dy * dy < 0.8f;
        if (!sampai && now - mulaiJalan < 10000) return false;
        if (!sampai) call<SET_ENTITY_COORDS>(montir, bits(tujuan.x), bits(tujuan.y), bits(tujuan.z - 1.0f), 0, 0, 0, 0);
        call<SET_ENTITY_HEADING>(montir, bits(hasilFloat(call<GET_ENTITY_HEADING>(car)) + 180.0f));
        if (!ya(call<HAS_ANIM_DICT_LOADED>(ptr("mini@repair")))) return false;
        // Berdiri membungkuk di depan kap, tidak berbaring.
        call<TASK_PLAY_ANIM>(montir, ptr("mini@repair"), ptr("fixing_a_player"), bits(8.0f), bits(-8.0f), -1, 1, bits(0.0f), 0, 0, 0);
        montirFase = 2;
    }
    return true;
}

// Kap mesin (pintu 4) dibuka selama servis; pemain di luar mobil beraksi sebagai montir.
static void mulaiAnimasi(int car) {
    call<SET_VEHICLE_DOOR_OPEN>(car, 4, 0, 0);
}

static void stopAnimasi(int car) {
    if (ya(call<DOES_ENTITY_EXIST>(car))) call<SET_VEHICLE_DOOR_SHUT>(car, 4, 0);
    montirPulang();
}

// Lepas kunci mesin; hidupkan lagi hanya jika tadi hidup.
static void lepasMesin() {
    if (ya(call<DOES_ENTITY_EXIST>(servis.car)))
        call<SET_VEHICLE_ENGINE_ON>(servis.car, servis.mesinTadiHidup ? 1 : 0, 1, 0);
}

static void batalServis() {
    if (!servis.jalan) return;
    stopAnimasi(servis.car);
    lepasMesin();
    servis.jalan = false;
}

static int biayaServis(Jenis j) { return j == LENGKAP ? 50 : 5; }
// Uang tokoh utama; 0 kalau bukan Michael/Franklin/Trevor (servis gratis).
static uint32_t statUang() {
    const uint32_t m = uint32_t(call<GET_ENTITY_MODEL>(ped()));
    if (m == 0x0D7114C9u) return 0x0324C31Du;
    if (m == 0x9B22DBAFu) return 0x44BD6982u;
    if (m == 0x9B810FA2u) return 0x8D75047Du;
    return 0;
}
static int uangSekarang(uint32_t st) {
    static int u = 0; u = 0;
    call<STAT_GET_INT>(st, uint64_t(uintptr_t(&u)), -1);
    return u;
}
static void mulaiServis(int car, Jenis j) {
    const uint32_t st = statUang();
    if (st && uangSekarang(st) < biayaServis(j)) { notif("~r~Uang tidak cukup"); return; }
    if (!car || !ya(call<DOES_ENTITY_EXIST>(car))) {
        notif("~r~Kendaraan tidak ditemukan");
        return;
    }
    servis = { true, ya(call<GET_IS_VEHICLE_ENGINE_RUNNING>(car)), car, j, 0 };
    call<SET_VEHICLE_ENGINE_ON>(car, 0, 1, 1); // matikan, cegah menyala sendiri
    mulaiAnimasi(car);
    notif("~y~Servis dimulai. Jangan pindahkan kendaraan.");
}

static void selesaiServis() {
    if (!ya(call<DOES_ENTITY_EXIST>(servis.car))) {
        stopAnimasi(servis.car);
        servis.jalan = false;
        menu = false;
        notif("~r~Servis gagal: kendaraan tidak ditemukan");
        return;
    }
    const uint32_t st = statUang(); // dibayar setelah selesai
    if (st) {
        const int sisa = uangSekarang(st) - biayaServis(servis.jenis);
        call<STAT_SET_INT>(st, sisa > 0 ? sisa : 0, 1);
    }
    perbaiki(servis.car, servis.jenis);
    if (servis.jenis == MESIN || servis.jenis == LENGKAP) oliMobil(servis.car) = 100.0f; // ganti oli
    stopAnimasi(servis.car);
    lepasMesin();
    servis.jalan = false;
    menu = false;
    switch (servis.jenis) {
        case MESIN: notif("~g~Mesin kendaraan sudah diperbaiki"); break;
        case BODI:  notif("~g~Bodi kendaraan sudah diperbaiki"); break;
        case BAN:   notif("~g~Ban kendaraan sudah diperbaiki"); break;
        case TANGKI: notif("~g~Tangki sudah ditambal. Isi bensin di SPBU"); break;
        default:    notif("~g~Kendaraan sudah diperbaiki sepenuhnya"); break;
    }
}

// ================================================================ Tombol D-pad
enum { TAP_SERVIS = 1, TAP_PILIH = 2, TAP_TUTUP = 4 };

// Hanya dipanggil saat di bengkel: fungsi asli D-pad dimatikan supaya tidak bentrok.
static int bacaTap() {
    static const int ASLI[] = { 19, 20, 27, 47, 48, 74, 85, 172, 173, 174, 175, 187, 189, 190 };
    for (int c : ASLI) call<DISABLE_CONTROL_ACTION>(0, c, 1);
    int tap = 0;
    if (ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0, 190))) tap |= TAP_SERVIS; // kanan
    if (ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0, 187))) tap |= TAP_PILIH;  // bawah
    if (ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0, 189))) tap |= TAP_TUTUP;  // kiri
    return tap;
}

// ================================================================ Tampilan
static void gambarMenu(const Konteks& k) {
    kotak(0.50f, 0.33f, 0.30f, 0.36f, 0, 0, 0, 175);
    teks(k.bengkel >= 0 ? BENGKEL[k.bengkel].nama : "Bengkel", 0.36f, 0.160f);
    for (int i = 0; i < JUMLAH_JENIS; ++i) {
        const float y = 0.210f + 0.040f * i;
        if (i == pilihan) kotak(0.50f, y + 0.012f, 0.28f, 0.036f, 230, 120, 20, 220);
        teks(NAMA_JENIS[i], 0.37f, y);
    }
    if (servis.jalan) {
        const uint32_t total = durasiAktif();
        const float rasio = total ? (servis.berlalu >= total ? 1.0f :
                            float(servis.berlalu) / float(total)) : 1.0f;
        const float isi = 0.28f * rasio;
        char info[64];
        snprintf(info, sizeof info, "Memperbaiki... %d%%", int(rasio * 100.0f));
        teks(info, 0.37f, 0.405f);
        kotak(0.50f, 0.450f, 0.28f, 0.014f, 65, 65, 65, 230);
        if (isi > 0.0f)
            kotak(0.36f + isi * 0.5f, 0.450f, isi, 0.014f, 230, 120, 20, 255);
        teks("Jangan keluar atau gerakkan kendaraan", 0.36f, 0.475f);
    } else {
        teks("Bawah: ganti  Kanan: kerjakan", 0.36f, 0.420f);
        teks("Kiri: tutup", 0.36f, 0.450f);
    }
}

// ================================================================ Siklus plugin
static Konteks konteks = { JAUH, 0, -1 };
static uint32_t waktuLalu = 0, cekLalu = 0;

static void tutupMenu() { batalServis(); menu = false; }

static bool init() {
    if ((engine != 1611 && engine != 1730) || !api->result) return false;
    bacaIni();
    return true;
}

static void tick(uint32_t now) {
    uint32_t dt = waktuLalu ? now - waktuLalu : 0;
    waktuLalu = now;
    if (dt > 100) dt = 100; // jeda panjang (pause/loading) tidak menyelesaikan servis

    if (ya(call<IS_PAUSE_MENU_ACTIVE>())) return;
    rawatBlip(now);

    const int p = ped();
    if (!p || ya(call<IS_ENTITY_DEAD>(p, 0))) { tutupMenu(); konteks = { JAUH, 0, -1 }; return; }

    if (menu || now - cekLalu >= cfg::JEDA_CEK) { konteks = periksa(p); cekLalu = now; }
    const Konteks& k = konteks;
    jagaMontir(p);
    const int tap = (!d4blok && (menu || k.bengkel >= 0)) ? bacaTap() : 0;

    if (tap & TAP_TUTUP) {
        tutupMenu();
    } else if (menu) {
        if (k.status != SIAP || (servis.jalan && k.car != servis.car)) {
            notif(servis.jalan ? "~r~Servis dibatalkan" : pesanStatus(k.status));
            tutupMenu();
        } else if (!servis.jalan) {
            if (tap & TAP_PILIH) pilihan = (pilihan + 1) % JUMLAH_JENIS;
            else if (tap & TAP_SERVIS) mulaiServis(k.car, Jenis(pilihan));
        }
    } else if (tap & TAP_SERVIS) {
        if (k.status == SIAP) { menu = true; pilihan = 0; }
        else notif(pesanStatus(k.status));
    } else if (tap & TAP_PILIH) {
        // Bantuan kalibrasi koordinat bengkel.
        const Vec v = posisi(p);
        char s[80];
        snprintf(s, sizeof s, "X %.1f  Y %.1f  Z %.1f", double(v.x), double(v.y), double(v.z));
        notif(s);
    }

    if (servis.jalan && montirKerja(servis.car, now)) {
        const uint32_t total = durasiAktif();
        if (dt > total - (servis.berlalu < total ? servis.berlalu : total))
            servis.berlalu = total;
        else
            servis.berlalu += dt;
        if (servis.berlalu >= total) selesaiServis();
    }

    hudKondisi(p, dt);

    if (menu) gambarMenu(k);
    else if (k.bengkel >= 0) {
        teks(pesanStatus(k.status), 0.37f, 0.158f);
    }
}



} // namespace rpr

namespace khusus {
static const int N=5,BIAYA=15000;
static const float LOKASI[N][3]={
 {110.0f,6626.0f,31.8f},{1175.0f,2640.0f,37.8f},{-339.0f,-136.0f,39.0f},{-1155.0f,-2007.0f,13.2f},{731.0f,-1088.0f,22.2f}};
static int blip[N]; static uint32_t cek=0;
static void tick(uint32_t now,bool boleh){
    if(!cek||now-cek>5000){
        cek=now;
        for(int k=0;k<N;++k){
            if(blip[k]&&bal::ya(call<DOES_BLIP_EXIST>(blip[k])))continue;
            blip[k]=int(call<ADD_BLIP_FOR_COORD>(bits(LOKASI[k][0]),bits(LOKASI[k][1]),bits(LOKASI[k][2])));
            if(!blip[k])continue;
            call<SET_BLIP_SPRITE>(blip[k],402);call<SET_BLIP_COLOUR>(blip[k],0);call<SET_BLIP_SCALE>(blip[k],bits(1.3f));
            call<SET_BLIP_AS_SHORT_RANGE>(blip[k],1);bal::beriNama(blip[k],"Bengkel Khusus Bangkai");
        }
    }
    const int p=ped(); if(!p||!boleh)return;
    const bal::V3 v=bal::posisi(p);
    for(int k=0;k<N;++k){
        const float dx=v.x-LOKASI[k][0],dy=v.y-LOKASI[k][1];
        if(dx*dx+dy*dy>20.0f*20.0f)continue;
        for(int i=0;i<bal::BALAP;++i){
            if(!bal::ada(bal::bangkaiBebas[i]))continue;
            const bal::V3 m=bal::posisi(bal::bangkaiBebas[i]);
            const float ax=m.x-LOKASI[k][0],ay=m.y-LOKASI[k][1];
            if(ax*ax+ay*ay>20.0f*20.0f)continue;
            const bool siap=bal::muat(bal::SUPER[i]);
            rpr::teks("D-pad kanan: bangun ulang bangkai ($15000)",0.35f,0.16f);
            call<DISABLE_CONTROL_ACTION>(0,190,1);
            if(!siap||!rpr::ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,190)))return;
            const uint32_t st=rpr::statUang();
            const int punya=st?rpr::uangSekarang(st):0;
            if(st&&punya<BIAYA){rpr::notif("~r~Uang tidak cukup");return;}
            const float arah=real(uint32_t(call<GET_ENTITY_HEADING>(bal::bangkaiBebas[i])));
            call<DELETE_ENTITY>(bal::ptr(&bal::bangkaiBebas[i]));bal::bangkaiBebas[i]=0;
            const int baru=bal::buatKendaraan(bal::SUPER[i],m,arah);
            if(!baru){rpr::notif("~r~Gagal, uang tidak dipotong");return;}
            bal::modif(baru,i);
            call<SET_VEHICLE_ON_GROUND_PROPERLY>(baru);
            bal::kebal(baru,0);
            call<SET_VEHICLE_DOORS_LOCKED>(baru,1);
            if(st)call<STAT_SET_INT>(st,punya-BIAYA,1);
            rpr::notif("~g~Bangkai sudah jadi mobil lagi");
            return;
        }
        return;
    }
}
} // namespace khusus

static bool d4init(){
    bool ok=bal::init(); ok=bsn::init()&&ok; ok=lyn::init()&&ok; ok=rpr::init()&&ok; return ok;
}
static void d4tick(uint32_t now){
    // Balap tidak membaca tombol editor saat menu bengkel atau derek sedang dipakai.
    const bool lain=rpr::menu||lyn::fase!=lyn::SIAGA;
    bal::ditahan=lain;
    bal::tick(now);
    const bool balap=bal::sibuk();
    bsn::tick(now);
    d4blok=balap||rpr::menu;
    lyn::tick(now);
    d4blok=balap||lyn::fase!=lyn::SIAGA;
    rpr::tick(now);
    khusus::tick(now,!balap&&lyn::fase==lyn::SIAGA&&!rpr::menu);
}
D4_PLUGIN_V2(d4init,d4tick,0,
    SET_DRAW_ORIGIN,CLEAR_DRAW_ORIGIN,DESTROY_MOBILE_PHONE,
    GET_POS_ALONG_GPS_TYPE_ROUTE,START_GPS_MULTI_ROUTE,ADD_POINT_TO_GPS_MULTI_ROUTE,SET_GPS_MULTI_ROUTE_RENDER,CLEAR_GPS_MULTI_ROUTE,HAS_COLLISION_LOADED_AROUND_ENTITY,
    GET_VEHICLE_LIVERY_COUNT,SET_VEHICLE_LIVERY,SET_TEXT_CENTRE,SET_TASK_VEHICLE_CHASE_IDEAL_PURSUIT_DISTANCE,DRAW_LINE,DRAW_LIGHT_WITH_RANGE,
    SET_VEHICLE_MOD_KIT,SET_VEHICLE_WHEEL_TYPE,GET_NUM_VEHICLE_MODS,SET_VEHICLE_MOD,TOGGLE_VEHICLE_MOD,SET_VEHICLE_COLOURS,
    SET_VEHICLE_NEON_ENABLED,SET_VEHICLE_NEON_COLOUR,SHOOT_SINGLE_BULLET_BETWEEN_COORDS,REQUEST_WEAPON_ASSET,HAS_WEAPON_ASSET_LOADED,SET_VEHICLE_UNDRIVEABLE,
    GET_ENTITY_COORDS,DOES_ENTITY_EXIST,IS_ENTITY_DEAD,REQUEST_MODEL,HAS_MODEL_LOADED,SET_ENTITY_INVINCIBLE,
    BEGIN_TEXT_COMMAND_SET_BLIP_NAME,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_SET_BLIP_NAME,DOES_BLIP_EXIST,REMOVE_BLIP,GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,
    GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,SET_BLIP_COLOUR,SET_TEXT_FONT,SET_TEXT_SCALE,
    SET_TEXT_COLOUR,SET_TEXT_OUTLINE,BEGIN_TEXT_COMMAND_DISPLAY_TEXT,END_TEXT_COMMAND_DISPLAY_TEXT,GET_ENTITY_MODEL,STAT_GET_INT,
    STAT_SET_INT,SET_ENTITY_COORDS,SET_PED_INTO_VEHICLE,IS_PED_IN_ANY_VEHICLE,GET_VEHICLE_PED_IS_IN,SET_PED_AS_NO_LONGER_NEEDED,
    SET_VEHICLE_AS_NO_LONGER_NEEDED,TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE,CREATE_PED_INSIDE_VEHICLE,SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,SET_DRIVER_ABILITY,SET_DRIVER_AGGRESSIVENESS,
    GIVE_WEAPON_TO_PED,SET_PED_ACCURACY,CREATE_VEHICLE,SET_ENTITY_AS_MISSION_ENTITY,SET_VEHICLE_ENGINE_ON,GET_ENTITY_HEADING,
    SET_VEHICLE_ON_GROUND_PROPERLY,FREEZE_ENTITY_POSITION,MODIFY_VEHICLE_TOP_SPEED,ADD_BLIP_FOR_ENTITY,SET_VEHICLE_SIREN,SET_HELI_BLADES_FULL_SPEED,
    SET_MODEL_AS_NO_LONGER_NEEDED,TASK_DRIVE_BY,CLEAR_PED_TASKS,TASK_VEHICLE_DRIVE_WANDER,TASK_HELI_CHASE,TASK_LEAVE_VEHICLE,
    CLEAR_PED_TASKS_IMMEDIATELY,TASK_HANDS_UP,TASK_AIM_GUN_AT_ENTITY,EXPLODE_VEHICLE,SET_VEHICLE_FORWARD_SPEED,SET_VEHICLE_HANDBRAKE,
    SET_ENTITY_ROTATION,TASK_VEHICLE_CHASE,SET_ENTITY_HEADING,SET_VEHICLE_ENGINE_HEALTH,START_ENTITY_FIRE,CREATE_PED,
    SET_VEHICLE_TYRES_CAN_BURST,SET_VEHICLE_EXTRA_COLOURS,SET_VEHICLE_WINDOW_TINT,DO_SCREEN_FADE_OUT,DO_SCREEN_FADE_IN,REQUEST_COLLISION_AT_COORD,
    TASK_SHOOT_AT_ENTITY,SET_ENTITY_HEALTH,DISABLE_CONTROL_ACTION,IS_DISABLED_CONTROL_JUST_PRESSED,TASK_START_SCENARIO_IN_PLACE,TASK_ENTER_VEHICLE,
    SET_PED_RANDOM_COMPONENT_VARIATION,SET_VEHICLE_DOORS_LOCKED,SET_VEHICLE_DAMAGE,DELETE_ENTITY,ATTACH_ENTITY_TO_ENTITY,DETACH_ENTITY,
    PLAY_PED_AMBIENT_SPEECH_NATIVE,GET_GROUND_Z_FOR_3D_COORD,SET_ENTITY_PROOFS,SET_VEHICLE_DOORS_SHUT,CREATE_OBJECT,PLACE_OBJECT_ON_GROUND_PROPERLY,
    SET_VEHICLE_TYRE_BURST,GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING,SET_ENTITY_MAX_SPEED,REQUEST_NAMED_PTFX_ASSET,HAS_NAMED_PTFX_ASSET_LOADED,GET_ENTITY_SPEED,
    USE_PARTICLE_FX_ASSET,SET_PARTICLE_FX_NON_LOOPED_COLOUR,START_PARTICLE_FX_NON_LOOPED_ON_ENTITY,IS_VEHICLE_DRIVEABLE,SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME,SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME,
    SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED,SET_VEHICLE_STRONG,SMASH_VEHICLE_WINDOW,SET_VEHICLE_DOOR_BROKEN,GET_ENTITY_SPEED_VECTOR,HAS_ENTITY_COLLIDED_WITH_ANYTHING,
    START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE,GET_SHAPE_TEST_RESULT,APPLY_FORCE_TO_ENTITY,IS_DISABLED_CONTROL_PRESSED,DRAW_POLY,TASK_VEHICLE_TEMP_ACTION,
    SET_DRIVE_TASK_CRUISE_SPEED,SET_ENTITY_NO_COLLISION_ENTITY,IS_POINT_ON_ROAD,GET_NTH_CLOSEST_VEHICLE_NODE_FAVOUR_DIRECTION,IS_ENTITY_ON_SCREEN,PLAYER_PED_ID,
    GET_FIRST_BLIP_INFO_ID,GET_BLIP_INFO_ID_COORD,GET_ENTITY_BONE_INDEX_BY_NAME,GET_WORLD_POSITION_OF_ENTITY_BONE,GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS,PLAYER_ID,
    SET_POLICE_IGNORE_PLAYER,SET_MAX_WANTED_LEVEL,CLEAR_PLAYER_WANTED_LEVEL,SET_WAYPOINT_OFF,SHOW_NUMBER_ON_BLIP,START_GPS_CUSTOM_ROUTE,
    ADD_POINT_TO_GPS_CUSTOM_ROUTE,SET_GPS_CUSTOM_ROUTE_RENDER,CLEAR_GPS_CUSTOM_ROUTE,SET_VEHICLE_PETROL_TANK_HEALTH,GET_VEHICLE_PETROL_TANK_HEALTH,TASK_GO_STRAIGHT_TO_COORD,
    REMOVE_ALL_PED_WEAPONS,REQUEST_ANIM_DICT,HAS_ANIM_DICT_LOADED,DELETE_PED,TASK_PLAY_ANIM,GET_SELECTED_PED_WEAPON,
    GET_ENTITY_PLAYER_IS_FREE_AIMING_AT,IS_ENTITY_A_PED,IS_ENTITY_A_VEHICLE,IS_PED_SHOOTING,GET_PED_IN_VEHICLE_SEAT,GET_VEHICLE_CLASS,
    GET_IS_VEHICLE_ENGINE_RUNNING,SET_BLIP_AS_SHORT_RANGE,DRAW_RECT,SET_ENTITY_COORDS_NO_OFFSET,GET_ENTITY_ROTATION,ACTIVATE_PHYSICS,
    GET_VEHICLE_ENGINE_HEALTH,IS_WAYPOINT_ACTIVE,SET_VEHICLE_FIXED,SET_VEHICLE_DEFORMATION_FIXED,SET_VEHICLE_TYRE_FIXED,IS_VEHICLE_TYRE_BURST,
    SET_BLIP_SCALE,BEGIN_TEXT_COMMAND_THEFEED_POST,END_TEXT_COMMAND_THEFEED_POST_TICKER,IS_PAUSE_MENU_ACTIVE,SET_VEHICLE_DOOR_OPEN,SET_VEHICLE_DOOR_SHUT,
    GET_VEHICLE_BODY_HEALTH)
