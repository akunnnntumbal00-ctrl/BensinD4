// BalapD4 - balap liar NPC di jalan tol, dikejar polisi.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static const int BALAP=10;
static constexpr uint32_t SUPER[BALAP]={joaat("zentorno"),joaat("adder"),joaat("t20"),joaat("turismor"),joaat("osiris"),joaat("entityxf"),
    joaat("cheetah"),joaat("infernus"),joaat("vacca"),joaat("bullet")};
static constexpr float NGEBUT=300.0f/3.6f; // 300 km/jam dalam m/detik
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01");
static const int JUMLAH=BALAP+2; // 0-9 pembalap, 10-11 polisi
static int mobil[JUMLAH],sopir[JUMLAH];
static int penembak[2],sasaran[2]={-1,-1},kena[BALAP]; // polisi: penumpang penembak & targetnya
static constexpr uint32_t SENJATA=joaat("weapon_microsmg"),POLA=joaat("firing_pattern_full_auto");
static constexpr uint32_t HELI=joaat("frogger"); // heli sipil
static constexpr uint32_t HELIPOL=joaat("polmav"),SENAPAN=joaat("weapon_carbinerifle");
static int heliPol[2],pilotPol[2],gunPol[2],sasaranPol[2]={-1,-1};
static int sumber[BALAP]; // kendaraan polisi yang sedang memanaskan mesin tiap pembalap
static float tinggiHeli=18.0f;
// Putaran keliling Los Santos. Koordinat perkiraan.
static const float KOTA[][3]={
    {-410,-495,25},{400,-520,34},{1150,-800,55},{1000,-2100,30},
    {0,-2000,18},{-700,-1500,5},{-1200,-900,12},{-1900,-450,12}};
static const int N_KOTA=int(sizeof(KOTA)/sizeof(KOTA[0]));
static int awal=0,nRute=0,tahap[JUMLAH];
static const float* titikRute(int k){return KOTA[(awal+k)%N_KOTA];}
static int heli=0,pilot=0,sasaranHeli=-1,meledak=0,batas=3;
static uint32_t ledakTerakhir=0,menangPada=0,gantiHeli=0;
static bool aktif=false; static uint32_t mulai=0,berikut=0,cek=0;

static uint64_t ptr(const void* p){return uint64_t(uintptr_t(p));}
static bool ya(uint64_t v){return (v&0xff)!=0;}
// Titik balapan tersebar di peta. Koordinat perkiraan.
static const float TITIK[][3]={
    {-410,-495,25},{820,-1200,45},{1700,1350,87},{2450,2900,41},   // kota, timur
    {2550,400,108},{-2200,-350,13},{-3030,150,11},{-2550,2300,32}, // Palomino, pantai barat
    {300,2640,44},{1850,3300,43},{1500,6450,22},{-200,6250,31}};   // Route 68, Sandy, Paleto
