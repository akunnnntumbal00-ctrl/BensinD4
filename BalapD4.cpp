// BalapD4 - taruhan balap liar: 10 supercar, 2 putaran, dikejar polisi.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static const int BALAP=10,POL=5,HP=3,TARUHAN=2500,HADIAH=25000,JUMLAH=BALAP+POL;
static constexpr uint32_t SUPER[BALAP]={joaat("zentorno"),joaat("adder"),joaat("t20"),joaat("turismor"),joaat("osiris"),
    joaat("entityxf"),joaat("cheetah"),joaat("infernus"),joaat("vacca"),joaat("bullet")};
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01"),
    HELIPOL=joaat("polmav"),SMG=joaat("weapon_microsmg"),SENAPAN=joaat("weapon_carbinerifle"),
    POLA=joaat("firing_pattern_full_auto");
static constexpr float NGEBUT=300.0f/3.6f;
// Rute keliling map. Titik 0 = start sekaligus finis. Koordinat perkiraan.
static const float RUTE[][3]={{-410,-495,25},{-2200,-350,13},{-3030,150,11},{-2550,2300,32},{-2200,4300,48},
    {-200,6250,31},{1500,6450,22},{2700,4800,44},{2450,2900,41},{1700,1350,87},{2550,400,108},{820,-1200,45}};
static const int N_RUTE=int(sizeof(RUTE)/sizeof(RUTE[0])),TOTAL=2*N_RUTE; // 2 putaran
static const float* titik(int k){return RUTE[(k+1)%N_RUTE];}

static int mobil[JUMLAH],sopir[JUMLAH],blip[JUMLAH],tahap[BALAP],kena[BALAP],sumber[BALAP];
static int penembak[POL],sasaran[POL];
static int heli[HP],pilot[HP],gunner[HP],bidik[HP];
static uint32_t pindah[JUMLAH],mulai=0,berikut=0,cek=0,ledakTerakhir=0,menangPada=0;
static bool aktif=false,berhenti=false;
static int tanda=0;
// Taruhan & nonton
static const char* const NAMA[BALAP]={"Rizky Kabut","Bayu Fatamorgana","Jaka Bayangan","Dimas Mimpi","Raka Halu",
    "Sinta Pelangi","Gilang Petir","Nara Siluman","Tono Awan","Dewi Ilusi"};
enum Fase{SANTAI,MENU,HITUNG,BALAPAN};
static Fase fase=SANTAI;
static int bandar=0,pilihan=0,jagoan=-1,nonton=-1,mobilPemain=0;
static uint32_t waktuGo=0,matiSejak=0,pesanSampai=0;
static const char* pesan="";
static bool polisiJalan=false;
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

