// LayananD4 - panggil derek NPC (Slamtruck) untuk antar mobil mogok ke pin peta.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){uint8_t c=*s; if(c>='A'&&c<='Z')c+=32; h+=c;h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static constexpr uint32_t TRUK=joaat("slamtruck"),SOPIR=joaat("s_m_m_trucker_01");
static const int BIAYA=50;
enum {SIAGA,PILIH,DATANG,ANTAR};
static int fase=SIAGA,mobil=0,truk=0,sopir=0; static bool diMobil=false;
static float tx=0,ty=0,tz=0; static uint32_t lalu=0,mulai=0,tahanAtas=0,tahanBawah=0,pesanSampai=0;
static const char* pesan="";

static uint64_t ptr(const void* p){return uint64_t(uintptr_t(p));}
static bool ya(uint64_t v){return (v&0xff)!=0;}
static bool ada(int e){return e&&ya(call<DOES_ENTITY_EXIST>(e));}
struct V3{float x,y,z;};
static V3 hasil(){return {real(uint32_t(api->result[0])),real(uint32_t(api->result[1])),real(uint32_t(api->result[2]))};}
static V3 posisi(int e){call<GET_ENTITY_COORDS>(e,1);return hasil();}
static V3 offset(int e,float x,float y,float z){call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(e,bits(x),bits(y),bits(z));return hasil();}
static float jarak2(const V3& a,float x,float y){float dx=a.x-x,dy=a.y-y;return dx*dx+dy*dy;}
static void teks(const char* s,float y){
    call<SET_TEXT_FONT>(0); call<SET_TEXT_SCALE>(bits(0),bits(.36f)); call<SET_TEXT_COLOUR>(255,255,255,255);
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(s));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(.30f),bits(y),0);
}
static void kabari(const char* s,uint32_t now){pesan=s;pesanSampai=now+4000;}
static void matikan(int c){call<DISABLE_CONTROL_ACTION>(0,c,1);}
static bool baru(int c){return ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,c));}
static bool tekan(int c){return ya(call<IS_DISABLED_CONTROL_PRESSED>(0,c));}

static bool titikJalan(float x,float y,float z,V3& pos,float& arah){
    static uint64_t p[3]; static float h; p[0]=p[1]=p[2]=0; h=0;
    if(!ya(call<GET_CLOSEST_VEHICLE_NODE_WITH_HEADING>(bits(x),bits(y),bits(z),ptr(p),ptr(&h),1,bits(3.0f),0)))return false;
    pos={real(uint32_t(p[0])),real(uint32_t(p[1])),real(uint32_t(p[2]))}; arah=h; return true;
}
static uint32_t statUang(int p){
    const uint32_t m=uint32_t(call<GET_ENTITY_MODEL>(p));
    if(m==joaat("player_zero"))return joaat("SP0_TOTAL_CASH");
    if(m==joaat("player_one"))return joaat("SP1_TOTAL_CASH");
    if(m==joaat("player_two"))return joaat("SP2_TOTAL_CASH");
    return 0;
}
static int uang(uint32_t st){static int u;u=0;call<STAT_GET_INT>(st,ptr(&u),-1);return u;}

// Lepas semua: mobil diturunkan di belakang truk, truk pergi sendiri.
static void selesai(int p,bool bayar,uint32_t now,const char* alasan){
    if(ada(mobil)&&ada(truk)&&fase==ANTAR){
        call<DETACH_ENTITY>(mobil,1,1);
        const V3 v=offset(truk,0,-9.0f,0.5f);
        call<SET_ENTITY_COORDS>(mobil,bits(v.x),bits(v.y),bits(v.z),0,0,0,0);
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil,bits(5.0f));
    }
    if(!diMobil&&ada(truk)&&int(call<GET_VEHICLE_PED_IS_IN>(p,0))==truk)call<TASK_LEAVE_VEHICLE>(p,truk,0);
    if(bayar){const uint32_t st=statUang(p);if(st){int s=uang(st)-BIAYA;call<STAT_SET_INT>(st,s>0?s:0,1);}}
    if(ada(sopir)){
        if(ada(truk))call<TASK_VEHICLE_DRIVE_WANDER>(sopir,truk,bits(15.0f),786603);
        call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir));
    }
    if(ada(truk))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&truk));
    sopir=truk=mobil=0;fase=SIAGA;kabari(alasan,now);
}