static const int N_TITIK=int(sizeof(TITIK)/sizeof(TITIK[0]));
static int tanda[N_TITIK],blip[JUMLAH];
static void beriNama(int b,const char* nama){
    call<BEGIN_TEXT_COMMAND_SET_BLIP_NAME>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(nama));
    call<END_TEXT_COMMAND_SET_BLIP_NAME>(b);
}
static void rawatTanda(){
    for(int i=0;i<N_TITIK;++i){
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

static float jarak2(const V3& a,const V3& b){
    const float dx=a.x-b.x,dy=a.y-b.y,dz=a.z-b.z; return dx*dx+dy*dy+dz*dz;
}
static V3 posisi(int e){call<GET_ENTITY_COORDS>(e,1);return hasil();}
static bool hidup(int e){return e&&ya(call<DOES_ENTITY_EXIST>(e))&&!ya(call<IS_ENTITY_DEAD>(e,0));}
// Nonton: duduk di samping pilot heli atau sopir polisi. Tombol bergantian.
static int nonton=0,tumpangan=0,mobilPemain=0; // 0=tidak, 1=heli, 2=mobil polisi
static V3 asalPemain;
static bool film=false,filmNaik=false; // filmNaik: heli dinaiki gara-gara tombol film
static int kamera=0,bidikan=0,aktor=-1; static uint32_t gantiBidikan=0;
static void matikanKamera(){
    if(!kamera)return;
    call<RENDER_SCRIPT_CAMS>(0,1,800,1,0,0);
    call<DESTROY_CAM>(kamera,0); call<CLEAR_FOCUS>();
    kamera=0; aktor=-1;
}
static void lepasKebalPolisi(){if(nonton==2&&hidup(tumpangan))call<SET_ENTITY_INVINCIBLE>(tumpangan,0);}
static void turun(){
    if(!nonton)return;
    film=false; matikanKamera(); lepasKebalPolisi(); nonton=0; tumpangan=0;
    const int p=ped(); if(!p)return;
    call<SET_ENTITY_COORDS>(p,bits(asalPemain.x),bits(asalPemain.y),bits(asalPemain.z),0,0,0,0);
    if(mobilPemain&&ya(call<DOES_ENTITY_EXIST>(mobilPemain)))call<SET_PED_INTO_VEHICLE>(p,mobilPemain,-1);
    mobilPemain=0;
    call<SET_ENTITY_INVINCIBLE>(p,0);
}
static bool naik(int mode){
    const int p=ped(); if(!p)return false;
    int v=0;
    if(mode==1){if(hidup(heli)&&hidup(pilot))v=heli;}
    else for(int c=BALAP;c<JUMLAH&&!v;++c)if(hidup(mobil[c])&&hidup(sopir[c]))v=mobil[c];
    if(!v)return false;
    if(!nonton){
        asalPemain=posisi(p);
        mobilPemain=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):0;
    }
    matikanKamera(); lepasKebalPolisi();
    call<SET_ENTITY_INVINCIBLE>(p,1);
    if(mode==2)call<SET_ENTITY_INVINCIBLE>(v,1);
    call<SET_PED_INTO_VEHICLE>(p,v,0);
    nonton=mode; tumpangan=v;
    return true;
}
static void tombolFilm(){
    if(film){film=false;matikanKamera();if(filmNaik)turun();return;}
    filmNaik=!nonton;
    if(!nonton&&!naik(1))return;
    film=true;
}
static void gantiKamera(){
    if(film){film=false;matikanKamera();}
    if(nonton==0&&naik(1))return;
    if(nonton<2&&naik(2))return;
    turun();
}

static void lepas(){
    turun();
    for(int i=0;i<JUMLAH;++i){
        if(blip[i]&&ya(call<DOES_BLIP_EXIST>(blip[i])))call<REMOVE_BLIP>(ptr(&blip[i]));
        blip[i]=0;
        if(i<BALAP&&hidup(mobil[i]))call<SET_ENTITY_INVINCIBLE>(mobil[i],0);
        if(i<BALAP&&hidup(sopir[i]))call<SET_ENTITY_INVINCIBLE>(sopir[i],0);
        if(sopir[i]&&ya(call<DOES_ENTITY_EXIST>(sopir[i])))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir[i]));
        if(mobil[i]&&ya(call<DOES_ENTITY_EXIST>(mobil[i])))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobil[i]));
        sopir[i]=mobil[i]=0;
    }
    for(int j=0;j<2;++j){
        if(penembak[j]&&ya(call<DOES_ENTITY_EXIST>(penembak[j])))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&penembak[j]));
        penembak[j]=0; sasaran[j]=-1;
    }
    for(int i=0;i<BALAP;++i)kena[i]=sumber[i]=0;
    if(hidup(heli))call<SET_ENTITY_INVINCIBLE>(heli,0);
    if(pilot&&ya(call<DOES_ENTITY_EXIST>(pilot)))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&pilot));
    if(heli&&ya(call<DOES_ENTITY_EXIST>(heli)))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&heli));
    heli=pilot=0; tinggiHeli=18.0f;
    for(int j=0;j<2;++j){
        if(hidup(heliPol[j]))call<SET_ENTITY_INVINCIBLE>(heliPol[j],0);
        if(pilotPol[j]&&ya(call<DOES_ENTITY_EXIST>(pilotPol[j])))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&pilotPol[j]));
        if(gunPol[j]&&ya(call<DOES_ENTITY_EXIST>(gunPol[j])))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&gunPol[j]));
        if(heliPol[j]&&ya(call<DOES_ENTITY_EXIST>(heliPol[j])))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&heliPol[j]));
        heliPol[j]=pilotPol[j]=gunPol[j]=0; sasaranPol[j]=-1;
    } sasaranHeli=-1; meledak=0; menangPada=0;
    aktif=false;
}

