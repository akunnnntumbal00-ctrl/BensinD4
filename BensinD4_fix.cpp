#include "d4.hpp"
#include <stdio.h>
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
D4_PLUGIN_V2(init,tick,0,SET_VEHICLE_PETROL_TANK_HEALTH,GET_VEHICLE_PETROL_TANK_HEALTH,TASK_GO_STRAIGHT_TO_COORD,IS_ENTITY_DEAD,GET_GROUND_Z_FOR_3D_COORD,CLEAR_PED_TASKS,
    REMOVE_ALL_PED_WEAPONS,SET_ENTITY_COORDS,SET_ENTITY_HEADING,REQUEST_MODEL,HAS_MODEL_LOADED,REQUEST_ANIM_DICT,HAS_ANIM_DICT_LOADED,CREATE_PED,DELETE_PED,
    SET_MODEL_AS_NO_LONGER_NEEDED,SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,GIVE_WEAPON_TO_PED,TASK_PLAY_ANIM,
    GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,GET_ENTITY_HEADING,GET_ENTITY_MODEL,STAT_GET_INT,STAT_SET_INT,PLAYER_ID,GET_SELECTED_PED_WEAPON,GET_ENTITY_PLAYER_IS_FREE_AIMING_AT,
    IS_ENTITY_A_PED,IS_ENTITY_A_VEHICLE,IS_PED_SHOOTING,DOES_ENTITY_EXIST,SET_VEHICLE_UNDRIVEABLE,PLAYER_PED_ID,IS_DISABLED_CONTROL_JUST_PRESSED,GET_VEHICLE_PED_IS_IN,GET_PED_IN_VEHICLE_SEAT,GET_VEHICLE_CLASS,
    GET_ENTITY_SPEED,GET_ENTITY_COORDS,GET_IS_VEHICLE_ENGINE_RUNNING,SET_VEHICLE_ENGINE_ON,
    ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,SET_BLIP_AS_SHORT_RANGE,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_DISPLAY_TEXT,DRAW_RECT)
