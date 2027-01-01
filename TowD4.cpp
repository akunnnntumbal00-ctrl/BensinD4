// TowingD4 - derek kendaraan, GTA 5 Android. D4 Plugin V2 | ARM64 | engine 1.61.1 / 1.73.
// Tombol NAIK / TURUN (tahan), KAIT, LEPAS. Bekerja saat menyetir truk derek.
#include "d4.hpp"
#include <stdio.h>
using namespace d4;

static constexpr uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) { h += uint8_t(*s); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11; h += h << 15;
    return h;
}
static constexpr uint32_t DEREK = joaat("towtruck"), DEREK2 = joaat("towtruck2");

static uint64_t ptr(const char* s) { return uint64_t(uintptr_t(s)); }
static bool ya(uint64_t v) { return (v & 0xff) != 0; }
static bool ada(int e) { return e && ya(call<DOES_ENTITY_EXIST>(e)); }

struct Vec { float x, y, z; };
static Vec hasilVec() {
    return { real(uint32_t(api->result[0])), real(uint32_t(api->result[1])), real(uint32_t(api->result[2])) };
}
static Vec offset(int e, float y) {
    call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(e, bits(0.0f), bits(y), bits(0.0f));
    return hasilVec();
}

static void notif(const char* s) {
    call<BEGIN_TEXT_COMMAND_THEFEED_POST>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s));
    call<END_TEXT_COMMAND_THEFEED_POST_TICKER>(0, 1);
}
static void teks(const char* s) {
    call<SET_TEXT_FONT>(0);
    call<SET_TEXT_SCALE>(bits(0.0f), bits(0.30f));
    call<SET_TEXT_COLOUR>(255, 255, 255, 255);
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(0.37f), bits(0.158f));
}

// Tombol putih digambar sendiri. Posisi sentuhan dibaca dari kursor game (PERCOBAAN).
static bool tahanNaik = false, tahanTurun = false;
static float jariX = 0.0f, jariY = 0.0f;
static float kontrol(int c) { return real(uint32_t(call<GET_DISABLED_CONTROL_NORMAL>(0, c))); }
static void kotak(float x, float y, float w, float h, int a) {
    call<DRAW_RECT>(bits(x), bits(y), bits(w), bits(h), 255, 255, 255, a, 0);
}

// NAIK/TURUN dibaca saat ditahan. Hasil: bit 1 = KAIT, bit 2 = LEPAS (saat jari diangkat).
static int bacaTombol() {
    static const char* const NAMA[4] = { "NAIK", "TURUN", "KAIT", "LEPAS" };
    static int lalu = -1;
    jariX = kontrol(239); jariY = kontrol(240);
    const bool sentuh = kontrol(237) > 0.5f || kontrol(24) > 0.5f;
    int kena = -1;
    for (int i = 0; i < 4; ++i) {
        const float x = 0.680f + 0.065f * i, y = 0.21f, w = 0.052f, h = 0.085f;
        if (sentuh && jariX > x - w / 2 && jariX < x + w / 2 && jariY > y - h / 2 && jariY < y + h / 2) kena = i;
        const int a = kena == i ? 255 : 190;
        kotak(x, y - h / 2, w, 0.008f, a);     // bingkai tebal, tengah tembus pandang
        kotak(x, y + h / 2, w, 0.008f, a);
        kotak(x - w / 2, y, 0.004f, h, a);
        kotak(x + w / 2, y, 0.004f, h, a);
        call<SET_TEXT_FONT>(0);
        call<SET_TEXT_SCALE>(bits(0.0f), bits(0.30f));
        call<SET_TEXT_COLOUR>(255, 255, 255, 255);
        call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
        call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(NAMA[i]));
        call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x - 0.018f), bits(y - 0.012f));
    }
    tahanNaik = kena == 0; tahanTurun = kena == 1;
    const int tap = (!sentuh && lalu >= 2) ? 1 << (lalu - 2) : 0;
    lalu = kena;
    return tap;
}

static int trukTerkait = 0, muatan = 0;

static bool trukDerek(int v) {
    return ya(call<IS_VEHICLE_MODEL>(v, DEREK)) || ya(call<IS_VEHICLE_MODEL>(v, DEREK2));
}

static int cariBelakang(int truk) {
    for (float jarak = 6.0f; jarak <= 12.0f; jarak += 2.0f) {
        const Vec v = offset(truk, -jarak);
        const int c = int(call<GET_CLOSEST_VEHICLE>(bits(v.x), bits(v.y), bits(v.z), bits(3.5f), 0, 70));
        if (!c || c == truk || !ada(c)) continue;
        const int k = int(call<GET_VEHICLE_CLASS>(c));
        if (k == 14 || k == 15 || k == 16 || k == 21) continue; // perahu, heli, pesawat, kereta
        if (int(call<GET_PED_IN_VEHICLE_SEAT>(c, -1, 0))) continue; // masih ada sopir
        return c;
    }
    return 0;
}

