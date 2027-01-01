// BalapD4 - 10 supercar, 2 putaran keliling map, dikejar polisi ala bintang 5.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static const int BALAP=10,POL=5,HP=3,JUMLAH=BALAP+POL;
static constexpr uint32_t SUPER[BALAP]={joaat("zentorno"),joaat("adder"),joaat("t20"),joaat("turismor"),joaat("osiris"),
    joaat("entityxf"),joaat("cheetah"),joaat("infernus"),joaat("vacca"),joaat("bullet")};
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01"),
    HELI=joaat("frogger"),HELIPOL=joaat("polmav"),SMG=joaat("weapon_microsmg"),SENAPAN=joaat("weapon_carbinerifle"),
    POLA=joaat("firing_pattern_full_auto");
static constexpr float NGEBUT=300.0f/3.6f;
// Rute keliling map. Titik 0 = start sekaligus finis. Koordinat perkiraan.
static const float RUTE[][3]={{-410,-495,25},{-2200,-350,13},{-3030,150,11},{-2550,2300,32},{-2200,4300,48},
    {-200,6250,31},{1500,6450,22},{2700,4800,44},{2450,2900,41},{1700,1350,87},{2550,400,108},{820,-1200,45}};
static const int N_RUTE=int(sizeof(RUTE)/sizeof(RUTE[0])),TOTAL=2*N_RUTE; // 2 putaran
static const float* titik(int k){return RUTE[(k+1)%N_RUTE];}

static int mobil[JUMLAH],sopir[JUMLAH],blip[JUMLAH],tahap[BALAP],kena[BALAP],sumber[BALAP];
static int penembak[POL],sasaran[POL];
static int heli[HP+1],pilot[HP+1],gunner[HP+1],bidik[HP+1]; // 0-2 polisi, 3 pribadi
static uint32_t pindah[JUMLAH],mulai=0,berikut=0,cek=0,ledakTerakhir=0,menangPada=0;
static bool aktif=false,berhenti=false;
static int tanda=0;
// Nonton
static int kategori=-1,nomor=0,kamera=0,warga=0,sudut=0,mobilPemain=0; // -1 = tidak nonton
static bool diHeli=false;
static uint32_t gantiBidikan=0;

struct V3{float x,y,z;};
static V3 asal; // posisi pemain sebelum nonton
static uint64_t ptr(const void* p){return uint64_t(uintptr_t(p));}
static bool ya(uint64_t v){return (v&0xff)!=0;}
static V3 hasil(){return {real(uint32_t(api->result[0])),real(uint32_t(api->result[1])),real(uint32_t(api->result[2]))};}
static V3 posisi(int e){call<GET_ENTITY_COORDS>(e,1);return hasil();}
static bool ada(int e){return e&&ya(call<DOES_ENTITY_EXIST>(e));}
static bool hidup(int e){return ada(e)&&!ya(call<IS_ENTITY_DEAD>(e,0));}
static float jarak2(const V3& a,const V3& b){const float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
static bool muat(uint32_t m){call<REQUEST_MODEL>(m);return ya(call<HAS_MODEL_LOADED>(m));}
static void kebal(int e,int v){if(ada(e))call<SET_ENTITY_INVINCIBLE>(e,v);}
static void beriNama(int b,const char* nama){
    call<BEGIN_TEXT_COMMAND_SET_BLIP_NAME>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(nama));
    call<END_TEXT_COMMAND_SET_BLIP_NAME>(b);
}
static void hapusBlip(int& b){if(b&&ya(call<DOES_BLIP_EXIST>(b)))call<REMOVE_BLIP>(ptr(&b));b=0;}
static bool titikJalan(const V3& dekat,V3& pos,float& arah){
    static uint64_t p[3]; static float h; p[0]=p[1]=p[2]=0; h=0;
    if(!ya(call<GET_CLOSEST_VEHICLE_NODE_WITH_HEADING>(bits(dekat.x),bits(dekat.y),bits(dekat.z),ptr(p),ptr(&h),1,bits(3.0f),0)))return false;
    pos={real(uint32_t(p[0])),real(uint32_t(p[1])),real(uint32_t(p[2]))}; arah=h; return true;
}
static V3 offset(int e,float x,float y,float z){
    call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(e,bits(x),bits(y),bits(z));return hasil();
}
static void rawatTanda(){
    if(tanda&&ya(call<DOES_BLIP_EXIST>(tanda)))return;
    tanda=int(call<ADD_BLIP_FOR_COORD>(bits(RUTE[0][0]),bits(RUTE[0][1]),bits(RUTE[0][2])));
    if(!tanda)return;
    call<SET_BLIP_SPRITE>(tanda,38);call<SET_BLIP_COLOUR>(tanda,5);
    beriNama(tanda,"Start / Finis Balap Liar");
}

