// TowingD4 - derek kendaraan, GTA 5 Android. D4 Plugin V2 | ARM64 | engine 1.61.1 / 1.73.
// Jalan kaki : tombol DEREK = panggil truk derek
// Di truk    : tombol KAIT   = kaitkan / lepas kendaraan di belakang
#include "d4.hpp"
#include "d4_touch.hpp"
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

// Tombol layar sendiri, jadi tidak bentrok dengan D-pad yang dipakai repair.
static bool layout() {
    return touchButton(1, "DEREK", .72f, .22f, .15f, .09f)
        && touchButton(2, "KAIT", .83f, .22f, .15f, .09f);
}
D4_TOUCH(layout)

// Aksi jalan saat jari dilepas di atas tombol. Hasil: bit 1 = DEREK, bit 2 = KAIT.
static int bacaTombol() {
    static bool tahan[2] = {};
    int tap = 0;
    TouchEvent e{};
    for (int i = 0; i < 64 && pollTouch(e); ++i) {
        if (e.action == TouchCancelAll) { tahan[0] = tahan[1] = false; continue; }
        if (e.id < 1 || e.id > 2) continue;
        bool& t = tahan[e.id - 1];
        if (e.action == TouchDown) t = true;
        else if (e.action == TouchCancel) t = false;
        else if (e.action == TouchUp && t) { t = false; tap |= 1 << (e.id - 1); }
    }
    return tap;
}

static int trukTerkait = 0, muatan = 0, trukPanggilan = 0;
static bool memanggil = false;
static uint32_t mulaiPanggil = 0;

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

static void kaitLepas(int truk) {
    if (muatan) {
        call<DETACH_VEHICLE_FROM_TOW_TRUCK>(trukTerkait, muatan);
        muatan = 0;
        notif("~y~Kendaraan dilepas");
        return;
    }
    if (real(uint32_t(call<GET_ENTITY_SPEED>(truk))) > 1.0f) { notif("~r~Hentikan truk dulu"); return; }
    const int c = cariBelakang(truk);
    if (!c) { notif("~r~Tidak ada kendaraan kosong di belakang"); return; }
    call<ATTACH_VEHICLE_TO_TOW_TRUCK>(truk, c, 0, bits(0.0f), bits(0.0f), bits(0.0f));
    if (ya(call<IS_VEHICLE_ATTACHED_TO_TOW_TRUCK>(truk, c))) {
        trukTerkait = truk; muatan = c;
        notif("~g~Kendaraan terkait");
    } else notif("~r~Gagal, mundur sedikit lagi");
}

// Model dimuat beberapa tick; truk lama dipakai ulang supaya tidak menumpuk.
static void munculkanTruk(int p, uint32_t now) {
    call<REQUEST_MODEL>(DEREK);
    if (!ya(call<HAS_MODEL_LOADED>(DEREK))) {
        if (now - mulaiPanggil > 8000) { memanggil = false; notif("~r~Truk derek gagal dimuat"); }
        return;
    }
    memanggil = false;
    const Vec v = offset(p, 6.0f);
    if (ada(trukPanggilan) && !ya(call<IS_ENTITY_DEAD>(trukPanggilan, 0))) {
        call<SET_ENTITY_COORDS>(trukPanggilan, bits(v.x), bits(v.y), bits(v.z), 0, 0, 0, 0);
    } else {
        const float h = real(uint32_t(call<GET_ENTITY_HEADING>(p)));
        trukPanggilan = int(call<CREATE_VEHICLE>(DEREK, bits(v.x), bits(v.y), bits(v.z), bits(h), 0, 0));
    }
    if (trukPanggilan) {
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(trukPanggilan);
        notif("~g~Truk derek datang");
    }
    call<SET_MODEL_AS_NO_LONGER_NEEDED>(DEREK);
}

static bool init() { return touchApi && (engine == 1611 || engine == 1730) && api->result; }

static void tick(uint32_t now) {
    const int tap = bacaTombol(); // selalu dibaca supaya antrean tidak menumpuk
    if (ya(call<IS_PAUSE_MENU_ACTIVE>())) return;
    const int p = ped();
    if (!p || ya(call<IS_ENTITY_DEAD>(p, 0))) { memanggil = false; return; }

    // Muatan hilang atau sudah terlepas sendiri.
    if (muatan && (!ada(muatan) || !ada(trukTerkait) ||
                   !ya(call<IS_VEHICLE_ATTACHED_TO_TOW_TRUCK>(trukTerkait, muatan)))) muatan = 0;

    const int car = int(call<GET_VEHICLE_PED_IS_IN>(p, 0));
    if (!car) {
        if ((tap & 1) && !memanggil) {
            if (muatan) notif("~r~Lepas muatan dulu");
            else { memanggil = true; mulaiPanggil = now; }
        }
        if (memanggil) munculkanTruk(p, now);
        return;
    }
    memanggil = false;
    if (int(call<GET_PED_IN_VEHICLE_SEAT>(car, -1, 0)) != p || !trukDerek(car)) return;
    if (muatan && car != trukTerkait) return;
    teks(muatan ? "Tombol KAIT: lepas" : "Tombol KAIT: kaitkan");
    if (tap & 2) kaitLepas(car);
}

D4_PLUGIN_V2(init, tick, 0,
    PLAYER_PED_ID, IS_PAUSE_MENU_ACTIVE, IS_ENTITY_DEAD, DOES_ENTITY_EXIST, GET_VEHICLE_PED_IS_IN,
    GET_PED_IN_VEHICLE_SEAT, GET_VEHICLE_CLASS, GET_ENTITY_SPEED, GET_ENTITY_HEADING,
    GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, GET_CLOSEST_VEHICLE, IS_VEHICLE_MODEL,
    ATTACH_VEHICLE_TO_TOW_TRUCK, DETACH_VEHICLE_FROM_TOW_TRUCK, IS_VEHICLE_ATTACHED_TO_TOW_TRUCK,
    REQUEST_MODEL, HAS_MODEL_LOADED, CREATE_VEHICLE, SET_ENTITY_COORDS, SET_VEHICLE_ON_GROUND_PROPERLY,
    SET_MODEL_AS_NO_LONGER_NEEDED,
    BEGIN_TEXT_COMMAND_THEFEED_POST, END_TEXT_COMMAND_THEFEED_POST_TICKER,
    ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, SET_TEXT_FONT, SET_TEXT_SCALE, SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT, END_TEXT_COMMAND_DISPLAY_TEXT)