static void munculkan(int pemain,const V3& asal,uint32_t now,bool diTitik){
    // Mulai dari titik kota terdekat, berputar terus sampai total 50 km.
    float dekatnya=1e12f;
    for(int i=0;i<N_KOTA;++i){
        const float dx=KOTA[i][0]-asal.x,dy=KOTA[i][1]-asal.y,d=dx*dx+dy*dy;
        if(d<dekatnya){dekatnya=d;awal=i;}
    }
    float total=__builtin_sqrtf(dekatnya); nRute=1;
    while(total<50000.0f){
        const float *u=titikRute(nRute-1),*w=titikRute(nRute);
        total+=__builtin_sqrtf((w[0]-u[0])*(w[0]-u[0])+(w[1]-u[1])*(w[1]-u[1]));
        ++nRute;
    }
    for(int i=0;i<JUMLAH;++i)tahap[i]=0;
    bool siap=true;
    for(int i=0;i<BALAP;++i)siap&=muat(SUPER[i]);
    siap&=muat(POLISI); siap&=muat(SOPIR); siap&=muat(COP); siap&=muat(HELI); siap&=muat(HELIPOL);
    if(!siap)return; // coba lagi di pemeriksaan berikutnya
    V3 terpakai[JUMLAH]; int n=0,langkah=0; float arahAwal=0;
    for(int i=0;i<JUMLAH;++i){
        // Cari node di belakang pemain yang belum dipakai dan searah.
        V3 pos; float arah=0; bool dapat=false;
        while(!dapat&&langkah<70){
            const float mundur=-50.0f-15.0f*langkah++;
            call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(pemain,bits(0.0f),bits(mundur),bits(0.0f));
            const V3 dekat=hasil();
            if(!titikJalan(dekat,pos,arah)||(!diTitik&&!diTol(pos)))continue;
            dapat=true;
            for(int k=0;k<n;++k)if(jarak2(pos,terpakai[k])<12.0f*12.0f)dapat=false;
            float beda=arah-arahAwal; while(beda>180)beda-=360; while(beda<-180)beda+=360;
            if(n&&(beda>90||beda<-90))dapat=false;
        }
        if(!dapat)break;
        if(!n)arahAwal=arah;
        terpakai[n++]=pos;
        const bool polisi=i>=BALAP;
        const uint32_t model=polisi?POLISI:SUPER[i];
        mobil[i]=int(call<CREATE_VEHICLE>(model,bits(pos.x),bits(pos.y),bits(pos.z+0.5f),bits(arah),0,0));
        if(!mobil[i])continue;
        sopir[i]=int(call<CREATE_PED_INSIDE_VEHICLE>(mobil[i],4,polisi?COP:SOPIR,-1,0,0));
        if(!sopir[i])continue;
        if(!polisi){ // hanya ledakan dari skrip yang boleh menghancurkan
            call<SET_ENTITY_INVINCIBLE>(mobil[i],1);
            call<SET_ENTITY_INVINCIBLE>(sopir[i],1);
        }
        call<SET_VEHICLE_ENGINE_ON>(mobil[i],1,1,0);
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i])); // merah = pembalap, biru = polisi
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],polisi?3:1);beriNama(blip[i],polisi?"Polisi":"Pembalap Liar");}
        call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(50.0f));
        call<MODIFY_VEHICLE_TOP_SPEED>(mobil[i],bits(60.0f)); // tenaga & top speed tambahan
        call<SET_DRIVER_ABILITY>(sopir[i],bits(1.0f));
        call<SET_DRIVER_AGGRESSIVENESS>(sopir[i],bits(1.0f));
        call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(sopir[i],1);
        call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir[i],mobil[i],bits(titikRute(0)[0]),bits(titikRute(0)[1]),bits(titikRute(0)[2]),bits(NGEBUT),786468,bits(20.0f));
        if(polisi){
            call<SET_VEHICLE_SIREN>(mobil[i],1);
            const int j=i-BALAP;
            penembak[j]=int(call<CREATE_PED_INSIDE_VEHICLE>(mobil[i],4,COP,1,0,0));
            if(penembak[j]){
                call<GIVE_WEAPON_TO_PED>(penembak[j],SENJATA,9999,0,1);
                call<SET_PED_ACCURACY>(penembak[j],60);
                call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(penembak[j],1);
            }
        }
    }
    if(n){
        heli=int(call<CREATE_VEHICLE>(HELI,bits(terpakai[0].x),bits(terpakai[0].y),bits(terpakai[0].z+45.0f),bits(arahAwal),0,0));
        if(heli){
            call<SET_ENTITY_INVINCIBLE>(heli,1);
            call<SET_VEHICLE_ENGINE_ON>(heli,1,1,0);
            call<SET_HELI_BLADES_FULL_SPEED>(heli);
            pilot=int(call<CREATE_PED_INSIDE_VEHICLE>(heli,4,SOPIR,-1,0,0));
            if(pilot){
                call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(pilot,1);
                call<SET_DRIVER_ABILITY>(pilot,bits(1.0f));
                call<SET_DRIVER_AGGRESSIVENESS>(pilot,bits(1.0f));
            }
            call<MODIFY_VEHICLE_TOP_SPEED>(heli,bits(80.0f));
        }
    }
    for(int j=0;n&&j<2;++j){ // heli polisi di kiri dan kanan, beda tinggi
        const float x=terpakai[0].x+(j?30.0f:-30.0f),z=terpakai[0].z+(j?60.0f:30.0f);
        heliPol[j]=int(call<CREATE_VEHICLE>(HELIPOL,bits(x),bits(terpakai[0].y),bits(z),bits(arahAwal),0,0));
        if(!heliPol[j])continue;
        call<SET_ENTITY_INVINCIBLE>(heliPol[j],1);
        call<SET_VEHICLE_ENGINE_ON>(heliPol[j],1,1,0);
        call<SET_HELI_BLADES_FULL_SPEED>(heliPol[j]);
        pilotPol[j]=int(call<CREATE_PED_INSIDE_VEHICLE>(heliPol[j],4,COP,-1,0,0));
        gunPol[j]=int(call<CREATE_PED_INSIDE_VEHICLE>(heliPol[j],4,COP,1,0,0));
        if(pilotPol[j])call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(pilotPol[j],1);
        if(gunPol[j]){
            call<GIVE_WEAPON_TO_PED>(gunPol[j],SENAPAN,9999,0,1);
            call<SET_PED_ACCURACY>(gunPol[j],60);
            call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(gunPol[j],1);
        }
        const int b=int(call<ADD_BLIP_FOR_ENTITY>(heliPol[j]));
        if(b){call<SET_BLIP_SPRITE>(b,43);call<SET_BLIP_COLOUR>(b,3);beriNama(b,"Heli Polisi");}
    }
    batas=1+int(now%3); ledakTerakhir=now;
    const uint32_t semua[]={POLISI,SOPIR,COP,HELI,HELIPOL};
    for(uint32_t m:semua)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    for(int i=0;i<BALAP;++i)call<SET_MODEL_AS_NO_LONGER_NEEDED>(SUPER[i]);
    for(int i=0;i<JUMLAH;++i)if(mobil[i]){aktif=true;mulai=now;break;}
}

