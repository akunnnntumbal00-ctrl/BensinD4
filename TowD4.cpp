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
static void derek(int p,float dt){
    static float lengan=0.5f; static int trukLama=0;
    int car=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
    if(!car||int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=p)return;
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
D4_PLUGIN_V2(init,tick,0,PLAYER_PED_ID,GET_VEHICLE_PED_IS_IN,GET_PED_IN_VEHICLE_SEAT,IS_VEHICLE_MODEL,
    SET_VEHICLE_TOW_TRUCK_ARM_POSITION,GET_ENTITY_ATTACHED_TO_TOW_TRUCK,DETACH_VEHICLE_FROM_TOW_TRUCK,
    DISABLE_CONTROL_ACTION,GET_DISABLED_CONTROL_NORMAL,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_DISPLAY_TEXT,IS_DISABLED_CONTROL_PRESSED,IS_DISABLED_CONTROL_JUST_PRESSED,GET_ENTITY_SPEED)