// ---------- Nonton ----------
static void matikanKamera(){
    if(!kamera)return;
    call<RENDER_SCRIPT_CAMS>(0,1,800,1,0,0);
    call<DESTROY_CAM>(kamera,0); call<CLEAR_FOCUS>(); kamera=0;
}
static void turun(){
    if(kategori<0)return;
    kategori=-1; matikanKamera();
    const int p=ped(); if(!p)return;
    if(diHeli){
        call<SET_ENTITY_COORDS>(p,bits(asal.x),bits(asal.y),bits(asal.z),0,0,0,0);
        if(ada(mobilPemain))call<SET_PED_INTO_VEHICLE>(p,mobilPemain,-1);
    }
    diHeli=false; mobilPemain=0; kebal(p,0);
}
// Subjek kamera: 0 pembalap, 1 polisi, 2 heli, 3 warga.
static int subjek(){
    if(kategori==3){
        if(ada(warga))return warga;
        for(int i=0;i<BALAP;++i){
            if(!hidup(mobil[i]))continue;
            const V3 m=posisi(mobil[i]);
            const int v=int(call<GET_RANDOM_VEHICLE_IN_SPHERE>(bits(m.x),bits(m.y),bits(m.z),bits(200.0f),0,70));
            bool punyaKita=false;
            for(int k=0;k<JUMLAH;++k)if(v==mobil[k])punyaKita=true;
            if(v&&!punyaKita)return warga=v;
        }
        return 0;
    }
    const int n=kategori==0?BALAP:kategori==1?POL:HP+1;
    for(int k=0;k<n;++k){
        const int i=(nomor+k)%n;
        const int e=kategori==0?mobil[i]:kategori==1?mobil[BALAP+i]:heli[i];
        if(hidup(e)){nomor=i;return e;}
    }
    return 0;
}
static void aturKamera(uint32_t now){
    static int dilihat=0;
    const int e=subjek(); if(!e)return;
    if(kamera&&e==dilihat&&now-gantiBidikan<6000)return;
    // {kanan, depan, atas, lensa}: samping, depan, drone, belakang, POV sopir.
    static const float S[5][4]={{4,1,0.7f,50},{1.5f,8,1.2f,40},{0,-14,9,55},{-1.5f,-6.5f,1.6f,60},{0,0.6f,0.8f,70}};
    const float* k=S[sudut++%5];
    const float skala=kategori==2?2.5f:1.0f; // heli lebih besar, kamera lebih jauh
    const bool baru=!kamera;
    if(baru)kamera=int(call<CREATE_CAM>(ptr("DEFAULT_SCRIPTED_CAMERA"),1));
    if(!kamera)return;
    call<ATTACH_CAM_TO_ENTITY>(kamera,e,bits(k[0]*skala),bits(k[1]*skala),bits(k[2]*skala),1);
    const V3 depan={0,k[1]==0.6f?20.0f:0.0f,0.3f}; // POV melihat ke depan
    call<POINT_CAM_AT_ENTITY>(kamera,e,bits(depan.x),bits(depan.y),bits(depan.z),1);
    call<SET_CAM_FOV>(kamera,bits(k[3]));
    call<SET_FOCUS_ENTITY>(e);
    if(baru){call<SET_CAM_ACTIVE>(kamera,1);call<RENDER_SCRIPT_CAMS>(1,1,800,1,0,0);}
    dilihat=e; gantiBidikan=now;
}
static void tombol(){
    // D-pad dimatikan dari game selama balapan supaya HP dll tidak ikut terbuka.
    const int T[3]={27,47,51}; bool tekan[3];
    for(int i=0;i<3;++i){
        call<DISABLE_CONTROL_ACTION>(0,T[i],1);
        tekan[i]=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,T[i]));
    }
    if(tekan[2]){turun();return;}              // kanan: berhenti nonton
    if(tekan[1]&&kategori>=0){++nomor;warga=0;gantiBidikan=0;} // kiri: subjek berikutnya
    if(!tekan[0])return;                       // atas: ganti jenis POV
    const int p=ped(); if(!p)return;
    if(kategori<0){
        asal=posisi(p);
        mobilPemain=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):0;
        kebal(p,1);
        // Badan pemain ikut di heli pribadi supaya area balapan tetap termuat.
        if(hidup(heli[HP])){call<SET_PED_INTO_VEHICLE>(p,heli[HP],0);diHeli=true;}
    }
    kategori=(kategori+1)%4; nomor=0; warga=0; gantiBidikan=0;
}

