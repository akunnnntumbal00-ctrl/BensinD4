// RepairD4 - servis kendaraan di bengkel pedesaan GTA 5 Android.
// D4 Plugin V2 | RC132 | ARM64 | engine 1.73 (1730). Enhanced RepairD4.
#include "d4.hpp"
#include <stdio.h>
using namespace d4;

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
        default:          return "Tekan SERVIS";
    }
}

// ================================================================ Perbaikan
enum Jenis { MESIN, BODI, BAN, LENGKAP, TANGKI, JUMLAH_JENIS };
static const char* const NAMA_JENIS[JUMLAH_JENIS] = {
    "Perbaikan mesin", "Perbaikan bodi", "Perbaikan ban", "Perbaikan lengkap", "Tambal tangki bocor" };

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
    if (montirFase == 0) { // datangi bagian depan mobil
        call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(car, bits(0.0f), bits(3.0f), bits(0.0f));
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
        call<TASK_START_SCENARIO_IN_PLACE>(montir, ptr("WORLD_HUMAN_VEHICLE_MECHANIC"), 0, 1);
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

static void mulaiServis(int car, Jenis j) {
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

// Tombol buatan sendiri (PERCOBAAN): baca posisi kursor/sentuhan dari game.
static float kursorX=0,kursorY=0;
static bool disentuh(float cx,float cy){
    kursorX=real(uint32_t(call<GET_DISABLED_CONTROL_NORMAL>(0,239)));
    kursorY=real(uint32_t(call<GET_DISABLED_CONTROL_NORMAL>(0,240)));
    bool tekan=real(uint32_t(call<GET_DISABLED_CONTROL_NORMAL>(0,237)))>0.5f
             ||real(uint32_t(call<GET_DISABLED_CONTROL_NORMAL>(0,24)))>0.5f;
    return tekan&&kursorX>cx-.025f&&kursorX<cx+.025f&&kursorY>cy-.045f&&kursorY<cy+.045f;
}
static void gambarTombol(const char* s,float cx,float cy,bool aktif){
    call<DRAW_RECT>(bits(cx),bits(cy),bits(.045f),bits(.07f),255,255,255,aktif?110:35,0);
    teks(s,cx-.019f,cy-.012f);
}

// ================================================================ Tombol D-pad
enum { TAP_SERVIS = 1, TAP_PILIH = 2, TAP_TUTUP = 4 };

// Hanya dipanggil saat di bengkel: fungsi asli D-pad dimatikan supaya tidak bentrok.
static bool barisDerek = false; // di mobil derek, tombol bengkel pindah ke kanan
static int bacaTap() {
    static const int ASLI[] = { 19, 20, 27, 47, 48, 74, 85, 172, 173, 174, 175, 187, 189, 190 };
    for (int c : ASLI) call<DISABLE_CONTROL_ACTION>(0, c, 1);
    int tap = 0;
    if (ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0, 173))) tap |= TAP_SERVIS; // panah bawah
    if (ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0, 172))) tap |= TAP_PILIH;  // panah atas
    if (ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0, 174))) tap |= TAP_TUTUP;  // panah kiri
    const int car = int(call<GET_VEHICLE_PED_IS_IN>(ped(), 0));
    barisDerek = car && (ya(call<IS_VEHICLE_MODEL>(car, 0xB12314E0u)) || ya(call<IS_VEHICLE_MODEL>(car, 0xE5A2D6C6u)));
    const float x = barisDerek ? 0.64f : 0.30f, y = barisDerek ? 0.17f : 0.07f;
    const char* const NAMA[3] = { "SERVIS", "PILIH", "TUTUP" };
    static int tadi = 0; int kini = 0;
    for (int i = 0; i < 3; ++i) {
        const bool kena = disentuh(x + 0.05f * i, y);
        if (kena) kini |= 1 << i;
        gambarTombol(NAMA[i], x + 0.05f * i, y, kena);
    }
    tap |= kini & ~tadi; tadi = kini;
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
        teks("PILIH = ganti, SERVIS = kerjakan", 0.36f, 0.420f);
        teks("TUTUP = keluar", 0.36f, 0.450f);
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
    const int tap = (menu || k.bengkel >= 0) ? bacaTap() : 0;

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

D4_PLUGIN_V2(init, tick, 0,
    GET_DISABLED_CONTROL_NORMAL, IS_VEHICLE_MODEL,
    REQUEST_MODEL, HAS_MODEL_LOADED, CREATE_PED, DELETE_PED, SET_MODEL_AS_NO_LONGER_NEEDED,
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS, TASK_GO_STRAIGHT_TO_COORD, GET_GROUND_Z_FOR_3D_COORD,
    GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, GET_ENTITY_HEADING, SET_ENTITY_HEADING, SET_ENTITY_COORDS,
    DISABLE_CONTROL_ACTION, IS_DISABLED_CONTROL_JUST_PRESSED,
    PLAYER_PED_ID, GET_VEHICLE_PED_IS_IN, GET_PED_IN_VEHICLE_SEAT, DOES_ENTITY_EXIST, IS_ENTITY_DEAD,
    GET_ENTITY_COORDS, GET_ENTITY_SPEED, GET_VEHICLE_CLASS, GET_IS_VEHICLE_ENGINE_RUNNING, SET_VEHICLE_ENGINE_ON,
    SET_VEHICLE_ENGINE_HEALTH, GET_VEHICLE_ENGINE_HEALTH, SET_VEHICLE_PETROL_TANK_HEALTH, GET_VEHICLE_PETROL_TANK_HEALTH,
    SET_VEHICLE_FIXED, SET_VEHICLE_DEFORMATION_FIXED, SET_VEHICLE_UNDRIVEABLE, SET_VEHICLE_TYRE_FIXED,
    SET_VEHICLE_TYRE_BURST, IS_VEHICLE_TYRE_BURST, ADD_BLIP_FOR_COORD, SET_BLIP_SPRITE, SET_BLIP_COLOUR, SET_BLIP_SCALE,
    SET_BLIP_AS_SHORT_RANGE, DOES_BLIP_EXIST, BEGIN_TEXT_COMMAND_SET_BLIP_NAME, END_TEXT_COMMAND_SET_BLIP_NAME,
    ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, BEGIN_TEXT_COMMAND_THEFEED_POST, END_TEXT_COMMAND_THEFEED_POST_TICKER,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT, END_TEXT_COMMAND_DISPLAY_TEXT, SET_TEXT_FONT, SET_TEXT_SCALE, SET_TEXT_COLOUR,
    DRAW_RECT, IS_PAUSE_MENU_ACTIVE,
    SET_VEHICLE_DOOR_OPEN, SET_VEHICLE_DOOR_SHUT, TASK_START_SCENARIO_IN_PLACE, CLEAR_PED_TASKS,
    GET_VEHICLE_BODY_HEALTH)
