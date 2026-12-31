#include "d4.hpp"
#include "d4_touch.hpp"
using namespace d4;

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
static bool isi=false,pencet=false,blipDibuat=false;
static uint32_t lalu=0;

// EMP Launcher: kena 2x, tangki bocor.
static const uint32_t EMP=0xDB26713Au;
struct Kena{int car;int kali;};
static Kena kena[16]; static int nextKena=0;
static int bidik=0;

static bool layout(){return touchButton(1,"ISI",.92f,.38f,.12f,.09f);}
D4_TOUCH(layout)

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
    call<SET_TEXT_FONT>(0); call<SET_TEXT_SCALE>(bits(0),bits(.38f));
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
        f-=3.0f*dt; // penuh habis kira-kira 33 detik
        if(f<=0){
            f=0;
            call<SET_VEHICLE_ENGINE_ON>(k.car,0,1,1);
            call<SET_VEHICLE_UNDRIVEABLE>(k.car,1);
        }
    }
}
static bool init(){return touchApi && (engine==1611||engine==1730);}
static void tick(uint32_t now){
    float dt=lalu?(now-lalu)/1000.0f:0; lalu=now;
    if(dt>0.25f)dt=0.25f;
    TouchEvent e{};
    for(int i=0;i<64&&pollTouch(e);++i){
        if(e.action==TouchCancelAll){pencet=false;continue;}
        if(e.id!=1)continue;
        if(e.action==TouchDown)pencet=true;
        if(e.action==TouchCancel)pencet=false;
        if(e.action==TouchUp&&pencet){pencet=false;isi=!isi;}
    }
    if(!blipDibuat){
        for(const Spot& s:SPBU){
            int b=int(call<ADD_BLIP_FOR_COORD>(bits(s.x),bits(s.y),bits(s.z)));
            if(b){call<SET_BLIP_SPRITE>(b,361);call<SET_BLIP_AS_SHORT_RANGE>(b,1);}
        }
        blipDibuat=true;
    }
    int p=ped(); if(!p){isi=false;return;}
    bocor(p,dt);
    int car=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
    if(!car||int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=p){isi=false;return;}
    int kelas=int(call<GET_VEHICLE_CLASS>(car));
    if(kelas==13||kelas==14||kelas==15||kelas==16||kelas==21){isi=false;return;}

    // RB (rem tangan / frontend RB) = sama seperti tombol ISI.
    if(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,76)&0xff || call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,206)&0xff)isi=!isi;

    float& f=tangki(car);
    float laju=real(uint32_t(call<GET_ENTITY_SPEED>(car)));
    bool hidup=call<GET_IS_VEHICLE_ENGINE_RUNNING>(car)&0xff;
    bool spbu=dekatSpbu(car);
    if(isi&&spbu&&laju<1.0f){
        bool kosong=f<=0;
        // Isi di SPBU sekaligus menambal kebocoran.
        if(Kena* k=cari(car)){*k={0,0};call<SET_VEHICLE_UNDRIVEABLE>(car,0);}
        f+=8.0f*dt; if(f>=100){f=100;isi=false;}
        if(kosong&&f>0)call<SET_VEHICLE_ENGINE_ON>(car,1,1,0);
    }else{
        isi=false;
        // Penuh habis kira-kira 5 menit ngebut, 15 menit diam.
        if(hidup)f-=(0.11f+0.008f*laju)*dt;
    }
    if(f<=0){f=0;call<SET_VEHICLE_ENGINE_ON>(car,0,1,1);}

    // Bar 15 segmen seperti RPM, di bawah speedometer.
    int nyala=int(f*15.0f/100.0f+0.999f);
    for(int i=0;i<15;++i){
        float x=.6450f+i*.0100f;
        if(i>=nyala)kotak(x,.760f,.0082f,.012f,55,55,55);
        else if(f<20)kotak(x,.760f,.0082f,.012f,220,50,50);
        else kotak(x,.760f,.0082f,.012f,220,180,60);
    }
    teks("BENSIN",.641f,.772f);
    Kena* k=cari(car);
    if(k&&k->kali>=2&&!isi)teks("Tangki bocor!",.641f,.807f);
    else if(isi)teks("Mengisi...",.641f,.807f);
    else if(spbu)teks("SPBU: berhenti lalu tekan RB/ISI",.641f,.807f);
    else if(f<=0)teks("Bensin habis!",.641f,.807f);
    else if(f<15)teks("Bensin hampir habis",.641f,.807f);
}
D4_PLUGIN_V2(init,tick,0,PLAYER_ID,GET_SELECTED_PED_WEAPON,GET_ENTITY_PLAYER_IS_FREE_AIMING_AT,
    IS_ENTITY_A_PED,IS_ENTITY_A_VEHICLE,IS_PED_SHOOTING,DOES_ENTITY_EXIST,SET_VEHICLE_UNDRIVEABLE,PLAYER_PED_ID,IS_DISABLED_CONTROL_JUST_PRESSED,GET_VEHICLE_PED_IS_IN,GET_PED_IN_VEHICLE_SEAT,GET_VEHICLE_CLASS,
    GET_ENTITY_SPEED,GET_ENTITY_COORDS,GET_IS_VEHICLE_ENGINE_RUNNING,SET_VEHICLE_ENGINE_ON,
    ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,SET_BLIP_AS_SHORT_RANGE,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_DISPLAY_TEXT,DRAW_RECT)