// Polisi memilih pembalap yang masih hidup, mengejar, lalu menembak.
// Pilot "ahli": lihat 70 m ke depan, kalau ada halangan naik dulu lalu turun lagi.
static uint32_t amanSejak=0,cekHalang=0;
static bool terhalang(const V3& a,const V3& b){
    static int kenaSinar,entitas; static uint64_t ujung[3],normal[3]; kenaSinar=0;
    const int h=int(call<START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),17,heli,7));
    call<GET_SHAPE_TEST_RESULT>(h,ptr(&kenaSinar),ptr(ujung),ptr(normal),ptr(&entitas));
    return kenaSinar!=0;
}
static void hindari(uint32_t now){
    if(now-cekHalang<500)return; cekHalang=now;
    if(!hidup(heli)||!hidup(pilot)||sasaranHeli<0||!hidup(sopir[sasaranHeli]))return;
    const V3 a=posisi(heli);
    call<GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS>(heli,bits(0.0f),bits(70.0f),bits(0.0f));
    const V3 depan=hasil(); const V3 bawah={depan.x,depan.y,depan.z-7.0f};
    float baru=tinggiHeli;
    if(terhalang(a,depan)||terhalang(a,bawah)){baru=tinggiHeli<40.0f?40.0f:60.0f;amanSejak=now;}
    else if(now-amanSejak>8000)baru=18.0f;
    if(baru==tinggiHeli)return;
    tinggiHeli=baru;
    call<TASK_HELI_CHASE>(pilot,sopir[sasaranHeli],bits(0.0f),bits(-12.0f),bits(tinggiHeli));
}

