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
static bool rbLalu=false;
static int mogok=0; // mobil yang mati karena bensin habis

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
// Animasi menuang bensin, dipakai kalau pemain mengisi dari luar mobil.
static const char* const ANIM_DICT="timetable@gardener@filling_can";
static const char* const ANIM_NAMA="gar_ig_5_filling_can";
static bool animJalan=false;
static void mulaiAnim(int p){
    if(animJalan)return;
    call<REQUEST_ANIM_DICT>(str(ANIM_DICT));
    if(!(call<HAS_ANIM_DICT_LOADED>(str(ANIM_DICT))&0xff))return; // coba lagi tick berikutnya
    call<TASK_PLAY_ANIM>(p,str(ANIM_DICT),str(ANIM_NAMA),bits(4.0f),bits(-4.0f),-1,1,bits(0),0,0,0);
    animJalan=true;
}
static void stopAnim(){
    if(!animJalan)return;
    int p=ped(); if(p)call<STOP_ANIM_TASK>(p,str(ANIM_DICT),str(ANIM_NAMA),bits(3.0f));
    animJalan=false;
}
static bool dekatMobil(int p,int car){
    if(!api->result)return false;
    call<GET_ENTITY_COORDS>(p,1);
    float x=real(uint32_t(api->result[0])),y=real(uint32_t(api->result[1])),z=real(uint32_t(api->result[2]));
    call<GET_ENTITY_COORDS>(car,1);
    float dx=x-real(uint32_t(api->result[0])),dy=y-real(uint32_t(api->result[1])),dz=z-real(uint32_t(api->result[2]));
    return dx*dx+dy*dy+dz*dz<25.0f;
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
    int p=ped(); if(!p){isi=false;animJalan=false;return;}
    int car=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
    bool luar=!car;
    if(luar){
        car=int(call<GET_VEHICLE_PED_IS_IN>(p,1)); // mobil terakhir
        if(!car||!(call<DOES_ENTITY_EXIST>(car)&0xff)||!dekatMobil(p,car)
           ||int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=0){isi=false;stopAnim();return;}
    }else if(int(call<GET_PED_IN_VEHICLE_SEAT>(car,-1,0))!=p){isi=false;stopAnim();return;}
    int kelas=int(call<GET_VEHICLE_CLASS>(car));
    if(kelas==13||kelas==14||kelas==15||kelas==16||kelas==21){isi=false;stopAnim();return;}

    float& f=tangki(car);
    float laju=real(uint32_t(call<GET_ENTITY_SPEED>(car)));
    bool hidup=call<GET_IS_VEHICLE_ENGINE_RUNNING>(car)&0xff;
    bool spbu=dekatSpbu(car);
    // Tombol RB (kontrol 206). Sekali tekan mulai, tekan lagi berhenti.
    bool rb=(call<IS_CONTROL_PRESSED>(0,206)&0xff)||(call<IS_DISABLED_CONTROL_PRESSED>(0,206)&0xff);
    if(rb&&!rbLalu)isi=!isi;
    rbLalu=rb;
    if(isi&&spbu&&laju<1.0f){
        f+=8.0f*dt; if(f>=100){f=100;isi=false;}
    }else{
        isi=false;
        // Penuh habis kira-kira 10 menit ngebut, 30 menit diam.
        if(hidup)f-=(0.055f+0.004f*laju)*dt;
    }
    if(f<=0){f=0;mogok=car;call<SET_VEHICLE_ENGINE_ON>(car,0,1,1);}
    else if(mogok==car){
        // Ulangi perintah nyala sampai mesin benar-benar hidup.
        if(hidup)mogok=0; else call<SET_VEHICLE_ENGINE_ON>(car,1,1,0);
    }

    if(isi&&luar)mulaiAnim(p); else stopAnim();

    // Bar bersegmen seperti RPM: 15 kotak kecil, merah kalau hampir habis.
    int nyala=int(f*15.0f/100.0f+0.999f); if(nyala>15)nyala=15;
    for(int i=0;i<15;++i){
        float x=.0195f+i*.0098f;
        if(i>=nyala)kotak(x,.282f,.0078f,.016f,55,55,55);
        else if(f<15)kotak(x,.282f,.0078f,.016f,220,50,50);
        else kotak(x,.282f,.0078f,.016f,214,178,70);
    }
    teks("BENSIN",.015f,.235f);
    if(isi)teks("Mengisi...",.015f,.400f);
    else if(spbu)teks("SPBU: berhenti lalu tekan RB / ISI",.015f,.400f);
    else if(f<=0)teks("Bensin habis!",.015f,.400f);
    else if(f<15)teks("Bensin hampir habis",.015f,.400f);
}
D4_PLUGIN_V2(init,tick,0,PLAYER_PED_ID,GET_VEHICLE_PED_IS_IN,GET_PED_IN_VEHICLE_SEAT,GET_VEHICLE_CLASS,
    GET_ENTITY_SPEED,GET_ENTITY_COORDS,GET_IS_VEHICLE_ENGINE_RUNNING,SET_VEHICLE_ENGINE_ON,
    ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,SET_BLIP_AS_SHORT_RANGE,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_DISPLAY_TEXT,DRAW_RECT,
    IS_CONTROL_PRESSED,IS_DISABLED_CONTROL_PRESSED,
    DOES_ENTITY_EXIST,REQUEST_ANIM_DICT,HAS_ANIM_DICT_LOADED,TASK_PLAY_ANIM,STOP_ANIM_TASK)
