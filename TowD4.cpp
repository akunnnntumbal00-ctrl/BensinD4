// TowD4 - derek pakai panah di panel controller.
#include "d4.hpp"
#include <stdio.h>
using namespace d4;
static uint32_t lalu=0;
static uint64_t str(const char* s){return uint64_t(uintptr_t(s));}
static void teks(const char* s,float x,float y){
    call<SET_TEXT_FONT>(0); call<SET_TEXT_SCALE>(bits(0),bits(.28f));
    call<SET_TEXT_COLOUR>(255,255,255,255);
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(str("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(str(s));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x),bits(y));
}
// Kontrol dari panel controller: panah atas/bawah = pengait, tombol A = lepas.
// Panah bisa terkirim sebagai tombol (172/173/175) atau sebagai analog kanan (1/2), jadi dua-duanya dibaca.
static float nilai(int c){return real(uint32_t(call<GET_DISABLED_CONTROL_NORMAL>(0,c)));}
static bool tekan(int c){return call<IS_DISABLED_CONTROL_PRESSED>(0,c)&0xff;}
// Slamtruck: tombol A mengunci / melepas mobil di atas bak.
struct V3{float x,y,z;};
static V3 hasil(){return {real(uint32_t(api->result[0])),real(uint32_t(api->result[1])),real(uint32_t(api->result[2]))};}
static void slam(int p,int truk){
    static int muatan=0,trukMuat=0;
    bool ada=muatan&&(call<DOES_ENTITY_EXIST>(muatan)&0xff);
    if(!ada)muatan=0;
    bool a=(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,201)&0xff)||(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,191)&0xff);
    if(a&&muatan&&trukMuat==truk){ call<DETACH_ENTITY>(muatan,1,1); muatan=0; }
    else if(a){
        static uint64_t daftar[9]; for(auto& d:daftar)d=0; daftar[0]=8;
        call<GET_PED_NEARBY_VEHICLES>(p,uint64_t(uintptr_t(daftar)));
        for(int i=1;i<=8;++i){
            int m=int(daftar[i]); if(!m||m==truk||!(call<DOES_ENTITY_EXIST>(m)&0xff))continue;
            call<GET_ENTITY_COORDS>(m,1); V3 w=hasil();
            call<GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS>(truk,bits(w.x),bits(w.y),bits(w.z)); V3 o=hasil();
            if(o.x<-1.8f||o.x>1.8f||o.y<-8.0f||o.y>1.0f||o.z<0.0f||o.z>3.5f)continue; // harus di atas bak
            call<GET_ENTITY_ROTATION>(m,2); V3 rm=hasil();
            call<GET_ENTITY_ROTATION>(truk,2); V3 rt=hasil();
            call<ATTACH_ENTITY_TO_ENTITY>(m,truk,0,bits(o.x),bits(o.y),bits(o.z),
                bits(rm.x-rt.x),bits(rm.y-rt.y),bits(rm.z-rt.z),0,0,0,0,2,1);
            muatan=m; trukMuat=truk; break;
        }
    }
    teks(muatan&&trukMuat==truk?"Mobil terkunci. A = lepas":"A = kunci mobil di bak",.28f,.07f);
}
static void derek(int p,float dt){
    static float lengan=0.5f; static int trukLama=0;
    int car=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
    if(!car||int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=p)return;
    if(call<IS_VEHICLE_MODEL>(car,0xC1A8A914u)&0xff){slam(p,car);return;}
    if(!(call<IS_VEHICLE_MODEL>(car,0xB12314E0u)&0xff)&&!(call<IS_VEHICLE_MODEL>(car,0xE5A2D6C6u)&0xff))return;
    if(car!=trukLama){trukLama=car;lengan=0.5f;}
    static const int PANAH[]={27,172,173}; for(int c:PANAH)call<DISABLE_CONTROL_ACTION>(0,c,1);
    // Analog hanya dihitung saat mobil berhenti, supaya geser kamera waktu jalan tidak menggerakkan pengait.
    bool diam=real(uint32_t(call<GET_ENTITY_SPEED>(car)))<1.0f;
    float ud=nilai(2);
    bool naik=tekan(172)||(diam&&ud<-0.9f);
    bool turun=tekan(173)||(diam&&ud>0.9f);
    // Tombol A = lepas kaitan.
    bool lepas=(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,201)&0xff)||(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,191)&0xff);
    if(naik||turun){
        lengan+=(naik?0.5f:-0.5f)*dt;
        if(lengan>1)lengan=1; if(lengan<0)lengan=0;
        call<SET_VEHICLE_TOW_TRUCK_ARM_POSITION>(car,bits(lengan));
    }
    int diderek=int(call<GET_ENTITY_ATTACHED_TO_TOW_TRUCK>(car));
    if(diderek){
        call<DISABLE_CONTROL_ACTION>(0,74,1); // tombol lampu tidak melepas derekan
        if(lepas)call<DETACH_VEHICLE_FROM_TOW_TRUCK>(car,diderek);
    }
    teks(naik?"Pengait naik":turun?"Pengait turun":"Derek: atas/bawah, A = lepas",.28f,.07f);
}
static bool init(){return (engine==1611||engine==1730);}
static void tick(uint32_t now){
    float dt=lalu?(now-lalu)/1000.0f:0; lalu=now;
    if(dt>0.25f)dt=0.25f;
    int p=ped(); if(p)derek(p,dt);
}
D4_PLUGIN_V2(init,tick,0,DOES_ENTITY_EXIST,DETACH_ENTITY,GET_PED_NEARBY_VEHICLES,GET_ENTITY_COORDS,
    GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS,GET_ENTITY_ROTATION,ATTACH_ENTITY_TO_ENTITY,PLAYER_PED_ID,GET_VEHICLE_PED_IS_IN,GET_PED_IN_VEHICLE_SEAT,IS_VEHICLE_MODEL,
    SET_VEHICLE_TOW_TRUCK_ARM_POSITION,GET_ENTITY_ATTACHED_TO_TOW_TRUCK,DETACH_VEHICLE_FROM_TOW_TRUCK,
    DISABLE_CONTROL_ACTION,GET_DISABLED_CONTROL_NORMAL,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_DISPLAY_TEXT,IS_DISABLED_CONTROL_PRESSED,IS_DISABLED_CONTROL_JUST_PRESSED,GET_ENTITY_SPEED)