// ---------- Balapan ----------
static void lepas(){
    turun();
    for(int i=0;i<JUMLAH;++i){
        hapusBlip(blip[i]); kebal(mobil[i],0); kebal(sopir[i],0);
        if(ada(sopir[i]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir[i]));
        if(ada(mobil[i]))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobil[i]));
        sopir[i]=mobil[i]=0;
    }
    for(int j=0;j<POL;++j){
        kebal(penembak[j],0);
        if(ada(penembak[j]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&penembak[j]));
        penembak[j]=0;
    }
    for(int j=0;j<=HP;++j){
        kebal(heli[j],0);
        if(ada(pilot[j]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&pilot[j]));
        if(ada(gunner[j]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&gunner[j]));
        if(ada(heli[j]))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&heli[j]));
        heli[j]=pilot[j]=gunner[j]=0;
    }
    aktif=false;
}
static void jalankan(int i){
    const float* c=titik(tahap[i]);
    call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir[i],mobil[i],bits(c[0]),bits(c[1]),bits(c[2]),bits(NGEBUT),786468,bits(20.0f));
}
static int orang(int v,uint32_t model,int kursi){
    const int o=int(call<CREATE_PED_INSIDE_VEHICLE>(v,4,model,kursi,0,0));
    if(o){call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(o,1);call<SET_DRIVER_ABILITY>(o,bits(1.0f));
          call<SET_DRIVER_AGGRESSIVENESS>(o,bits(1.0f));}
    return o;
}
static void senjata(int o,uint32_t s){
    if(!o)return;
    call<GIVE_WEAPON_TO_PED>(o,s,9999,0,1);call<SET_PED_ACCURACY>(o,60);kebal(o,1);
}
static int buatKendaraan(uint32_t model,const V3& p,float arah){
    const int v=int(call<CREATE_VEHICLE>(model,bits(p.x),bits(p.y),bits(p.z+0.5f),bits(arah),0,0));
    if(!v)return 0;
    call<SET_ENTITY_AS_MISSION_ENTITY>(v,1,1); // jangan dihapus game
    call<SET_VEHICLE_ENGINE_ON>(v,1,1,0);kebal(v,1);
    return v;
}
static void munculkan(int pemain,uint32_t now){
    bool siap=true;
    for(uint32_t m:SUPER)siap&=muat(m);
    const uint32_t lain[]={POLISI,SOPIR,COP,HELI,HELIPOL};
    for(uint32_t m:lain)siap&=muat(m);
    if(!siap)return;
    V3 terpakai[JUMLAH]; int n=0,langkah=0; float arahAwal=0;
    for(int i=0;i<JUMLAH;++i){
        V3 pos; float arah=0; bool dapat=false;
        while(!dapat&&langkah<100){
            if(!titikJalan(offset(pemain,0,-12.0f-12.0f*langkah++,0),pos,arah))continue;
            dapat=true;
            for(int k=0;k<n;++k)if(jarak2(pos,terpakai[k])<10.0f*10.0f)dapat=false;
        }
        if(!dapat)break;
        if(!n)arahAwal=arah;
        terpakai[n++]=pos;
        const bool polisi=i>=BALAP;
        mobil[i]=buatKendaraan(polisi?POLISI:SUPER[i],pos,arah);
        if(!mobil[i])continue;
        sopir[i]=orang(mobil[i],polisi?COP:SOPIR,-1);
        if(!sopir[i])continue;
        kebal(sopir[i],1);
        call<MODIFY_VEHICLE_TOP_SPEED>(mobil[i],bits(polisi?80.0f:60.0f));
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],polisi?3:1);beriNama(blip[i],polisi?"Polisi":"Pembalap Liar");}
        if(!polisi){tahap[i]=0;kena[i]=sumber[i]=0;jalankan(i);}
        else{
            const int j=i-BALAP; sasaran[j]=-1;
            call<SET_VEHICLE_SIREN>(mobil[i],1);
            penembak[j]=orang(mobil[i],COP,1); senjata(penembak[j],SMG);
        }
    }
    for(int j=0;n&&j<=HP;++j){
        const bool pribadi=j==HP;
        const V3 p={terpakai[0].x+(j-1)*30.0f,terpakai[0].y,terpakai[0].z+(pribadi?20.0f:40.0f+j*20.0f)};
        heli[j]=buatKendaraan(pribadi?HELI:HELIPOL,p,arahAwal);
        if(!heli[j])continue;
        call<SET_HELI_BLADES_FULL_SPEED>(heli[j]);
        call<MODIFY_VEHICLE_TOP_SPEED>(heli[j],bits(80.0f));
        pilot[j]=orang(heli[j],pribadi?SOPIR:COP,-1); kebal(pilot[j],1); bidik[j]=-1;
        if(!pribadi){gunner[j]=orang(heli[j],COP,1);senjata(gunner[j],SENAPAN);}
    }
    for(uint32_t m:SUPER)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    for(uint32_t m:lain)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    for(int i=0;i<BALAP;++i)if(mobil[i]){aktif=true;berhenti=false;mulai=ledakTerakhir=now;menangPada=0;break;}
}
// Pembalap terdepan yang masih hidup.
static int terdepan(){
    int t=-1; float skor=-1e12f;
    for(int i=0;i<BALAP;++i){
        if(!hidup(mobil[i])||!hidup(sopir[i]))continue;
        const V3 m=posisi(mobil[i]); const float* c=titik(tahap[i]);
        const float s=tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
        if(s>skor){skor=s;t=i;}
    }
    return t;
}
static void tembak(int o,int t){
    if(hidup(o))call<TASK_DRIVE_BY>(o,sopir[t],mobil[t],bits(0.0f),bits(0.0f),bits(0.0f),bits(150.0f),80,0,POLA);
}
static void hentikanPolisi(){
    berhenti=true;
    for(int j=0;j<POL;++j){
        const int c=BALAP+j; sumber[j]=0;
        if(ada(penembak[j]))call<CLEAR_PED_TASKS>(penembak[j]);
        if(!hidup(sopir[c]))continue;
        call<SET_VEHICLE_SIREN>(mobil[c],0);
        call<TASK_VEHICLE_DRIVE_WANDER>(sopir[c],mobil[c],bits(15.0f),786603);
    }
    for(int j=0;j<HP;++j){ // heli polisi mundur menjauh
        if(ada(gunner[j]))call<CLEAR_PED_TASKS>(gunner[j]);
        const int t=terdepan();
        if(t>=0&&hidup(pilot[j]))call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits((j-1)*300.0f),bits(-800.0f),bits(150.0f));
    }
    for(int i=0;i<BALAP;++i)sumber[i]=0;
}
// Polisi bintang 5: terus mengejar, yang tertinggal dimunculkan lagi dekat sasaran.
static void kejar(uint32_t now){
    bool diserang[BALAP]={};
    for(int i=0;i<BALAP;++i)sumber[i]=0;
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
        if(!hidup(sopir[c])||!hidup(mobil[c]))continue;
        int t=sasaran[j];
        if(t<0||!hidup(mobil[t])){
            t=-1;
            for(int k=0;k<BALAP;++k){const int i=(j*2+k)%BALAP;if(hidup(mobil[i])){t=i;break;}}
            sasaran[j]=t; if(t<0)continue;
            call<TASK_VEHICLE_CHASE>(sopir[c],sopir[t]); tembak(penembak[j],t);
        }
        const float d=jarak2(posisi(mobil[c]),posisi(mobil[t]));
        if(d<45.0f*45.0f){diserang[t]=true;sumber[t]=mobil[c];}
        V3 p; float arah;
        if(d>250.0f*250.0f&&now-pindah[c]>8000&&titikJalan(offset(mobil[t],0,-40.0f-j*15.0f,0),p,arah)){
            pindah[c]=now;
            call<SET_ENTITY_COORDS>(mobil[c],bits(p.x),bits(p.y),bits(p.z+0.5f),0,0,0,0);
            call<SET_ENTITY_HEADING>(mobil[c],bits(arah));
            call<SET_VEHICLE_FORWARD_SPEED>(mobil[c],bits(60.0f));
            call<TASK_VEHICLE_CHASE>(sopir[c],sopir[t]); tembak(penembak[j],t);
        }
    }
    const int depan=terdepan();
    for(int j=0;j<=HP;++j){
        if(!hidup(heli[j])||!hidup(pilot[j]))continue;
        int t=bidik[j];
        if(t<0||!hidup(mobil[t])){
            t=j==HP?depan:-1;
            for(int k=0;t<0&&k<BALAP;++k){const int i=(j*3+1+k)%BALAP;if(hidup(mobil[i]))t=i;}
            bidik[j]=t; if(t<0)continue;
            call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits((j-1)*20.0f),bits(-15.0f),bits(j==HP?20.0f:30.0f+j*15.0f));
            if(j<HP)tembak(gunner[j],t);
        }
        const V3 h=posisi(heli[j]),m=posisi(mobil[t]);
        if(jarak2(h,m)>400.0f*400.0f){
            call<SET_ENTITY_COORDS>(heli[j],bits(m.x+(j-1)*20.0f),bits(m.y),bits(m.z+30.0f+j*10.0f),0,0,0,0);
            call<SET_HELI_BLADES_FULL_SPEED>(heli[j]);
        }else if(j<HP&&jarak2(h,m)<100.0f*100.0f){diserang[t]=true;sumber[t]=heli[j];}
    }
    // Meledak satu per satu (jeda 60 detik) sampai tersisa 1.
    for(int i=0;i<BALAP;++i){
        if(!diserang[i]||now-ledakTerakhir<60000){sumber[i]=0;continue;}
        ++kena[i];
        if(kena[i]==2)call<SET_VEHICLE_ENGINE_HEALTH>(mobil[i],bits(300.0f));
        if(kena[i]==4)call<START_ENTITY_FIRE>(mobil[i]);
        if(kena[i]<6)continue;
        kebal(mobil[i],0); call<EXPLODE_VEHICLE>(mobil[i],1,0);
        hapusBlip(blip[i]); ledakTerakhir=now; sumber[i]=0;
        break; // satu saja, supaya tidak pernah habis semua
    }
}
static void gambarSinar(){
    for(int i=0;i<BALAP;++i){
        if(!sumber[i]||!hidup(sumber[i])||!hidup(mobil[i]))continue;
        const V3 a=posisi(sumber[i]),b=posisi(mobil[i]);
        call<DRAW_LINE>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),255,40,0,255);
    }
}

