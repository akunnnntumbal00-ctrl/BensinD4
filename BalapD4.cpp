// BalapD4 - balap liar NPC di jalan tol, dikejar polisi.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static constexpr uint32_t SPORT[4]={joaat("elegy2"),joaat("jester"),joaat("comet2"),joaat("sultan")};
static constexpr uint32_t SUPER[4]={joaat("zentorno"),joaat("adder"),joaat("t20"),joaat("turismor")};
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01");
static const int JUMLAH=6; // 0-3 pembalap, 4-5 polisi
static int mobil[JUMLAH],sopir[JUMLAH];
static bool aktif=false; static uint32_t mulai=0,berikut=0,cek=0;

static uint64_t ptr(const void* p){return uint64_t(uintptr_t(p));}
static bool ya(uint64_t v){return (v&0xff)!=0;}
// Titik sering balapan (jalan tol). Koordinat perkiraan.
static const float TITIK[][3]={{-410,-495,25},{820,-1200,45},{1700,1350,87},{2450,2900,41}};
static int tanda[4]={0,0,0,0},blip[6]={0,0,0,0,0,0};
static void beriNama(int b,const char* nama){
    call<BEGIN_TEXT_COMMAND_SET_BLIP_NAME>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(nama));
    call<END_TEXT_COMMAND_SET_BLIP_NAME>(b);
}
static void rawatTanda(){
    for(int i=0;i<4;++i){
        if(tanda[i]&&ya(call<DOES_BLIP_EXIST>(tanda[i])))continue;
        tanda[i]=int(call<ADD_BLIP_FOR_COORD>(bits(TITIK[i][0]),bits(TITIK[i][1]),bits(TITIK[i][2])));
        if(!tanda[i])continue;
        call<SET_BLIP_SPRITE>(tanda[i],38);call<SET_BLIP_COLOUR>(tanda[i],5);
        call<SET_BLIP_AS_SHORT_RANGE>(tanda[i],0);beriNama(tanda[i],"Lokasi Balap Liar");
    }
}
struct V3{float x,y,z;};
static V3 hasil(){return {real(uint32_t(api->result[0])),real(uint32_t(api->result[1])),real(uint32_t(api->result[2]))};}

// Jalan tol ditandai game dengan flag 64 pada titik jalan.
static bool diTol(const V3& v){
    static int padat,flag; padat=0; flag=0;
    if(!ya(call<GET_VEHICLE_NODE_PROPERTIES>(bits(v.x),bits(v.y),bits(v.z),ptr(&padat),ptr(&flag))))return false;
    return flag&64;
}
static bool titikJalan(const V3& dekat,V3& pos,float& arah){
    static uint64_t p[3]; static float h; p[0]=p[1]=p[2]=0; h=0;
    if(!ya(call<GET_CLOSEST_VEHICLE_NODE_WITH_HEADING>(bits(dekat.x),bits(dekat.y),bits(dekat.z),ptr(p),ptr(&h),1,bits(3.0f),0)))return false;
    pos={real(uint32_t(p[0])),real(uint32_t(p[1])),real(uint32_t(p[2]))}; arah=h; return true;
}
static bool muat(uint32_t m){call<REQUEST_MODEL>(m);return ya(call<HAS_MODEL_LOADED>(m));}

static void lepas(){
    for(int i=0;i<JUMLAH;++i){
        if(blip[i]&&ya(call<DOES_BLIP_EXIST>(blip[i])))call<REMOVE_BLIP>(ptr(&blip[i]));
        blip[i]=0;
        if(sopir[i]&&ya(call<DOES_ENTITY_EXIST>(sopir[i])))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir[i]));
        if(mobil[i]&&ya(call<DOES_ENTITY_EXIST>(mobil[i])))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobil[i]));
        sopir[i]=mobil[i]=0;
    }
    aktif=false;
}