static bool panggil(){
    call<REQUEST_MODEL>(TRUK);call<REQUEST_MODEL>(SOPIR);
    if(!ya(call<HAS_MODEL_LOADED>(TRUK))||!ya(call<HAS_MODEL_LOADED>(SOPIR)))return false;
    const V3 d=offset(mobil,0,-45.0f,0);V3 pos;float arah;
    if(!titikJalan(d.x,d.y,d.z,pos,arah))return false;
    truk=int(call<CREATE_VEHICLE>(TRUK,bits(pos.x),bits(pos.y),bits(pos.z+0.5f),bits(arah),0,0));
    if(!truk)return false;
    sopir=int(call<CREATE_PED_INSIDE_VEHICLE>(truk,4,SOPIR,-1,0,0));
    if(!sopir)return false;
    call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(sopir,1);
    const V3 m=posisi(mobil);
    call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir,truk,bits(m.x),bits(m.y),bits(m.z),bits(10.0f),786603,bits(9.0f));
    call<SET_MODEL_AS_NO_LONGER_NEEDED>(TRUK);call<SET_MODEL_AS_NO_LONGER_NEEDED>(SOPIR);
    return true;
}

static bool init(){return engine==1611||engine==1730;}
static void tick(uint32_t now){
    uint32_t dt=lalu?now-lalu:0;lalu=now;if(dt>250)dt=250;
    const int p=ped();if(!p)return;
    if(now<pesanSampai)teks(pesan,.20f);

    if(fase==SIAGA){
        int c=int(call<GET_VEHICLE_PED_IS_IN>(p,0));
        if(!c)c=int(call<GET_VEHICLE_PED_IS_IN>(p,1)); // mobil terakhir
        if(!ada(c)){tahanAtas=0;return;}
        const V3 a=posisi(p),b=posisi(c);
        const bool mogok=!ya(call<GET_IS_VEHICLE_ENGINE_RUNNING>(c))||real(uint32_t(call<GET_VEHICLE_ENGINE_HEALTH>(c)))<300.0f;
        if(!mogok||jarak2(a,b.x,b.y)>64.0f){tahanAtas=0;return;}
        matikan(27); // D-pad atas tidak membuka HP selama di dekat mobil mogok
        teks("Mogok? Tahan D-pad atas: panggil derek",.24f);
        tahanAtas=tekan(27)?tahanAtas+dt:0;
        if(tahanAtas<1500)return;
        tahanAtas=0;
        if(!ya(call<IS_WAYPOINT_ACTIVE>())){kabari("Pin tujuan di peta dulu",now);return;}
        const uint32_t st=statUang(p);
        if(st&&uang(st)<BIAYA){kabari("Uang tidak cukup ($50)",now);return;}
        const int blip=int(call<GET_FIRST_BLIP_INFO_ID>(8));
        call<GET_BLIP_INFO_ID_COORD>(blip);const V3 w=hasil();
        tx=w.x;ty=w.y;tz=w.z;mobil=c;fase=PILIH;mulai=now;
        return;
    }
    if(!ada(mobil)||(fase!=PILIH&&fase!=DATANG&&(!ada(truk)||!ada(sopir)))){selesai(p,false,now,"Derek dibatalkan");return;}

    if(fase==PILIH){
        matikan(74);matikan(85);matikan(19);
        teks("Kiri: naik di truk   Kanan: tetap di mobil",.24f);
        if(baru(189)){diMobil=false;fase=DATANG;mulai=now;kabari("Menghubungi layanan derek...",now);}
        else if(baru(190)){diMobil=true;fase=DATANG;mulai=now;kabari("Menghubungi layanan derek...",now);}
        else if(now-mulai>15000)selesai(p,false,now,"Panggilan ditutup");
        return;
    }
    if(fase==DATANG){
        teks("Menunggu derek...",.24f);
        if(!truk){ if(!panggil()&&now-mulai>8000)selesai(p,false,now,"Derek tidak bisa dipanggil di sini"); return; }
        if(!ada(truk)||!ada(sopir)){selesai(p,false,now,"Derek dibatalkan");return;}
        const V3 m=posisi(mobil),t=posisi(truk);
        if(jarak2(t,m.x,m.y)>15.0f*15.0f&&now-mulai<40000)return;
        // Naikkan ke bak lalu kunci.
        call<SET_VEHICLE_FORWARD_SPEED>(truk,bits(0));
        call<ATTACH_ENTITY_TO_ENTITY>(mobil,truk,0,bits(0),bits(-2.8f),bits(0.95f),bits(7.0f),bits(0),bits(0),0,0,0,0,2,1);
        call<SET_PED_INTO_VEHICLE>(p,diMobil?mobil:truk,diMobil?-1:0);
        call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir,truk,bits(tx),bits(ty),bits(tz),bits(18.0f),786603,bits(15.0f));
        fase=ANTAR;mulai=now;tahanBawah=0;
        return;
    }
    // ANTAR
    matikan(19);
    teks("Diantar ke tujuan. Tahan D-pad bawah: lewati",.24f);
    tahanBawah=tekan(19)?tahanBawah+dt:0;
    if(tahanBawah>1500){ // sopir nyangkut / malas menunggu
        V3 pos;float arah;
        if(titikJalan(tx,ty,tz,pos,arah)){
            call<SET_ENTITY_COORDS>(truk,bits(pos.x),bits(pos.y),bits(pos.z),0,0,0,0);
            call<SET_ENTITY_HEADING>(truk,bits(arah));
        }
        tahanBawah=0;
    }
    if(jarak2(posisi(truk),tx,ty)<30.0f*30.0f){
        call<SET_VEHICLE_FORWARD_SPEED>(truk,bits(0));
        selesai(p,true,now,"Sudah sampai. Biaya derek $50");
    }
}
D4_PLUGIN_V2(init,tick,0,PLAYER_PED_ID,GET_VEHICLE_PED_IS_IN,DOES_ENTITY_EXIST,GET_ENTITY_COORDS,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,
    SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,BEGIN_TEXT_COMMAND_DISPLAY_TEXT,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,
    END_TEXT_COMMAND_DISPLAY_TEXT,DISABLE_CONTROL_ACTION,IS_DISABLED_CONTROL_JUST_PRESSED,IS_DISABLED_CONTROL_PRESSED,
    GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,GET_ENTITY_MODEL,STAT_GET_INT,STAT_SET_INT,DETACH_ENTITY,SET_ENTITY_COORDS,
    SET_VEHICLE_ON_GROUND_PROPERLY,TASK_LEAVE_VEHICLE,TASK_VEHICLE_DRIVE_WANDER,SET_PED_AS_NO_LONGER_NEEDED,
    SET_VEHICLE_AS_NO_LONGER_NEEDED,REQUEST_MODEL,HAS_MODEL_LOADED,CREATE_VEHICLE,CREATE_PED_INSIDE_VEHICLE,
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE,SET_MODEL_AS_NO_LONGER_NEEDED,
    GET_IS_VEHICLE_ENGINE_RUNNING,GET_VEHICLE_ENGINE_HEALTH,IS_WAYPOINT_ACTIVE,GET_FIRST_BLIP_INFO_ID,GET_BLIP_INFO_ID_COORD,
    SET_VEHICLE_FORWARD_SPEED,ATTACH_ENTITY_TO_ENTITY,SET_PED_INTO_VEHICLE,SET_ENTITY_HEADING)