static void serang(const V3& pemain,uint32_t now){
    bool ditembaki[BALAP]={};
    for(int i=0;i<BALAP;++i)sumber[i]=0;
    for(int j=0;j<2;++j){
        const int c=BALAP+j;
        if(!hidup(sopir[c])||!hidup(mobil[c]))continue;
        int t=sasaran[j];
        if(t<0||!hidup(mobil[t])){
            t=-1;
            for(int k=0;k<BALAP;++k){const int i=(j+k)%BALAP; if(hidup(mobil[i])&&hidup(sopir[i])){t=i;break;}}
            sasaran[j]=t;
            if(t<0)continue;
            call<TASK_VEHICLE_CHASE>(sopir[c],sopir[t]);
            if(hidup(penembak[j]))
                call<TASK_DRIVE_BY>(penembak[j],sopir[t],mobil[t],bits(0.0f),bits(0.0f),bits(0.0f),bits(100.0f),80,0,POLA);
        }
        if(hidup(penembak[j])&&jarak2(posisi(mobil[c]),posisi(mobil[t]))<45.0f*45.0f){ditembaki[t]=true;sumber[t]=mobil[c];}
    }
    // Heli pribadi membuntuti pembalap terdepan.
    if(hidup(heli)&&hidup(pilot)){
        int t=-1; float skor=-1e12f;
        for(int i=0;i<BALAP;++i){
            if(!hidup(mobil[i])||!hidup(sopir[i]))continue;
            const V3 m=posisi(mobil[i]); const float* c=titikRute(tahap[i]);
            const float s=tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
            if(s>skor){skor=s;t=i;}
        }
        // Ganti sasaran paling cepat tiap 8 detik supaya kamera tidak loncat-loncat.
        const bool hilang=sasaranHeli<0||!hidup(mobil[sasaranHeli]);
        if(t>=0&&t!=sasaranHeli&&(hilang||now-gantiHeli>20000)){
            sasaranHeli=t; gantiHeli=now;
            call<TASK_HELI_CHASE>(pilot,sopir[t],bits(0.0f),bits(-12.0f),bits(tinggiHeli));
        }
    }
    // Dua heli polisi mengejar pembalap berbeda dan menembak dari udara.
    for(int j=0;j<2;++j){
        if(!hidup(heliPol[j])||!hidup(pilotPol[j]))continue;
        int t=sasaranPol[j];
        if(t<0||!hidup(mobil[t])){
            t=-1;
            for(int k=0;k<BALAP;++k){const int i=(j*3+2+k)%BALAP; if(hidup(mobil[i])&&hidup(sopir[i])){t=i;break;}}
            sasaranPol[j]=t;
            if(t<0)continue;
            call<TASK_HELI_CHASE>(pilotPol[j],sopir[t],bits(j?25.0f:-25.0f),bits(-20.0f),bits(j?55.0f:30.0f));
            if(hidup(gunPol[j]))
                call<TASK_DRIVE_BY>(gunPol[j],sopir[t],mobil[t],bits(0.0f),bits(0.0f),bits(0.0f),bits(150.0f),80,0,POLA);
        }
        if(hidup(gunPol[j])&&jarak2(posisi(heliPol[j]),posisi(mobil[t]))<100.0f*100.0f){ditembaki[t]=true;sumber[t]=heliPol[j];}
    }
    // Ditembaki dari dekat selama 6 detik (total) = meledak.
    for(int i=0;i<BALAP;++i){
        if(!ditembaki[i]||meledak>=batas||now-ledakTerakhir<15000){sumber[i]=0;continue;}
        // Mesin dipanaskan bertahap: berasap, terbakar, lalu meledak.
        ++kena[i];
        if(kena[i]==2)call<SET_VEHICLE_ENGINE_HEALTH>(mobil[i],bits(300.0f));
        if(kena[i]==4){call<SET_VEHICLE_ENGINE_HEALTH>(mobil[i],bits(100.0f));call<START_ENTITY_FIRE>(mobil[i]);}
        if(kena[i]<6)continue;
        if(jarak2(posisi(mobil[i]),pemain)<15.0f*15.0f)continue; // jangan ledakkan di dekat pemain
        call<SET_ENTITY_INVINCIBLE>(mobil[i],0);
        call<EXPLODE_VEHICLE>(mobil[i],1,0);
        ++meledak; ledakTerakhir=now;
        if(blip[i]&&ya(call<DOES_BLIP_EXIST>(blip[i])))call<REMOVE_BLIP>(ptr(&blip[i]));
        blip[i]=0;
    }
}