static void kaitLepas(int truk, bool lepas) {
    if (lepas) {
        if (!muatan) return;
        call<DETACH_VEHICLE_FROM_TOW_TRUCK>(trukTerkait, muatan);
        muatan = 0;
        notif("~y~Kendaraan dilepas");
        return;
    }
    if (muatan) return;
    if (real(uint32_t(call<GET_ENTITY_SPEED>(truk))) > 1.0f) { notif("~r~Hentikan truk dulu"); return; }
    const int c = cariBelakang(truk);
    if (!c) { notif("~r~Tidak ada kendaraan kosong di belakang"); return; }
    call<ATTACH_VEHICLE_TO_TOW_TRUCK>(truk, c, 0, bits(0.0f), bits(0.0f), bits(0.0f));
    if (ya(call<IS_VEHICLE_ATTACHED_TO_TOW_TRUCK>(truk, c))) {
        trukTerkait = truk; muatan = c;
        notif("~g~Kendaraan terkait");
    } else notif("~r~Gagal, mundur sedikit lagi");
}

static bool init() { return (engine == 1611 || engine == 1730) && api->result; }

// Lengan derek diatur tombol NAIK / TURUN, tanpa analog.
static void aturLengan(int truk, float detik) {
    static float posisi = 0.5f;
    static int trukLama = 0;
    if (truk != trukLama) { trukLama = truk; posisi = 0.5f; }
    if (tahanNaik == tahanTurun) return;
    posisi += (tahanNaik ? 0.5f : -0.5f) * detik;
    if (posisi > 1.0f) posisi = 1.0f;
    if (posisi < 0.0f) posisi = 0.0f;
    call<SET_VEHICLE_TOW_TRUCK_ARM_POSITION>(truk, bits(posisi));
}

static void tick(uint32_t now) {
    static uint32_t lalu = 0;
    float detik = lalu ? (now - lalu) / 1000.0f : 0.0f;
    lalu = now;
    if (detik > 0.1f) detik = 0.1f;
    if (ya(call<IS_PAUSE_MENU_ACTIVE>())) return;
    const int p = ped();
    if (!p || ya(call<IS_ENTITY_DEAD>(p, 0))) return;

    // Muatan hilang atau sudah terlepas sendiri.
    if (muatan && (!ada(muatan) || !ada(trukTerkait) ||
                   !ya(call<IS_VEHICLE_ATTACHED_TO_TOW_TRUCK>(trukTerkait, muatan)))) muatan = 0;

    const int car = int(call<GET_VEHICLE_PED_IS_IN>(p, 0));
    if (!car) return;
    if (int(call<GET_PED_IN_VEHICLE_SEAT>(car, -1, 0)) != p || !trukDerek(car)) return;
    const int tap = bacaTombol(); // tombol hanya muncul di truk derek
    aturLengan(car, detik);
    // Kendaraan yang tersangkut sendiri di kail juga dikenali.
    const int diKail = int(call<GET_ENTITY_ATTACHED_TO_TOW_TRUCK>(car));
    if (diKail) {
        muatan = diKail; trukTerkait = car;
        call<DISABLE_CONTROL_ACTION>(0, 74, 1); // tombol lampu tidak melepas muatan
    }
    if (muatan && car != trukTerkait) return;
    // Angka bantu kalau tombol tidak bereaksi.
    static char info[32];
    snprintf(info, sizeof info, "sentuh %.2f %.2f", double(jariX), double(jariY));
    teks(info);
    if (tap & 1) kaitLepas(car, false);
    else if (tap & 2) kaitLepas(car, true);
}

D4_PLUGIN_V2(init, tick, 0,
    GET_DISABLED_CONTROL_NORMAL, DRAW_RECT,
    PLAYER_PED_ID, IS_PAUSE_MENU_ACTIVE, IS_ENTITY_DEAD, DOES_ENTITY_EXIST, GET_VEHICLE_PED_IS_IN,
    GET_PED_IN_VEHICLE_SEAT, GET_VEHICLE_CLASS, GET_ENTITY_SPEED, 
    GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, GET_CLOSEST_VEHICLE, IS_VEHICLE_MODEL,
    ATTACH_VEHICLE_TO_TOW_TRUCK, DETACH_VEHICLE_FROM_TOW_TRUCK, IS_VEHICLE_ATTACHED_TO_TOW_TRUCK,
    
    
    BEGIN_TEXT_COMMAND_THEFEED_POST, END_TEXT_COMMAND_THEFEED_POST_TICKER,
    ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, SET_TEXT_FONT, SET_TEXT_SCALE, SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT, END_TEXT_COMMAND_DISPLAY_TEXT,
    SET_VEHICLE_TOW_TRUCK_ARM_POSITION, GET_ENTITY_ATTACHED_TO_TOW_TRUCK, DISABLE_CONTROL_ACTION)