static bool init(){return engine==1611||engine==1730;}
static void tick(uint32_t now){
    if(aktif){ // tiap frame
        tombol(); gambarSinar();
        if(kategori>=0)aturKamera(now);
    }
    if(now-cek<1000)return;
    cek=now;
    const int p=ped(); if(!p)return;
    rawatTanda();
    if(!aktif){
        const V3 v=posisi(p);
        const float dx=v.x-RUTE[0][0],dy=v.y-RUTE[0][1];
        if(now>=berikut&&dx*dx+dy*dy<80.0f*80.0f)munculkan(p,now);
        return;
    }
    int sisa=0;
    for(int i=0;i<BALAP;++i)if(hidup(mobil[i])&&hidup(sopir[i]))++sisa;
    if(!berhenti&&sisa<=1)hentikanPolisi();
    if(!berhenti)kejar(now);
    for(int i=0;i<BALAP&&!menangPada;++i){
        if(!hidup(mobil[i])||!hidup(sopir[i]))continue;
        const bool ujung=tahap[i]==TOTAL-1; const float r=ujung?80.0f:200.0f;
        const float* c=titik(tahap[i]); const V3 m=posisi(mobil[i]);
        if((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1])>r*r)continue;
        if(!ujung){++tahap[i];jalankan(i);continue;}
        menangPada=now;
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],2);beriNama(blip[i],"Pemenang");}
        if(!berhenti)hentikanPolisi();
    }
    // Selesai: 20 detik setelah ada pemenang, semua hilang, atau 45 menit.
    if((menangPada&&now-menangPada>20000)||!sisa||now-mulai>2700000){lepas();berikut=now+60000;}
}
D4_PLUGIN_V2(init,tick,0,
    GET_ENTITY_COORDS,DOES_ENTITY_EXIST,IS_ENTITY_DEAD,REQUEST_MODEL,HAS_MODEL_LOADED,
    SET_ENTITY_INVINCIBLE,BEGIN_TEXT_COMMAND_SET_BLIP_NAME,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_SET_BLIP_NAME,DOES_BLIP_EXIST,
    REMOVE_BLIP,GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,
    SET_BLIP_COLOUR,RENDER_SCRIPT_CAMS,DESTROY_CAM,CLEAR_FOCUS,SET_ENTITY_COORDS,
    SET_PED_INTO_VEHICLE,GET_RANDOM_VEHICLE_IN_SPHERE,CREATE_CAM,ATTACH_CAM_TO_ENTITY,POINT_CAM_AT_ENTITY,
    SET_CAM_FOV,SET_FOCUS_ENTITY,SET_CAM_ACTIVE,DISABLE_CONTROL_ACTION,IS_DISABLED_CONTROL_JUST_PRESSED,
    IS_PED_IN_ANY_VEHICLE,GET_VEHICLE_PED_IS_IN,SET_PED_AS_NO_LONGER_NEEDED,SET_VEHICLE_AS_NO_LONGER_NEEDED,TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE,
    CREATE_PED_INSIDE_VEHICLE,SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,SET_DRIVER_ABILITY,SET_DRIVER_AGGRESSIVENESS,GIVE_WEAPON_TO_PED,
    SET_PED_ACCURACY,CREATE_VEHICLE,SET_ENTITY_AS_MISSION_ENTITY,SET_VEHICLE_ENGINE_ON,MODIFY_VEHICLE_TOP_SPEED,
    ADD_BLIP_FOR_ENTITY,SET_VEHICLE_SIREN,SET_HELI_BLADES_FULL_SPEED,SET_MODEL_AS_NO_LONGER_NEEDED,TASK_DRIVE_BY,
    CLEAR_PED_TASKS,TASK_VEHICLE_DRIVE_WANDER,TASK_HELI_CHASE,TASK_VEHICLE_CHASE,SET_ENTITY_HEADING,
    SET_VEHICLE_FORWARD_SPEED,SET_VEHICLE_ENGINE_HEALTH,START_ENTITY_FIRE,EXPLODE_VEHICLE,DRAW_LINE,
    PLAYER_PED_ID)