// Sinar merah pemanas mesin, digambar tiap frame.
static void gambarSinar(){
    for(int i=0;i<BALAP;++i){
        if(!sumber[i]||!hidup(sumber[i])||!hidup(mobil[i]))continue;
        const V3 a=posisi(sumber[i]),b=posisi(mobil[i]);
        call<DRAW_LINE>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),255,40,0,255);
    }
}

// Kamera film: nempel di mobil pembalap (halus), ganti sudut tiap 6 detik.
static void kameraFilm(uint32_t now){
    const bool ada=aktor>=0&&mobil[aktor]&&ya(call<DOES_ENTITY_EXIST>(mobil[aktor]));
    if(kamera&&ada&&now-gantiBidikan<6000)return;
    // Utamakan mobil yang sedang dipanaskan polisi, kalau tidak ikuti yang disorot heli.
    int t=-1;
    for(int i=0;i<BALAP&&t<0;++i)if(sumber[i]&&hidup(mobil[i]))t=i;
    if(t<0&&sasaranHeli>=0&&hidup(mobil[sasaranHeli]))t=sasaranHeli;
    for(int i=0;i<BALAP&&t<0;++i)if(hidup(mobil[i]))t=i;
    if(t<0)return;
    // {kanan, depan, atas, lensa}: samping rendah, depan, drone, belakang.
    static const float SUDUT[4][4]={{4.0f,1.0f,0.7f,50},{1.5f,8.0f,1.2f,40},{0.0f,-14.0f,9.0f,55},{-1.5f,-6.5f,1.6f,60}};
    const float* k=SUDUT[bidikan++%4];
    const bool baru=!kamera;
    if(baru)kamera=int(call<CREATE_CAM>(ptr("DEFAULT_SCRIPTED_CAMERA"),1));
    if(!kamera)return;
    call<ATTACH_CAM_TO_ENTITY>(kamera,mobil[t],bits(k[0]),bits(k[1]),bits(k[2]),1);
    call<POINT_CAM_AT_ENTITY>(kamera,mobil[t],bits(0.0f),bits(0.0f),bits(0.3f),1);
    call<SET_CAM_FOV>(kamera,bits(k[3]));
    call<SET_FOCUS_ENTITY>(mobil[t]);
    if(baru){call<SET_CAM_ACTIVE>(kamera,1);call<RENDER_SCRIPT_CAMS>(1,1,800,1,0,0);}
    aktor=t; gantiBidikan=now;
}