static void munculkan(int pemain,const uint32_t* daftar,float laju,uint32_t now,bool diTitik){
    bool siap=true;
    for(int i=0;i<4;++i)siap&=muat(daftar[i]);
    siap&=muat(POLISI); siap&=muat(SOPIR); siap&=muat(COP);
    if(!siap)return; // coba lagi di pemeriksaan berikutnya
    for(int i=0;i<JUMLAH;++i){
        // Berderet di belakang pemain, polisi paling belakang.
        const float mundur=-60.0f-i*12.0f-(i>=4?30.0f:0.0f);
        call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(pemain,bits(0),bits(mundur),bits(0));
        V3 dekat=hasil(),pos; float arah;
        if(!titikJalan(dekat,pos,arah)||(!diTitik&&!diTol(pos)))continue;
        const bool polisi=i>=4;
        const uint32_t model=polisi?POLISI:daftar[i];
        mobil[i]=int(call<CREATE_VEHICLE>(model,bits(pos.x),bits(pos.y),bits(pos.z+0.5f),bits(arah),0,0));
        if(!mobil[i])continue;
        sopir[i]=int(call<CREATE_PED_INSIDE_VEHICLE>(mobil[i],4,polisi?COP:SOPIR,-1,0,0));
        if(!sopir[i])continue;
        call<SET_VEHICLE_ENGINE_ON>(mobil[i],1,1,0);
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i])); // merah = pembalap, biru = polisi
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],polisi?3:1);beriNama(blip[i],polisi?"Polisi":"Pembalap Liar");}
        call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(30.0f));
        call<SET_DRIVER_ABILITY>(sopir[i],bits(1.0f));
        call<SET_DRIVER_AGGRESSIVENESS>(sopir[i],bits(1.0f));
        call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(sopir[i],1);
        if(!polisi)call<TASK_VEHICLE_DRIVE_WANDER>(sopir[i],mobil[i],bits(laju),786468);
        else{
            call<SET_VEHICLE_SIREN>(mobil[i],1);
            if(sopir[i-4])call<TASK_VEHICLE_CHASE>(sopir[i],sopir[i-4]);
            else call<TASK_VEHICLE_DRIVE_WANDER>(sopir[i],mobil[i],bits(laju),786468);
        }
    }
    const uint32_t semua[]={POLISI,SOPIR,COP};
    for(uint32_t m:semua)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    for(int i=0;i<4;++i)call<SET_MODEL_AS_NO_LONGER_NEEDED>(daftar[i]);
    for(int i=0;i<JUMLAH;++i)if(mobil[i]){aktif=true;mulai=now;break;}
}

static bool init(){return engine==1611||engine==1730;}
static void tick(uint32_t now){
    if(now-cek<1000)return; cek=now;
    const int p=ped(); if(!p)return;
    rawatTanda();
    call<GET_ENTITY_COORDS>(p,1); const V3 v=hasil();
    if(aktif){
        // Selesai setelah 2 menit atau pembalap sudah jauh semua.
        bool dekat=false;
        for(int i=0;i<4;++i){
            if(!mobil[i]||!ya(call<DOES_ENTITY_EXIST>(mobil[i])))continue;
            call<GET_ENTITY_COORDS>(mobil[i],1); const V3 m=hasil();
            const float dx=m.x-v.x,dy=m.y-v.y;
            if(dx*dx+dy*dy<450.0f*450.0f)dekat=true;
        }
        if(!dekat||now-mulai>120000){lepas();berikut=now+60000;}
        return;
    }
    if(now<berikut)return;
    const int jam=int(call<GET_CLOCK_HOURS>());
    const uint32_t* daftar=nullptr; float laju=0;
    if(jam>=20){daftar=SPORT;laju=45.0f;}
    else if(jam<4){daftar=SUPER;laju=60.0f;}
    bool diTitik=false;
    for(const auto& t:TITIK){const float dx=v.x-t[0],dy=v.y-t[1]; if(dx*dx+dy*dy<200.0f*200.0f)diTitik=true;}
    if(!daftar||(!diTitik&&!diTol(v)))return;
    munculkan(p,daftar,laju,now,diTitik);
}
D4_PLUGIN_V2(init,tick,0,BEGIN_TEXT_COMMAND_SET_BLIP_NAME,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_SET_BLIP_NAME,
    DOES_BLIP_EXIST,ADD_BLIP_FOR_COORD,ADD_BLIP_FOR_ENTITY,SET_BLIP_SPRITE,SET_BLIP_COLOUR,SET_BLIP_AS_SHORT_RANGE,REMOVE_BLIP,PLAYER_PED_ID,GET_ENTITY_COORDS,GET_VEHICLE_NODE_PROPERTIES,GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,
    REQUEST_MODEL,HAS_MODEL_LOADED,SET_MODEL_AS_NO_LONGER_NEEDED,DOES_ENTITY_EXIST,SET_PED_AS_NO_LONGER_NEEDED,
    SET_VEHICLE_AS_NO_LONGER_NEEDED,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,CREATE_VEHICLE,CREATE_PED_INSIDE_VEHICLE,
    SET_VEHICLE_ENGINE_ON,SET_VEHICLE_FORWARD_SPEED,SET_DRIVER_ABILITY,SET_DRIVER_AGGRESSIVENESS,
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,TASK_VEHICLE_DRIVE_WANDER,SET_VEHICLE_SIREN,TASK_VEHICLE_CHASE,GET_CLOCK_HOURS)