// ---------- Tampilan ----------
static void tulis(const char* t,float x,float y,float skala,int r,int g,int b){
    call<SET_TEXT_FONT>(4);call<SET_TEXT_SCALE>(bits(0.0f),bits(skala));
    call<SET_TEXT_COLOUR>(r,g,b,255);call<SET_TEXT_OUTLINE>();
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(t));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x),bits(y));
}
static void info(const char* t,uint32_t now){pesan=t;pesanSampai=now+5000;}
static bool balapHidup(int i){return hidup(mobil[i])&&hidup(sopir[i]);}
// Daftar nama di samping minimap: putih/kuning = hidup, merah = mati.
static void daftarNama(){
    for(int i=0;i<BALAP;++i){
        const float y=0.72f+i*0.026f;
        const bool hidupKah=fase==MENU||balapHidup(i);
        const bool sorot=fase==MENU?i==pilihan:i==nonton;
        tulis(NAMA[i],0.175f,y,0.33f,hidupKah?255:230,hidupKah?255:40,hidupKah?(sorot?0:255):40);
        if(!hidupKah)tulis("MATI",0.285f,y,0.33f,230,40,40);
        else if(sorot)tulis(fase==MENU?"<":"TONTON",0.285f,y,0.33f,255,255,0);
        if(i==jagoan)tulis("$",0.165f,y,0.33f,80,255,80);
    }
}
// ---------- Uang ----------
static uint32_t statUang(){
    const uint32_t m=uint32_t(call<GET_ENTITY_MODEL>(ped()));
    if(m==joaat("player_zero"))return joaat("sp0_total_cash");
    if(m==joaat("player_one"))return joaat("sp1_total_cash");
    if(m==joaat("player_two"))return joaat("sp2_total_cash");
    return 0;
}
static int uang(){
    static int n; n=0; const uint32_t s=statUang();
    if(s)call<STAT_GET_INT>(s,ptr(&n),-1);
    return n;
}
static void ubahUang(int selisih){
    const uint32_t s=statUang(); if(s)call<STAT_SET_INT>(s,uang()+selisih,1);
}
// ---------- Nonton sebagai penumpang ----------
static void turun(){
    if(nonton<0)return;
    nonton=-1;
    const int p=ped(); if(!p)return;
    call<SET_ENTITY_COORDS>(p,bits(asal.x),bits(asal.y),bits(asal.z),0,0,0,0);
    if(ada(mobilPemain))call<SET_PED_INTO_VEHICLE>(p,mobilPemain,-1);
    mobilPemain=0; kebal(p,0);
}
static void tonton(int mulaiDari,int arah){
    const int p=ped(); if(!p)return;
    for(int k=0;k<BALAP;++k){
        const int i=((mulaiDari+arah*k)%BALAP+BALAP)%BALAP;
        if(!balapHidup(i))continue;
        if(nonton<0){
            asal=posisi(p);
            mobilPemain=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):0;
            kebal(p,1);
        }
        call<SET_PED_INTO_VEHICLE>(p,mobil[i],0); // kursi penumpang depan
        nonton=i; matiSejak=0; return;
    }
    turun();
}