static bool init(){return engine==1611||engine==1730;}
static void tick(uint32_t now){
    // E / D-pad kanan: heli, mobil polisi, turun. G / D-pad kiri: kamera film.
    if(aktif&&ya(call<IS_CONTROL_JUST_PRESSED>(0,47)))tombolFilm();
    if(aktif&&ya(call<IS_CONTROL_JUST_PRESSED>(0,51))){gantiKamera();}
    if(aktif){gambarSinar();hindari(now);}
    if(film)kameraFilm(now);
    if(now-cek<1000)return; cek=now;
    const int p=ped(); if(!p)return;
    if(nonton&&(!hidup(tumpangan)||!ya(call<IS_PED_IN_VEHICLE>(p,tumpangan,0))))turun();
    rawatTanda();
    call<GET_ENTITY_COORDS>(p,1); const V3 v=hasil();
    if(aktif){
        serang(v,now);
        // Pindah ke titik rute berikutnya; yang pertama sampai ujung rute menang.
        for(int i=0;i<BALAP&&!menangPada;++i){
            if(!hidup(mobil[i])||!hidup(sopir[i]))continue;
            const bool ujung=tahap[i]==nRute-1; const float r=ujung?80.0f:200.0f;
            const float* c=titikRute(tahap[i]);
            const V3 m=posisi(mobil[i]); const float dx=m.x-c[0],dy=m.y-c[1];
            if(dx*dx+dy*dy>r*r)continue;
            if(!ujung){
                const float* b=titikRute(++tahap[i]);
                call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir[i],mobil[i],bits(b[0]),bits(b[1]),bits(b[2]),bits(NGEBUT),786468,bits(20.0f));
                continue;
            }
            menangPada=now;
            if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],2);beriNama(blip[i],"Pemenang");}
        }
        if(menangPada){if(now-menangPada>15000){lepas();berikut=now+60000;}return;}
        // Selesai setelah 2 menit, atau pembalap hancur/jauh semua.
        bool dekat=false;
        for(int i=0;i<BALAP;++i){
            if(!hidup(mobil[i]))continue;
            call<GET_ENTITY_COORDS>(mobil[i],1); const V3 m=hasil();
            const float dx=m.x-v.x,dy=m.y-v.y;
            if(dx*dx+dy*dy<900.0f*900.0f)dekat=true;
        }
        if(!dekat||now-mulai>2700000){lepas();berikut=now+60000;}
        return;
    }
    if(now<berikut)return;
    const int jam=int(call<GET_CLOCK_HOURS>());
    if(jam<20&&jam>=4)return; // hanya malam
    bool diTitik=false;
    for(const auto& t:TITIK){const float dx=v.x-t[0],dy=v.y-t[1]; if(dx*dx+dy*dy<250.0f*250.0f)diTitik=true;}
    if(!diTitik&&!diTol(v))return;
    munculkan(p,v,now,diTitik);
}
D4_PLUGIN_V2(init,tick,0,BEGIN_TEXT_COMMAND_SET_BLIP_NAME,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_SET_BLIP_NAME,
    DOES_BLIP_EXIST,ADD_BLIP_FOR_COORD,ADD_BLIP_FOR_ENTITY,SET_BLIP_SPRITE,SET_BLIP_COLOUR,SET_BLIP_AS_SHORT_RANGE,REMOVE_BLIP,PLAYER_PED_ID,GET_ENTITY_COORDS,GET_VEHICLE_NODE_PROPERTIES,GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,
    REQUEST_MODEL,HAS_MODEL_LOADED,SET_MODEL_AS_NO_LONGER_NEEDED,DOES_ENTITY_EXIST,SET_PED_AS_NO_LONGER_NEEDED,
    SET_VEHICLE_AS_NO_LONGER_NEEDED,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,CREATE_VEHICLE,CREATE_PED_INSIDE_VEHICLE,
    SET_VEHICLE_ENGINE_ON,SET_VEHICLE_FORWARD_SPEED,SET_DRIVER_ABILITY,SET_DRIVER_AGGRESSIVENESS,
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,TASK_VEHICLE_DRIVE_WANDER,SET_VEHICLE_SIREN,TASK_VEHICLE_CHASE,GET_CLOCK_HOURS,
    IS_ENTITY_DEAD,GIVE_WEAPON_TO_PED,SET_PED_ACCURACY,TASK_DRIVE_BY,EXPLODE_VEHICLE,
    MODIFY_VEHICLE_TOP_SPEED,TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE,
    SET_ENTITY_INVINCIBLE,SET_HELI_BLADES_FULL_SPEED,TASK_HELI_CHASE,
    START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE,GET_SHAPE_TEST_RESULT,
    CREATE_CAM,DESTROY_CAM,RENDER_SCRIPT_CAMS,ATTACH_CAM_TO_ENTITY,POINT_CAM_AT_ENTITY,SET_CAM_FOV,SET_CAM_ACTIVE,SET_FOCUS_ENTITY,CLEAR_FOCUS,SET_VEHICLE_ENGINE_HEALTH,START_ENTITY_FIRE,DRAW_LINE,
    IS_CONTROL_JUST_PRESSED,SET_ENTITY_COORDS,SET_PED_INTO_VEHICLE,IS_PED_IN_ANY_VEHICLE,GET_VEHICLE_PED_IS_IN,IS_PED_IN_VEHICLE)
