// TowD4 - tombol derek NAIK / TURUN / LEPAS.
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
// Mobil derek: tombol NAIK / TURUN / LEPAS, hanya muncul saat naik derek.
static void derek(int p,float dt){
    static bool tadiLepas=false; static float lengan=0.5f; static int trukLama=0;
    int car=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
    if(!car||int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=p)return;
    if(!(call<IS_VEHICLE_MODEL>(car,0xB12314E0u)&0xff)&&!(call<IS_VEHICLE_MODEL>(car,0xE5A2D6C6u)&0xff))return;
    if(car!=trukLama){trukLama=car;lengan=0.5f;}
    bool naik=disentuh(.30f,.07f),turun=disentuh(.35f,.07f),sentuhLepas=disentuh(.40f,.07f);
    bool lepas=sentuhLepas&&!tadiLepas; tadiLepas=sentuhLepas;
    gambarTombol("NAIK",.30f,.07f,naik);
    gambarTombol("TURUN",.35f,.07f,turun);
    gambarTombol("LEPAS",.40f,.07f,sentuhLepas);
    {static char t[32]; snprintf(t,sizeof t,"sentuh %.2f %.2f",kursorX,kursorY); teks(t,.28f,.12f);}
    if(naik||turun){
        lengan+=(naik?0.5f:-0.5f)*dt;
        if(lengan>1)lengan=1; if(lengan<0)lengan=0;
        call<SET_VEHICLE_TOW_TRUCK_ARM_POSITION>(car,bits(lengan));
    }
    int diderek=int(call<GET_ENTITY_ATTACHED_TO_TOW_TRUCK>(car));
    if(diderek){
        call<DISABLE_CONTROL_ACTION>(0,74,1); // tombol lampu tidak lagi melepas derekan
        if(lepas)call<DETACH_VEHICLE_FROM_TOW_TRUCK>(car,diderek);
    }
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
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_DISPLAY_TEXT,DRAW_RECT)