// ---------- Balapan ----------
static void lepas(){
    turun(); fase=SANTAI; jagoan=-1; polisiJalan=false;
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
    for(int j=0;j<HP;++j){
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
static bool muatSemua(){
    bool siap=true;
    for(uint32_t m:SUPER)siap&=muat(m);
    const uint32_t lain[]={POLISI,SOPIR,COP,HELIPOL};
    for(uint32_t m:lain)siap&=muat(m);
    return siap;
}
// Semua mobil muncul di belakang bandar dalam keadaan diam.
static bool munculkan(){
    V3 terpakai[JUMLAH]; int n=0,langkah=0,jadi=0;
    for(int i=0;i<JUMLAH;++i){
        V3 pos; float arah=0; bool dapat=false;
        while(!dapat&&langkah<100){
            if(!titikJalan(offset(bandar,-6.0f,-12.0f*langkah++,0),pos,arah))continue;
            dapat=true;
            for(int k=0;k<n;++k)if(jarak2(pos,terpakai[k])<10.0f*10.0f)dapat=false;
        }
        if(!dapat)break;
        terpakai[n++]=pos;
        const bool polisi=i>=BALAP;
        mobil[i]=buatKendaraan(polisi?POLISI:SUPER[i],pos,arah);
        if(!mobil[i])continue;
        call<FREEZE_ENTITY_POSITION>(mobil[i],1);
        sopir[i]=orang(mobil[i],polisi?COP:SOPIR,-1);
        if(!sopir[i])continue;
        kebal(sopir[i],1);
        call<MODIFY_VEHICLE_TOP_SPEED>(mobil[i],bits(polisi?80.0f:60.0f));
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],polisi?3:1);beriNama(blip[i],polisi?"Polisi":NAMA[i]);}
        if(!polisi){tahap[i]=0;kena[i]=sumber[i]=0;++jadi;}
        else{const int j=i-BALAP;sasaran[j]=-1;penembak[j]=orang(mobil[i],COP,1);senjata(penembak[j],SMG);}
    }
    return jadi>=2;
}
// 10 detik setelah start: mobil polisi jalan, heli polisi datang.
static void mulaiKejar(uint32_t now){
    polisiJalan=true; ledakTerakhir=now;
    for(int i=BALAP;i<JUMLAH;++i){
        if(!ada(mobil[i]))continue;
        call<FREEZE_ENTITY_POSITION>(mobil[i],0);
        call<SET_VEHICLE_SIREN>(mobil[i],1);
    }
    const V3 p=offset(bandar,0,-60.0f,0);
    for(int j=0;j<HP;++j){
        heli[j]=buatKendaraan(HELIPOL,{p.x+(j-1)*30.0f,p.y,p.z+40.0f+j*20.0f},0);
        if(!heli[j])continue;
        call<SET_HELI_BLADES_FULL_SPEED>(heli[j]);
        call<MODIFY_VEHICLE_TOP_SPEED>(heli[j],bits(80.0f));
        pilot[j]=orang(heli[j],COP,-1); kebal(pilot[j],1); bidik[j]=-1;
        gunner[j]=orang(heli[j],COP,1); senjata(gunner[j],SENAPAN);
    }
    for(uint32_t m:SUPER)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    const uint32_t lain[]={POLISI,COP,HELIPOL}; // SOPIR tetap untuk bandar
    for(uint32_t m:lain)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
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
    for(int j=0;j<HP;++j){
        if(!hidup(heli[j])||!hidup(pilot[j]))continue;
        int t=bidik[j];
        if(t<0||!hidup(mobil[t])){
            t=-1;
            for(int k=0;k<BALAP;++k){const int i=(j*3+1+k)%BALAP;if(hidup(mobil[i])){t=i;break;}}
            bidik[j]=t; if(t<0)continue;
            call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits((j-1)*20.0f),bits(-15.0f),bits(30.0f+j*15.0f));
            tembak(gunner[j],t);
        }
        const V3 h=posisi(heli[j]),m=posisi(mobil[t]);
        if(jarak2(h,m)>400.0f*400.0f){
            call<SET_ENTITY_COORDS>(heli[j],bits(m.x+(j-1)*20.0f),bits(m.y),bits(m.z+30.0f+j*10.0f),0,0,0,0);
            call<SET_HELI_BLADES_FULL_SPEED>(heli[j]);
        }else if(jarak2(h,m)<100.0f*100.0f){diserang[t]=true;sumber[t]=heli[j];}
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

// Bandar taruhan berdiri di bendera start.
static void rawatBandar(const V3& v){
    const float dx=v.x-RUTE[0][0],dy=v.y-RUTE[0][1],d=dx*dx+dy*dy;
    if(ada(bandar)){
        if(fase==SANTAI&&d>400.0f*400.0f){call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&bandar));bandar=0;}
        return;
    }
    bandar=0;
    V3 p; float arah;
    if(d>150.0f*150.0f||!muat(SOPIR)||!titikJalan({RUTE[0][0],RUTE[0][1],RUTE[0][2]},p,arah))return;
    bandar=int(call<CREATE_PED>(4,SOPIR,bits(p.x),bits(p.y),bits(p.z),bits(arah),0,0));
    if(!bandar)return;
    kebal(bandar,1);call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(bandar,1);
    call<FREEZE_ENTITY_POSITION>(bandar,1);
    if(tanda&&ya(call<DOES_BLIP_EXIST>(tanda)))call<REMOVE_BLIP>(ptr(&tanda));
    tanda=int(call<ADD_BLIP_FOR_COORD>(bits(p.x),bits(p.y),bits(p.z)));
    if(tanda){call<SET_BLIP_SPRITE>(tanda,38);call<SET_BLIP_COLOUR>(tanda,5);beriNama(tanda,"Start / Finis Balap Liar");}
}
static void kontrol(uint32_t now){
    const int p=ped(); if(!p)return;
    const bool dekat=fase==SANTAI&&ada(bandar)&&jarak2(posisi(p),posisi(bandar))<8.0f*8.0f;
    if(fase==SANTAI&&!dekat)return;
    // D-pad: atas, bawah, kiri, kanan. Fungsi bawaan game dimatikan.
    const int T[4]={27,19,47,51}; bool t[4];
    for(int i=0;i<4;++i){
        call<DISABLE_CONTROL_ACTION>(0,T[i],1);
        t[i]=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,T[i]));
    }
    const bool atas=t[0],bawah=t[1],kiri=t[2],kanan=t[3];
    if(fase==SANTAI){
        if(now<berikut)return;
        tulis("D-pad kanan: pasang taruhan $2500",0.35f,0.12f,0.45f,255,255,255);
        muatSemua();
        if(kanan){fase=MENU;pilihan=0;}
        return;
    }
    if(fase==MENU){
        tulis("Atas/bawah: pilih. Kanan: bayar $2500. Kiri: batal",0.28f,0.12f,0.45f,255,255,255);
        const bool siap=muatSemua();
        if(atas)pilihan=(pilihan+BALAP-1)%BALAP;
        if(bawah)pilihan=(pilihan+1)%BALAP;
        if(kiri||!ada(bandar)||jarak2(posisi(p),posisi(bandar))>20.0f*20.0f){fase=SANTAI;return;}
        if(!kanan||!siap)return;
        if(!statUang()){info("Taruhan hanya bisa dengan Michael, Franklin, atau Trevor",now);return;}
        if(uang()<TARUHAN){info("Uang kamu kurang",now);return;}
        if(!munculkan()){lepas();info("Gagal memunculkan mobil, uang tidak dipotong",now);return;}
        ubahUang(-TARUHAN); jagoan=pilihan; fase=HITUNG; waktuGo=now+5000; menangPada=0; berhenti=false;
        call<TASK_START_SCENARIO_IN_PLACE>(bandar,ptr("WORLD_HUMAN_CHEERING"),0,1);
        return;
    }
    // Nonton (HITUNG dan BALAPAN)
    tulis("D-pad kiri/kanan: ganti pembalap. Atas: berhenti nonton",0.28f,0.04f,0.35f,255,255,255);
    if(atas){turun();return;}
    if(kanan)tonton(nonton<0?jagoan:nonton+1,1);
    if(kiri)tonton(nonton<0?jagoan:nonton-1,-1);
    if(nonton>=0&&!balapHidup(nonton)){ // lihat ledakan 3 detik, lalu pindah
        if(!matiSejak)matiSejak=now;
        else if(now-matiSejak>3000)tonton(nonton+1,1);
    }
}
static void hitungMundur(uint32_t now){
    static const char* const ANGKA[6]={"GO!","1","2","3","4","5"};
    if(fase==HITUNG){
        const int sisa=now<waktuGo?int((waktuGo-now+999)/1000):0;
        tulis(ANGKA[sisa>5?5:sisa],0.48f,0.3f,1.6f,255,220,0);
        if(sisa)return;
        fase=BALAPAN; aktif=true; mulai=now;
        for(int i=0;i<BALAP;++i){
            if(!balapHidup(i))continue;
            call<FREEZE_ENTITY_POSITION>(mobil[i],0);
            call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(20.0f));
            jalankan(i);
        }
    }else if(now-waktuGo<1500)tulis("GO!",0.47f,0.3f,1.6f,80,255,80);
}

static bool init(){return engine==1611||engine==1730;}
static void balapan(uint32_t now){
    if(!polisiJalan&&now-mulai>=10000)mulaiKejar(now);
    int sisa=0;
    for(int i=0;i<BALAP;++i)if(balapHidup(i))++sisa;
    if(polisiJalan&&!berhenti){if(sisa<=1)hentikanPolisi();else kejar(now);}
    for(int i=0;i<BALAP&&!menangPada;++i){
        if(!balapHidup(i))continue;
        const bool ujung=tahap[i]==TOTAL-1; const float r=ujung?80.0f:200.0f;
        const float* c=titik(tahap[i]); const V3 m=posisi(mobil[i]);
        if((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1])>r*r)continue;
        if(!ujung){++tahap[i];jalankan(i);continue;}
        menangPada=now;
        if(i==jagoan){ubahUang(HADIAH);info("Jagoanmu menang! Kamu dapat $25000",now);}
        else info("Jagoanmu kalah. Taruhan hangus",now);
        if(blip[i])call<SET_BLIP_COLOUR>(blip[i],2);
        if(!berhenti)hentikanPolisi();
    }
    const bool batal=!menangPada&&(!sisa||now-mulai>2700000);
    if(batal){ubahUang(TARUHAN);info("Balapan batal, taruhan dikembalikan",now);}
    if(batal||(menangPada&&now-menangPada>15000)){lepas();berikut=now+60000;}
}
static void tick(uint32_t now){
    kontrol(now); // tiap frame
    if(fase!=SANTAI)daftarNama();
    if(fase==HITUNG||fase==BALAPAN){hitungMundur(now);gambarSinar();}
    if(now<pesanSampai)tulis(pesan,0.3f,0.18f,0.5f,255,220,0);
    if(now-cek<1000)return;
    cek=now;
    const int p=ped(); if(!p)return;
    rawatTanda();
    rawatBandar(posisi(p));
    if(fase==BALAPAN)balapan(now);
}
D4_PLUGIN_V2(init,tick,0,
    GET_ENTITY_COORDS,DOES_ENTITY_EXIST,IS_ENTITY_DEAD,REQUEST_MODEL,HAS_MODEL_LOADED,
    SET_ENTITY_INVINCIBLE,BEGIN_TEXT_COMMAND_SET_BLIP_NAME,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_SET_BLIP_NAME,DOES_BLIP_EXIST,
    REMOVE_BLIP,GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,
    SET_BLIP_COLOUR,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,SET_TEXT_OUTLINE,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,END_TEXT_COMMAND_DISPLAY_TEXT,GET_ENTITY_MODEL,STAT_GET_INT,STAT_SET_INT,
    SET_ENTITY_COORDS,SET_PED_INTO_VEHICLE,IS_PED_IN_ANY_VEHICLE,GET_VEHICLE_PED_IS_IN,SET_PED_AS_NO_LONGER_NEEDED,
    SET_VEHICLE_AS_NO_LONGER_NEEDED,TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE,CREATE_PED_INSIDE_VEHICLE,SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,SET_DRIVER_ABILITY,
    SET_DRIVER_AGGRESSIVENESS,GIVE_WEAPON_TO_PED,SET_PED_ACCURACY,CREATE_VEHICLE,SET_ENTITY_AS_MISSION_ENTITY,
    SET_VEHICLE_ENGINE_ON,FREEZE_ENTITY_POSITION,MODIFY_VEHICLE_TOP_SPEED,ADD_BLIP_FOR_ENTITY,SET_VEHICLE_SIREN,
    SET_HELI_BLADES_FULL_SPEED,TASK_DRIVE_BY,CLEAR_PED_TASKS,TASK_VEHICLE_DRIVE_WANDER,TASK_HELI_CHASE,
    TASK_VEHICLE_CHASE,SET_ENTITY_HEADING,SET_VEHICLE_FORWARD_SPEED,SET_VEHICLE_ENGINE_HEALTH,START_ENTITY_FIRE,
    EXPLODE_VEHICLE,DRAW_LINE,CREATE_PED,DISABLE_CONTROL_ACTION,IS_DISABLED_CONTROL_JUST_PRESSED,
    TASK_START_SCENARIO_IN_PLACE,SET_MODEL_AS_NO_LONGER_NEEDED,PLAYER_PED_ID)
