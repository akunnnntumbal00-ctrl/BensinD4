// BalapD4 - 20 supercar, bertahan sampai tersisa satu, plus taruhan dan lelang.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static const int BALAP=20,POL=18,HP=8,TARUHAN=2500,HADIAH=25000,JUMLAH=BALAP+POL;
static constexpr uint32_t SUPER[BALAP]={joaat("torero2"),joaat("ignus"),joaat("zeno"),joaat("champion"),joaat("furia"),
    joaat("tigon"),joaat("krieger"),joaat("emerus"),joaat("thrax"),joaat("zorrusso"),
    joaat("s80"),joaat("deveste"),joaat("tezeract"),joaat("tyrant"),joaat("taipan"),
    joaat("visione"),joaat("autarch"),joaat("sc1"),joaat("xa21"),joaat("vagner")};
static constexpr uint32_t VAN=joaat("pbus");
// Harga lelang (mobil bekas balapan), urut sama dengan SUPER.
static const int HARGA[BALAP]={250000,350000,770000,175000,680000,280000,230000,155000,85000,55000,
    52000,610000,560000,390000,940000,500000,460000,415000,310000,690000};
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01"),
    HELIPOL=joaat("polmav"),SMG=joaat("weapon_microsmg"),SENAPAN=joaat("weapon_carbinerifle"),
    POLA=joaat("firing_pattern_full_auto"),ROKET=joaat("weapon_rpg"),SUV=joaat("sheriff2"),MOTOR=joaat("policeb"),DURI=joaat("p_ld_stinger_s");
// 0-7 patroli, 8-13 SUV, 14-17 motor. Ditambah 8 heli.
static constexpr uint32_t PISTOL=joaat("weapon_combatpistol");
static bool siaga[POL];                      // menunggu di depan
static uint32_t tembakPol[POL],tembakHeli[HP],ledakRoket=0;
static int roket[HP],kenaRoket[BALAP];
static uint32_t jenisPolisi(int j){return j<8?POLISI:j<14?SUV:MOTOR;}
static constexpr float NGEBUT=300.0f/3.6f;
// Rute keliling map. Titik 0 = start sekaligus finis. Koordinat perkiraan.
static const float RUTE[][3]={{-410,-495,25},{-2200,-350,13},{-3030,150,11},{-2550,2300,32},{-2200,4300,48},
    {-200,6250,31},{1500,6450,22},{2700,4800,44},{2450,2900,41},{1700,1350,87},{2550,400,108},{820,-1200,45}};
static const int N_RUTE=int(sizeof(RUTE)/sizeof(RUTE[0])); 
static const float* titik(int k){return RUTE[(k+1)%N_RUTE];}

static int mobil[JUMLAH],sopir[JUMLAH],blip[JUMLAH],tahap[BALAP],kena[BALAP],sumber[BALAP];
static int penembak[POL],sasaran[POL];
static int heli[HP],pilot[HP],gunner[HP],bidik[HP];
static uint32_t pindah[JUMLAH],mulai=0,berikut=0,cek=0,ledakTerakhir=0,menangPada=0;
static bool aktif=false,berhenti=false;
static int tanda=0;
struct V3{float x,y,z;};
// Taruhan & nonton
static const char* const NAMA[BALAP]={"Zarko Velmir","Aurel Kavasta","Nikos Drevanne","Ilya Sorovik","Tavian Orlo",
    "Kaelo Marindu","Renzo Valtieri","Osric Vandhel","Mirae Solunda","Dario Quesvel","Yusra Almazir","Bjorn Kaldvik",
    "Lucan Ferrose","Anzu Hiraveld","Sevka Dunarov","Teodor Wyndmar","Ravi Azhkent","Elio Castamar","Freya Nordlun","Jax Obrennan"};
enum Fase{SANTAI,MENU,HITUNG,BALAPAN};
static Fase fase=SANTAI;
static int bandar=0,pilihan=0,jagoan=-1,nonton=-1,mobilPemain=0;
static uint32_t waktuGo=0,matiSejak=0,pesanSampai=0;
static const char* pesan="";
static bool polisiJalan=false,ledakBerikut=false;
static int status[BALAP],sisaElim=0,sisaLedak=0,van=0,sopirVan=0; // status: 0 balapan, 1 menyerah, 2 angkat tangan, 3 meledak
static uint32_t waktuSerah[BALAP],satuSejak=0;
static int lelang[BALAP],arahLelang=0; static int stok[BALAP]; // 0 kosong, 1 sitaan, 2 bangkai

static int blipLelang=0; static bool diam[BALAP]; // mobil asli yang masih dibekukan di lot
static const float SITA[3]={855.0f,-1345.0f,26.0f}; // lot La Mesa, perkiraan
static int blipSita=0,derek=0,sopirDerek=0,tahapDerek=0,bawaan=0; static uint32_t waktuDerek=0;
static const float LELANG[3]={-1336.0f,-3044.0f,13.9f}; // apron hanggar LSIA, perkiraan
static int regu=0,polRegu[3],tersangka=-1; static uint32_t waktuRegu=0; static bool reguBidik=false;
static V3 titikKeluar[BALAP];
// Polisi: pistol menembak satu ban, heli menembak roket tiap 5 detik.
static constexpr uint32_t EMP=0xDB26713Au;
static int buron=-1,penembakEmp=0; static uint32_t tembakTerakhir=0,nyalaLagi=0,sinarSampai=0;
static int mogokSementara=-1;
static int polisiMuncul=0; static uint32_t gelombangBerikut=0;
static int roketSasaran=-1; static uint32_t roketKena=0; // roket heli yang sedang meluncur
static int incar[3]={-1,-1,-1}; // 3 regu, 3 sasaran berbeda
static uint32_t terlihat[3],peringatan[BALAP],lolosSampai[BALAP];
static int duri=0,blokir[2]={-1,-1},giliran=0; static uint32_t duriHabis=0,blokirHabis=0,rintangBerikut=0;
static bool turunKeluar[BALAP]; // sudah disuruh keluar mobil
// Lelang
static const char* const PENAWAR[7]={"Bos Karta","Madam Ovi","Juragan Seto","Mister Lorne","Bu Tanti","Koh Aliong","Si Brewok"};
static int penawar[7],nPenawar=0,barang=-1,harga=0,jumlahBid=0,targetBid=0,pemegang=-1; // pemegang: -2 = pemain
static uint32_t bidBerikut=0,acak=1;
static const int PENONTON=20;
static int mc=0,penonton[PENONTON];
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
static bool balapHidup(int i){return !status[i]&&hidup(mobil[i])&&hidup(sopir[i]);}
// Daftar nama di samping minimap: putih/kuning = hidup, merah = mati.
static void daftarNama(){
    for(int i=0;i<BALAP;++i){
        const float y=0.30f+i*0.033f;
        const bool hidupKah=fase==MENU||balapHidup(i);
        const bool sorot=fase==MENU?i==pilihan:i==nonton;
        tulis(NAMA[i],0.175f,y,0.33f,hidupKah?255:230,hidupKah?255:40,hidupKah?(sorot?0:255):40);
        if(!hidupKah)tulis(status[i]==1||status[i]==2?"DITANGKAP":"MELEDAK",0.285f,y,0.33f,230,40,40);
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
static void bubarkanRegu();
static void hapusDuri();
static void bubarkanBlokir();
static void lepas(){
    turun(); bubarkanRegu(); hapusDuri(); bubarkanBlokir(); fase=SANTAI; jagoan=-1; polisiJalan=false; satuSejak=0;
    if(ada(sopirVan))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopirVan));
    if(ada(van))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&van));
    van=sopirVan=0;
    for(int i=0;i<JUMLAH;++i){
        if(i>=BALAP&&ada(mobil[i]))call<FREEZE_ENTITY_POSITION>(mobil[i],0);
        hapusBlip(blip[i]); kebal(mobil[i],0); kebal(sopir[i],0);
        if(ada(sopir[i])){
            if(i<BALAP)call<DELETE_ENTITY>(ptr(&sopir[i])); // mobilnya tetap ada
            else call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopir[i]));
        }
        if(ada(mobil[i]))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobil[i]));
        sopir[i]=mobil[i]=0;
    }
    for(int j=0;j<POL;++j){
        kebal(penembak[j],0);siaga[j]=false;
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
static void modif(int v,int i){
    static const int WARNA[10]={12,27,38,42,55,64,70,88,135,145};
    static const int NEON[5][3]={{0,255,255},{255,0,255},{0,255,60},{255,40,0},{40,80,255}};
    call<SET_VEHICLE_MOD_KIT>(v,0);
    call<SET_VEHICLE_WHEEL_TYPE>(v,7); // velg high-end
    const int slotMod[]={0,1,2,3,4,5,6,7,8,10,11,12,13,15,16,23,48};
    for(int m:slotMod){
        const int n=int(call<GET_NUM_VEHICLE_MODS>(v,m));
        if(n<=0)continue;
        const bool maks=m>=11&&m<=16; // performa selalu level tertinggi
        call<SET_VEHICLE_MOD>(v,m,maks?n-1:(i*3+m)%n,0);
    }
    call<TOGGLE_VEHICLE_MOD>(v,18,1); // turbo
    call<TOGGLE_VEHICLE_MOD>(v,22,1); // xenon
    call<SET_VEHICLE_COLOURS>(v,WARNA[i%10],WARNA[(i+3)%10]);
    for(int k=0;k<4;++k)call<SET_VEHICLE_NEON_LIGHT_ENABLED>(v,k,1);
    const int* c=NEON[i%5];
    call<SET_VEHICLE_NEON_LIGHTS_COLOUR>(v,c[0],c[1],c[2]);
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
    const uint32_t lain[]={POLISI,SOPIR,COP,HELIPOL,VAN};
    for(uint32_t m:lain)siap&=muat(m);
    return siap;
}
// Semua mobil muncul di belakang bandar dalam keadaan diam.
static bool munculkan(){
    int jadi=0;
    const float arah=real(uint32_t(call<GET_ENTITY_HEADING>(bandar)));
    for(int i=0;i<BALAP;++i){status[i]=0;kena[i]=sumber[i]=0;}
    buron=-1;mogokSementara=-1;
    for(int g=0;g<3;++g){incar[g]=-1;terlihat[g]=0;}
    for(int i=0;i<BALAP;++i)peringatan[i]=lolosSampai[i]=0;
    blokir[0]=blokir[1]=-1;rintangBerikut=0;roketSasaran=-1;
    polisiMuncul=0;gelombangBerikut=0;ledakRoket=0;
    for(int j=0;j<POL;++j){siaga[j]=false;tembakPol[j]=0;}
    for(int j=0;j<HP;++j){roket[j]=-1;tembakHeli[j]=0;}
    for(int i=0;i<BALAP;++i)kenaRoket[i]=0;
    for(int i=0;i<BALAP;++i)turunKeluar[i]=false;
    for(int i=0;i<BALAP;++i){ // polisi muncul belakangan, bertahap
        const V3 pos=offset(bandar,i%2?-8.5f:-4.0f,-9.0f*(i/2),-1.0f);
        mobil[i]=buatKendaraan(SUPER[i],pos,arah);
        if(!mobil[i])continue;
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
        modif(mobil[i],i);
        kebal(mobil[i],0); // bisa lecet & penyok, tapi kebal peluru, api, dan ledakan
        call<SET_ENTITY_PROOFS>(mobil[i],1,1,1,0,1,1,1,1);
        call<FREEZE_ENTITY_POSITION>(mobil[i],1);
        sopir[i]=orang(mobil[i],SOPIR,-1);
        if(!sopir[i])continue;
        kebal(sopir[i],1);
        call<MODIFY_VEHICLE_TOP_SPEED>(mobil[i],bits(60.0f));
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],1);beriNama(blip[i],NAMA[i]);}
        tahap[i]=0;++jadi;
    }
    // Hanya 8 atau 9 yang meledak, sisanya ditangkap.
    sisaElim=jadi-1; sisaLedak=8+int(cek/1000%2); ledakBerikut=false;
    return jadi>=2;
}
// 10 detik setelah start: mobil polisi jalan, heli polisi datang.
static void mulaiKejar(uint32_t now){
    polisiJalan=true; ledakTerakhir=now;
    const V3 p=offset(bandar,0,-60.0f,0);
    for(int j=0;j<HP;++j){
        heli[j]=buatKendaraan(HELIPOL,{p.x+(j%5-2)*30.0f,p.y-(j/5)*35.0f,p.z+40.0f+(j%5)*8.0f},0);
        if(!heli[j])continue;
        call<SET_HELI_BLADES_FULL_SPEED>(heli[j]);
        call<MODIFY_VEHICLE_TOP_SPEED>(heli[j],bits(80.0f));
        pilot[j]=orang(heli[j],COP,-1); kebal(pilot[j],1); bidik[j]=-1;
        gunner[j]=orang(heli[j],COP,1); kebal(gunner[j],1);
    }
    for(uint32_t m:SUPER)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
    const uint32_t lain[]={HELIPOL}; // model polisi & SOPIR masih dipakai
    for(uint32_t m:lain)call<SET_MODEL_AS_NO_LONGER_NEEDED>(m);
}
// Polisi datang bertahap: 6 unit tiap 15 detik sampai 18.
static int rnd(int n);
static int pilihBuron(uint32_t now);
// Titik jalan di depan pembalap t, di luar pandangan.
static bool posDepan(int t,float jauh,V3& p,float& arah){
    const V3 m=posisi(mobil[t]);const float* c=titik(tahap[t]);
    const float dx=c[0]-m.x,dy=c[1]-m.y,d=__builtin_sqrtf(dx*dx+dy*dy);
    if(d<1.0f)return false;
    if(!titikJalan({m.x+dx/d*jauh,m.y+dy/d*jauh,m.z},p,arah))return false;
    if(jarak2(p,posisi(ped()))<220.0f*220.0f)return false;
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(p,posisi(mobil[i]))<200.0f*200.0f)return false;
    return true;
}
// Parkir menyerong di kiri/kanan jalan, diam sampai pembalap mendekat.
static void parkirSiaga(int j,const V3& p,float arah){
    const int v=mobil[BALAP+j];
    call<CLEAR_PED_TASKS>(sopir[BALAP+j]);
    call<SET_ENTITY_COORDS>(v,bits(p.x+(j%3-1)*4.0f),bits(p.y+(j%3-1)*2.0f),bits(p.z+0.5f),0,0,0,0);
    call<SET_ENTITY_HEADING>(v,bits(arah+(j%2?55.0f:-55.0f)));
    call<FREEZE_ENTITY_POSITION>(v,1);
    siaga[j]=true;
}
// 3 unit per pos, sampai 18.
static void tambahPolisi(uint32_t now){
    if(polisiMuncul>=POL||now<gelombangBerikut)return;
    const bool m1=muat(POLISI),m2=muat(SUV),m3=muat(MOTOR),m4=muat(COP);
    if(!m1||!m2||!m3||!m4)return;
    const int t=pilihBuron(now);V3 p;float arah;
    if(t<0||!posDepan(t,350.0f,p,arah))return;
    for(int q=0;q<3&&polisiMuncul<POL;++q){
        const int j=polisiMuncul,i=BALAP+j;
        mobil[i]=buatKendaraan(jenisPolisi(j),p,arah);
        if(!mobil[i])break;
        sopir[i]=orang(mobil[i],COP,-1);kebal(sopir[i],1);
        call<SET_VEHICLE_SIREN>(mobil[i],1);
        call<MODIFY_VEHICLE_TOP_SPEED>(mobil[i],bits(65.0f));
        penembak[j]=j<14?orang(mobil[i],COP,1):0;senjata(penembak[j],PISTOL);
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],3);beriNama(blip[i],"Polisi");}
        sasaran[j]=-1;pindah[i]=now;parkirSiaga(j,p,arah);
        ++polisiMuncul;
    }
    gelombangBerikut=now+4000;
}
// Pembalap terdepan yang masih hidup.
static int terdepan(){
    int t=-1; float skor=-1e12f;
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const V3 m=posisi(mobil[i]); const float* c=titik(tahap[i]);
        const float s=tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
        if(s>skor){skor=s;t=i;}
    }
    return t;
}
static void hentikanPolisi(){
    berhenti=true; hapusDuri(); bubarkanBlokir();
    for(int j=0;j<POL;++j){
        const int c=BALAP+j; sumber[j]=0;
        if(ada(mobil[c]))call<FREEZE_ENTITY_POSITION>(mobil[c],0);
        if(ada(penembak[j]))call<CLEAR_PED_TASKS>(penembak[j]);
        if(!hidup(sopir[c]))continue;
        call<SET_VEHICLE_SIREN>(mobil[c],0);
        call<TASK_VEHICLE_DRIVE_WANDER>(sopir[c],mobil[c],bits(15.0f),786603);
    }
    for(int j=0;j<HP;++j){ // heli polisi mundur menjauh
        if(ada(gunner[j]))call<CLEAR_PED_TASKS>(gunner[j]);
        const int t=terdepan();
        if(t>=0&&hidup(pilot[j]))call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits((j%5-2)*150.0f),bits(-800.0f-(j/5)*150.0f),bits(150.0f));
    }
    for(int i=0;i<BALAP;++i)sumber[i]=0;
}
static void bubarkanRegu(){
    for(int k=0;k<3;++k){if(ada(polRegu[k]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&polRegu[k]));polRegu[k]=0;}
    if(ada(regu))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&regu));
    regu=0;tersangka=-1;
}
// Satu mobil polisi datang, 3 polisi turun untuk menodong tersangka.
static void datangkanRegu(int i,uint32_t now){
    bubarkanRegu();
    const V3 k=titikKeluar[i];
    regu=buatKendaraan(POLISI,{k.x+7.0f,k.y+4.0f,k.z},90.0f);
    if(!regu)return;
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(regu);call<SET_VEHICLE_SIREN>(regu,1);
    for(int n=0;n<3;++n){
        polRegu[n]=orang(regu,COP,n-1);
        if(!polRegu[n])continue;
        senjata(polRegu[n],SMG);
        call<TASK_LEAVE_VEHICLE>(polRegu[n],regu,0);
    }
    tersangka=i;waktuRegu=now;reguBidik=false;
}
static void adeganTangkap(uint32_t now){
    for(int i=0;i<BALAP;++i){
        if(status[i]!=1||!hidup(sopir[i]))continue;
        const uint32_t lama=now-waktuSerah[i];
        if(lama<2500)continue; // tunggu mobil benar-benar berhenti
        if(!turunKeluar[i]){ // buka pintu dan keluar (ada animasinya)
            turunKeluar[i]=true;
            call<CLEAR_PED_TASKS>(sopir[i]);
            call<TASK_LEAVE_VEHICLE>(sopir[i],mobil[i],256); // pintu dibiarkan terbuka
            datangkanRegu(i,now);
            continue;
        }
        const bool diDalam=ya(call<IS_PED_IN_ANY_VEHICLE>(sopir[i],0));
        if(diDalam&&lama<9000)continue;
        if(diDalam){ // cadangan kalau pintunya terhalang
            const V3 k=offset(mobil[i],-3.0f,0,0);
            call<CLEAR_PED_TASKS_IMMEDIATELY>(sopir[i]);
            call<SET_ENTITY_COORDS>(sopir[i],bits(k.x),bits(k.y),bits(k.z),0,0,0,0);
        }
        status[i]=2;
        call<TASK_HANDS_UP>(sopir[i],-1,0,-1,0);
    }
    if(tersangka>=0&&!reguBidik&&now-waktuRegu>2500){
        for(int n=0;n<3;++n)if(hidup(polRegu[n]))call<TASK_AIM_GUN_AT_ENTITY>(polRegu[n],sopir[tersangka],-1,0);
        reguBidik=true;
    }
}
static void singkirkan(int i,uint32_t now,bool ledak=false){
    if(ledak){
        kebal(mobil[i],0); call<SET_ENTITY_PROOFS>(mobil[i],0,0,0,0,0,0,0,0); call<EXPLODE_VEHICLE>(mobil[i],1,0);
        status[i]=3; --sisaLedak;
    }else{ // mobil gagal menyala: berhenti, lalu pengemudi keluar angkat tangan
        status[i]=1; waktuSerah[i]=now;
        call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(0.0f));
        call<SET_VEHICLE_HANDBRAKE>(mobil[i],1);
        call<SET_VEHICLE_ENGINE_ON>(mobil[i],0,1,1);
        call<SET_VEHICLE_UNDRIVEABLE>(mobil[i],1);
        titikKeluar[i]=offset(mobil[i],-3.0f,0,0);
    }
    --sisaElim; ledakTerakhir=now; buron=-1; hapusBlip(blip[i]);
    ledakBerikut=sisaElim>0&&int(now/7%sisaElim)<sisaLedak;
}
// Buronan dipilih acak, bukan urut nomor atau posisi.
static int pilihBuron(uint32_t now){
    int hidupSemua[BALAP],n=0;
    for(int i=0;i<BALAP;++i)if(balapHidup(i))hidupSemua[n++]=i;
    if(!n)return -1;
    acak=(acak^now)*1103515245u+12345u;
    return hidupSemua[(acak>>16)%uint32_t(n)];
}
static int terdekat(const V3& p,float& d){
    int t=-1;d=1e12f;
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const float x=jarak2(p,posisi(mobil[i]));
        if(x<d){d=x;t=i;}
    }
    return t;
}
// Pistol polisi, peluang kena 70%. Kena 1: satu ban depan pecah. Kena 3: mogok total.
static void tembakPistol(int j,int t,uint32_t now){
    const int c=BALAP+j;
    const bool kenaKah=rnd(100)<70;
    const V3 a=offset(mobil[c],0,2.8f,0.8f);V3 b=posisi(mobil[t]);b.z+=0.5f;
    if(!kenaKah)b.x+=2.5f;
    call<SHOOT_SINGLE_BULLET_BETWEEN_COORDS>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),
        0,1,PISTOL,penembak[j]?penembak[j]:sopir[c],1,0,bits(200.0f));
    tembakPol[j]=now;
    if(!kenaKah)return;
    if(!peringatan[t]){peringatan[t]=now;info("Polisi menembaki pembalap",now);}
    if(++kena[t]>=3){
        if(now-ledakTerakhir>=8000){singkirkan(t,now);return;}
        kena[t]=2;
    }
    if(kena[t]==1)call<SET_VEHICLE_TYRE_BURST>(mobil[t],t%2,0,bits(1000.0f));
    call<SET_VEHICLE_ENGINE_ON>(mobil[t],0,1,1); // mogok sebentar
    mogokSementara=t;nyalaLagi=now+1800;
}
static void hapusDuri(){if(ada(duri))call<DELETE_ENTITY>(ptr(&duri));duri=0;}
// Tiap frame: ban pecah kalau mobil melindas spike strip.
static void cekDuri(uint32_t now){
    if(!duri)return;
    if(now>=duriHabis||!ada(duri)){hapusDuri();return;}
    const V3 d=posisi(duri);
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i)||jarak2(posisi(mobil[i]),d)>4.0f*4.0f)continue;
        call<SET_VEHICLE_TYRE_BURST>(mobil[i],i%2,0,bits(1000.0f)); // satu ban saja
        info("Spike strip kena! Ban pecah",now);
        hapusDuri();
        if(++kena[i]>=3){if(now-ledakTerakhir>=20000)singkirkan(i,now);else kena[i]=2;}
        return;
    }
}
static void bubarkanBlokir(){
    for(int k=0;k<2;++k){
        const int j=blokir[k]; blokir[k]=-1;
        if(j<0||!ada(mobil[BALAP+j]))continue;
        call<SET_VEHICLE_HANDBRAKE>(mobil[BALAP+j],0);
        sasaran[j]=-1;
    }
}
// Bergantian: spike strip, lalu penghalang jalan, 150 m di depan sasaran.
static void pasangRintangan(int t,uint32_t now){
    V3 p;float arah;
    if(!muat(DURI)||!titikJalan(offset(mobil[t],0,150.0f,0),p,arah)||jarak2(p,posisi(mobil[t]))<80.0f*80.0f)return;
    hapusDuri();
    duri=int(call<CREATE_OBJECT>(DURI,bits(p.x),bits(p.y),bits(p.z),0,1,0));
    if(!duri)return;
    call<SET_ENTITY_HEADING>(duri,bits(arah));
    call<PLACE_OBJECT_ON_GROUND_PROPERLY>(duri);
    duriHabis=now+15000;rintangBerikut=now+45000;info("Polisi memasang spike strip di depan",now);
}
// Sasaran baru: belum diincar regu lain dan tidak sedang lolos.

// Heli terdekat menembak roket. Mobil meledak saat roketnya sampai.

static void kejar(uint32_t now){
    call<REQUEST_WEAPON_ASSET>(ROKET,31,0);call<REQUEST_WEAPON_ASSET>(PISTOL,31,0);
    if(mogokSementara>=0&&now>=nyalaLagi){
        if(balapHidup(mogokSementara)){
            call<SET_VEHICLE_ENGINE_ON>(mobil[mogokSementara],1,1,0);
            jalankan(mogokSementara);
        }
        mogokSementara=-1;
    }
    const bool pistolSiap=ya(call<HAS_WEAPON_ASSET_LOADED>(PISTOL));
    for(int j=0;j<polisiMuncul;++j){
        const int c=BALAP+j;
        if(!hidup(sopir[c])||!hidup(mobil[c]))continue;
        float d;const int t=terdekat(posisi(mobil[c]),d);
        if(t<0)return;
        if(siaga[j]&&d<160.0f*160.0f){ // pembalap mendekat: mulai bergerak
            siaga[j]=false;sasaran[j]=-1;
            call<FREEZE_ENTITY_POSITION>(mobil[c],0);
            call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[c]);
        }
        if(!siaga[j]&&sasaran[j]!=t){sasaran[j]=t;call<TASK_VEHICLE_CHASE>(sopir[c],sopir[t]);}
        if(pistolSiap&&d<90.0f*90.0f&&now-tembakPol[j]>=3000&&balapHidup(t))tembakPistol(j,t,now);
        // Tertinggal jauh di luar pandangan: ambil pos baru di depan.
        V3 p;float arah;
        if(!siaga[j]&&d>500.0f*500.0f&&now-pindah[c]>15000&&jarak2(posisi(mobil[c]),posisi(ped()))>350.0f*350.0f
            &&posDepan(t,350.0f,p,arah)){pindah[c]=now;parkirSiaga(j,p,arah);}
    }
    const bool roketSiap=ya(call<HAS_WEAPON_ASSET_LOADED>(ROKET));
    for(int j=0;j<HP;++j){
        if(roket[j]>=0){ // roket sampai; kena ke-3 meledak
            const int t=roket[j];roket[j]=-1;
            if(balapHidup(t)&&++kenaRoket[t]>=3&&sisaLedak>0&&now-ledakRoket>=5000){ledakRoket=now;singkirkan(t,now,true);}
        }
        if(!hidup(heli[j])||!hidup(pilot[j]))continue;
        float d;const int t=terdekat(posisi(heli[j]),d);
        if(t<0)return;
        if(bidik[j]!=t){
            bidik[j]=t;
            call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits((j%4)*16.0f-24.0f),bits(-15.0f-(j/4)*20.0f),bits(35.0f+j*5.0f));
        }
        if(!roketSiap||now-mulai<20000||now-tembakHeli[j]<5000||d>350.0f*350.0f||!hidup(gunner[j]))continue;
        const V3 a=offset(heli[j],0,6.0f,-2.0f),b=posisi(mobil[t]);
        call<SHOOT_SINGLE_BULLET_BETWEEN_COORDS>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),
            0,1,ROKET,gunner[j],1,0,bits(250.0f));
        tembakHeli[j]=now;roket[j]=t;
    }
    const int depan=pilihBuron(now);
    if(depan>=0&&now>=rintangBerikut)pasangRintangan(depan,now);
}
static void gambarSinar(){
    for(int i=0;i<BALAP&&cek<sinarSampai;++i){
        if(!sumber[i]||!hidup(sumber[i])||!hidup(mobil[i]))continue;
        const V3 a=posisi(sumber[i]),b=posisi(mobil[i]);
        call<DRAW_LINE>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),60,160,255,255);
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
        else if(now-matiSejak>6000)tonton(nonton+1,1);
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
// Animasi setelah ada pemenang: sampai 6 pembalap digiring ke bus tahanan.
static void angkutTahanan(){
    turun();
    van=buatKendaraan(VAN,offset(bandar,6.0f,14.0f,0),0);
    if(!van)return;
    sopirVan=orang(van,COP,-1);
    int kursi=0;
    for(int i=0;i<BALAP&&kursi<6;++i){
        if(status[i]!=1&&status[i]!=2)continue;
        if(!hidup(sopir[i]))continue;
        const V3 p=offset(bandar,3.0f+kursi*1.2f,4.0f,0);
        call<CLEAR_PED_TASKS>(sopir[i]);
        call<SET_ENTITY_COORDS>(sopir[i],bits(p.x),bits(p.y),bits(p.z),0,0,0,0);
        call<TASK_ENTER_VEHICLE>(sopir[i],van,20000,kursi++,bits(1.0f),1,0);
    }
}
// 4 kolom ke samping, 5 baris ke belakang. Jarak 6,5 m x 9 m.
static V3 slot(int i){return {SITA[0]+(i%4)*6.5f-9.75f,SITA[1]+(i/4)*9.0f-18.0f,SITA[2]+0.5f};}
// Mobil sitaan dan bangkai asli dipindah ke lot, kerusakannya ikut.
static void sita(int i){
    if(!ada(mobil[i]))return;
    if(ada(lelang[i]))call<DELETE_ENTITY>(ptr(&lelang[i]));
    const int v=mobil[i]; const V3 q=slot(i);
    hapusBlip(blip[i]);
    call<SET_ENTITY_COORDS>(v,bits(q.x),bits(q.y),bits(q.z),0,0,0,0);
    call<SET_ENTITY_HEADING>(v,bits(0.0f));
    call<FREEZE_ENTITY_POSITION>(v,1);
    call<SET_VEHICLE_UNDRIVEABLE>(v,0);
    call<SET_VEHICLE_HANDBRAKE>(v,0);
    call<SET_VEHICLE_ENGINE_ON>(v,0,1,1);
    call<SET_VEHICLE_DOORS_SHUT>(v,1);
    call<SET_VEHICLE_DOORS_LOCKED>(v,2);
    kebal(v,1);
    lelang[i]=v;diam[i]=true;mobil[i]=0; // tidak ikut dilepas
}
static void balapan(uint32_t now){
    if(menangPada){ // pemenang menepi, lalu adegan penangkapan
        adeganTangkap(now);
        if(now-menangPada>6000&&!van)angkutTahanan();
        if(now-menangPada>26000&&hidup(sopirVan))call<TASK_VEHICLE_DRIVE_WANDER>(sopirVan,van,bits(15.0f),786603);
        if(now-menangPada>33000){
            for(int i=0;i<BALAP;++i)if(status[i]){stok[i]=status[i]==3?2:1;sita(i);}
            lepas();berikut=now+60000;
        }
        return;
    }
    if(!polisiJalan&&now-mulai>=10000)mulaiKejar(now);
    int sisa=0,akhir=-1;
    for(int i=0;i<BALAP;++i){
        if(balapHidup(i)){++sisa;akhir=i;call<SET_VEHICLE_ENGINE_HEALTH>(mobil[i],bits(1000.0f));} // mesin dijaga, bodi tidak diperbaiki
    }
    adeganTangkap(now);
    if(polisiJalan&&sisa>1){tambahPolisi(now);kejar(now);}
    for(int i=0;i<BALAP;++i){ // rute diputari terus sampai tersisa satu
        if(!balapHidup(i))continue;
        const float* c=titik(tahap[i]); const V3 m=posisi(mobil[i]);
        if((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1])>200.0f*200.0f)continue;
        ++tahap[i];jalankan(i);
    }
    if(sisa==1){
        if(!satuSejak){satuSejak=now;hentikanPolisi();}
        if(now-satuSejak<5000)return;
        menangPada=now;
        if(akhir==jagoan){ubahUang(HADIAH);info("Jagoanmu menang! Kamu dapat $25000",now);}
        else info("Jagoanmu kalah. Taruhan hangus",now);
        if(blip[akhir])call<SET_BLIP_COLOUR>(blip[akhir],2);
        const V3 tepi=offset(mobil[akhir],6.0f,30.0f,0); // menepi
        call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir[akhir],mobil[akhir],bits(tepi.x),bits(tepi.y),bits(tepi.z),bits(6.0f),786603,bits(3.0f));
        return;
    }
    if(!sisa||now-mulai>2700000){
        ubahUang(TARUHAN);info("Balapan batal, taruhan dikembalikan",now);
        lepas();berikut=now+60000;
    }
}
// ---------- Lelang mobil sitaan ----------
static int rnd(int n){acak=acak*1103515245u+12345u;return int((acak>>16)%uint32_t(n));}
static char* sambung(char* d,const char* a){while(*a)*d++=*a++;*d=0;return d;}
static char* sambungAngka(char* d,int h){
    char t[12];int n=0;do{t[n++]=char('0'+h%10);h/=10;}while(h);
    while(n)*d++=t[--n];*d=0;return d;
}
static int hargaAwal(int i){return HARGA[i]/(stok[i]==2?10:3);}
static void lepasPed(int& o){if(ada(o))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&o));o=0;}
static void bereskanPenawar(){
    lepasPed(mc);
    for(int k=0;k<PENONTON;++k)lepasPed(penonton[k]);
    for(int k=0;k<7;++k){if(ada(penawar[k]))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&penawar[k]));penawar[k]=0;}
    nPenawar=0;barang=-1;
}
// NPC acara lelang: diam di tempat dan kebal.
static int orangLelang(float dx,float dy,float arah,const char* gaya){
    const int o=int(call<CREATE_PED>(4,SOPIR,bits(LELANG[0]+dx),bits(LELANG[1]+dy),bits(LELANG[2]),bits(arah),0,0));
    if(!o)return 0;
    call<SET_PED_RANDOM_COMPONENT_VARIATION>(o,0);
    call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(o,1);kebal(o,1);
    call<TASK_START_SCENARIO_IN_PLACE>(o,ptr(gaya),0,1);
    return o;
}
static void siapkanPenawar(){
    if(nPenawar||!muat(SOPIR))return;
    nPenawar=7;
    for(int k=0;k<nPenawar;++k)
        penawar[k]=orangLelang(-14.0f,-9.0f+k*3.0f,270.0f,"WORLD_HUMAN_STAND_IMPATIENT");
    mc=orangLelang(1.0f,-3.0f,90.0f,"WORLD_HUMAN_CLIPBOARD"); // MC menghadap peserta
    for(int k=0;k<PENONTON;++k) // 2 baris x 10 orang di belakang penawar
        penonton[k]=orangLelang(-17.5f-(k/10)*2.0f,-13.5f+(k%10)*3.0f,270.0f,
            k%3?"WORLD_HUMAN_STAND_MOBILE":"WORLD_HUMAN_CHEERING");
}
static void pajang(int i){
    if(!muat(SUPER[i]))return;
    const V3 q=slot(i);
    const int v=buatKendaraan(SUPER[i],q,0);
    if(!v)return;
    lelang[i]=v;
    modif(v,i);
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(v);
    call<SET_VEHICLE_DOORS_LOCKED>(v,2);
    call<SET_VEHICLE_ENGINE_ON>(v,0,1,1);
    kebal(v,0); // bekas balapan: penyok, tidak diperbaiki
    call<SET_VEHICLE_DAMAGE>(v,bits(0.0f),bits(1.5f),bits(0.3f),bits(400.0f),bits(100.0f),1);
    call<SET_VEHICLE_DAMAGE>(v,bits(0.8f),bits(-0.5f),bits(0.3f),bits(300.0f),bits(100.0f),1);
    if(stok[i]==2){call<EXPLODE_VEHICLE>(v,0,1);return;} // jadi bangkai gosong
    kebal(v,1);
}
// ---------- Mobil derek ----------
static void suara(int k,const char* kata){
    if(k>=0&&ada(penawar[k]))call<PLAY_PED_AMBIENT_SPEECH_NATIVE>(penawar[k],ptr(kata),ptr("SPEECH_PARAMS_FORCE_SHOUTED"));
}
static void lepasDerek(){
    if(ada(bawaan))call<DELETE_ENTITY>(ptr(&bawaan));
    if(ada(sopirDerek))call<SET_PED_AS_NO_LONGER_NEEDED>(ptr(&sopirDerek));
    if(ada(derek))call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&derek));
    bawaan=sopirDerek=derek=0;tahapDerek=0;
}
static void panggilDerek(int i,uint32_t now){
    const uint32_t m=joaat("flatbed");
    const bool m1=muat(m),m2=muat(SOPIR);
    if(!m1||!m2){info("Mobil derek sedang disiapkan, tekan lagi",now);return;}
    if(!ada(lelang[i]))pajang(i);
    if(!ada(lelang[i]))return;
    derek=buatKendaraan(m,{LELANG[0]-6.0f,LELANG[1]-45.0f,LELANG[2]},0);
    if(!derek)return;
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(derek);
    sopirDerek=orang(derek,SOPIR,-1);
    call<FREEZE_ENTITY_POSITION>(lelang[i],0);diam[i]=false;
    call<ATTACH_ENTITY_TO_ENTITY>(lelang[i],derek,0,bits(0.0f),bits(-2.2f),bits(1.1f),
        bits(0.0f),bits(0.0f),bits(0.0f),0,0,0,0,2,1);
    if(sopirDerek)call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopirDerek,derek,bits(LELANG[0]-6.0f),bits(LELANG[1]),bits(LELANG[2]),bits(8.0f),786603,bits(3.0f));
    barang=i;tahapDerek=1;waktuDerek=now;
}
// Lelang dibatalkan (pemain pergi): mobil dikembalikan ke lot sita.
static void batalLelang(){
    if(tahapDerek==3||!derek){lepasDerek();return;}
    const int i=barang;
    if(i>=0&&ada(lelang[i])){
        call<DETACH_ENTITY>(lelang[i],1,1);
        const V3 q=slot(i);
        call<SET_ENTITY_COORDS>(lelang[i],bits(q.x),bits(q.y),bits(q.z),0,0,0,0);
        call<FREEZE_ENTITY_POSITION>(lelang[i],1);diam[i]=true;
    }
    lepasDerek();
}
static void tutupLelang(uint32_t now){
    const int i=barang;barang=-1;
    if(ada(mc))call<PLAY_PED_AMBIENT_SPEECH_NATIVE>(mc,ptr("GENERIC_THANKS"),ptr("SPEECH_PARAMS_FORCE_SHOUTED"));
    for(int k=0;k<PENONTON;++k)if(ada(penonton[k]))call<TASK_START_SCENARIO_IN_PLACE>(penonton[k],ptr("WORLD_HUMAN_CHEERING"),0,1);
    tahapDerek=3;waktuDerek=now;
    if(pemegang==-2&&statUang()&&uang()>=harga){ // diturunkan dari derek, jadi milikmu
        ubahUang(-harga);
        if(ada(lelang[i])){
            call<DETACH_ENTITY>(lelang[i],1,1);
            call<SET_ENTITY_COORDS>(lelang[i],bits(LELANG[0]),bits(LELANG[1]+6.0f),bits(LELANG[2]+0.5f),0,0,0,0);
            call<SET_VEHICLE_ON_GROUND_PROPERLY>(lelang[i]);
            kebal(lelang[i],0);
            call<SET_VEHICLE_DOORS_LOCKED>(lelang[i],1);
            call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&lelang[i]));
        }
        info("DEAL! Mobil itu milikmu",now);
        lelang[i]=0;stok[i]=0;
    }else if(pemegang>=0){ // dibawa pergi pemenangnya
        static char t[96];sambung(sambung(t,PENAWAR[pemegang])," menang lelang");info(t,now);
        suara(pemegang,"GENERIC_THANKS");
        bawaan=lelang[i];lelang[i]=0;stok[i]=0;
    }else{info("Uang tidak cukup, lelang batal",now);barang=i;batalLelang();barang=-1;return;}
    if(ada(sopirDerek))call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopirDerek,derek,bits(LELANG[0]-6.0f),bits(LELANG[1]+70.0f),bits(LELANG[2]),bits(8.0f),786603,bits(3.0f));
}
static void tawar(int siapa,uint32_t now){
    harga+=HARGA[barang]/20;++jumlahBid;pemegang=siapa;
    bidBerikut=now+3000+rnd(1500);
    if(siapa>=0&&ada(penawar[siapa])){
        call<TASK_START_SCENARIO_IN_PLACE>(penawar[siapa],ptr("WORLD_HUMAN_CHEERING"),0,1);
        static const char* const KATA[4]={"GENERIC_HI","GENERIC_THANKS","GENERIC_INSULT_MED","GENERIC_CURSE_MED"};
        suara(siapa,KATA[rnd(4)]);
    }else if(nPenawar)suara(rnd(nPenawar),"GENERIC_CURSE_MED"); // mereka kesal kamu menawar
}
static int penawarLain(){
    int k=rnd(nPenawar);if(k==pemegang)k=(k+1)%nPenawar;return k;
}
static void tandaPeta(int& b,const float* t,int ikon,const char* nama){
    if(b&&ya(call<DOES_BLIP_EXIST>(b)))return;
    b=int(call<ADD_BLIP_FOR_COORD>(bits(t[0]),bits(t[1]),bits(t[2])));
    if(b){call<SET_BLIP_SPRITE>(b,ikon);call<SET_BLIP_COLOUR>(b,2);beriNama(b,nama);}
}
// Lot sita: mobil tangkapan dan bangkai, hanya dipajang.
static void sitaTick(){
    tandaPeta(blipSita,SITA,68,"Penyitaan Mobil");
    const int p=ped();if(!p)return;
    const V3 v=posisi(p);
    const float dx=v.x-SITA[0],dy=v.y-SITA[1],d=dx*dx+dy*dy;
    for(int i=0;i<BALAP;++i){
        if(!stok[i]||(i==barang&&tahapDerek))continue;
        if(d>200.0f*200.0f){ // jauh: bekukan supaya tidak jatuh menembus tanah
            if(ada(lelang[i])&&!diam[i]){call<FREEZE_ENTITY_POSITION>(lelang[i],1);diam[i]=true;}
            continue;
        }
        if(d>150.0f*150.0f)continue;
        if(!ada(lelang[i])){pajang(i);diam[i]=true;}
        if(!ada(lelang[i])||!diam[i])continue;
        static float z; z=0; const V3 q=slot(i);
        if(!ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(q.x),bits(q.y),bits(q.z+3.0f),ptr(&z),0)))continue;
        call<SET_ENTITY_COORDS>(lelang[i],bits(q.x),bits(q.y),bits(z+0.5f),0,0,0,0);
        call<FREEZE_ENTITY_POSITION>(lelang[i],0);
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(lelang[i]);
        diam[i]=false;
    }
}
static void lelangTick(uint32_t now){
    tandaPeta(blipLelang,LELANG,225,"Lelang Mobil Sitaan");
    const int p=ped();if(!p)return;
    const V3 v=posisi(p);
    const float dx=v.x-LELANG[0],dy=v.y-LELANG[1],d=dx*dx+dy*dy;
    if(d>150.0f*150.0f){if(tahapDerek)batalLelang();if(nPenawar)bereskanPenawar();return;}
    acak+=now;
    siapkanPenawar();
    if(tahapDerek==3){if(now-waktuDerek>10000)lepasDerek();return;}
    if(!nPenawar)return;
    int pilih=-1;
    for(int i=0;i<BALAP;++i)if(stok[i]==1){pilih=i;break;} // bangkai tidak dilelang
    if(!tahapDerek&&(pilih<0||d>25.0f*25.0f))return;
    call<DISABLE_CONTROL_ACTION>(0,51,1);call<DISABLE_CONTROL_ACTION>(0,47,1);
    const bool kanan=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,51));
    const bool kiri=ya(call<IS_DISABLED_CONTROL_JUST_PRESSED>(0,47));
    static char t[128];
    if(!tahapDerek){
        sambungAngka(sambung(t,"D-pad kanan: panggil derek, harga awal $"),hargaAwal(pilih));
        tulis(t,0.3f,0.12f,0.45f,255,255,255);
        if(kanan)panggilDerek(pilih,now);
        return;
    }
    if(tahapDerek==1){
        tulis("Mobil derek sedang datang...",0.35f,0.12f,0.45f,255,255,255);
        const V3 tuju={LELANG[0]-6.0f,LELANG[1],LELANG[2]};
        const bool sampai=ada(derek)&&jarak2(posisi(derek),tuju)<7.0f*7.0f;
        if(!sampai&&now-waktuDerek<15000)return;
        if(!sampai){ // tersangkut di gurun: pindahkan
            call<SET_ENTITY_COORDS>(derek,bits(tuju.x),bits(tuju.y),bits(tuju.z+0.5f),0,0,0,0);
            call<SET_VEHICLE_ON_GROUND_PROPERLY>(derek);
        }
        if(ada(sopirDerek))call<CLEAR_PED_TASKS>(sopirDerek);
        call<SET_VEHICLE_FORWARD_SPEED>(derek,bits(0.0f));
        tahapDerek=2;harga=hargaAwal(barang);jumlahBid=0;pemegang=-1;targetBid=10+rnd(11);
        tawar(rnd(nPenawar),now); // NPC menawar duluan
        return;
    }
    char* u=sambungAngka(sambung(t,"Bid "),jumlahBid);
    u=sambungAngka(sambung(u,": $"),harga);
    sambung(sambung(u," oleh "),pemegang==-2?"KAMU":PENAWAR[pemegang]);
    tulis(t,0.3f,0.12f,0.5f,255,220,0);
    tulis("MC: Ada yang berani menawar lebih tinggi?",0.32f,0.07f,0.4f,80,255,80);
    tulis("D-pad kanan: naikkan tawaran. Kiri: mundur",0.32f,0.17f,0.38f,255,255,255);
    if(kiri){
        if(pemegang==-2)pemegang=rnd(nPenawar);
        tutupLelang(now);return;
    }
    if(kanan&&pemegang!=-2&&jumlahBid<20){
        if(uang()<harga+HARGA[barang]/20)info("Uang kamu tidak cukup",now);
        else tawar(-2,now);
        return;
    }
    if(now<bidBerikut)return;
    const bool timpa=jumlahBid<targetBid||(pemegang==-2&&jumlahBid<20&&rnd(2));
    if(timpa)tawar(penawarLain(),now);
    else tutupLelang(now);
}
static void tick(uint32_t now){
    kontrol(now); // tiap frame
    if(fase!=SANTAI)daftarNama();
    if(fase==HITUNG||fase==BALAPAN){hitungMundur(now);gambarSinar();}
    if(fase==BALAPAN)cekDuri(now);
    if(fase==SANTAI){sitaTick();lelangTick(now);}
    if(now<pesanSampai)tulis(pesan,0.3f,0.22f,0.5f,255,220,0);
    if(now-cek<1000)return;
    cek=now;
    const int p=ped(); if(!p)return;
    rawatTanda();
    rawatBandar(posisi(p));
    if(fase==BALAPAN)balapan(now);
}
D4_PLUGIN_V2(init,tick,0,SET_VEHICLE_MOD_KIT,SET_VEHICLE_WHEEL_TYPE,GET_NUM_VEHICLE_MODS,SET_VEHICLE_MOD,TOGGLE_VEHICLE_MOD,
    SET_VEHICLE_COLOURS,SET_VEHICLE_NEON_LIGHT_ENABLED,SET_VEHICLE_NEON_LIGHTS_COLOUR,SHOOT_SINGLE_BULLET_BETWEEN_COORDS,REQUEST_WEAPON_ASSET,HAS_WEAPON_ASSET_LOADED,SET_VEHICLE_UNDRIVEABLE,
    
    GET_ENTITY_COORDS,DOES_ENTITY_EXIST,IS_ENTITY_DEAD,REQUEST_MODEL,HAS_MODEL_LOADED,
    SET_ENTITY_INVINCIBLE,BEGIN_TEXT_COMMAND_SET_BLIP_NAME,ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,END_TEXT_COMMAND_SET_BLIP_NAME,DOES_BLIP_EXIST,
    REMOVE_BLIP,GET_CLOSEST_VEHICLE_NODE_WITH_HEADING,GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS,ADD_BLIP_FOR_COORD,SET_BLIP_SPRITE,
    SET_BLIP_COLOUR,SET_TEXT_FONT,SET_TEXT_SCALE,SET_TEXT_COLOUR,SET_TEXT_OUTLINE,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,END_TEXT_COMMAND_DISPLAY_TEXT,GET_ENTITY_MODEL,STAT_GET_INT,STAT_SET_INT,
    SET_ENTITY_COORDS,SET_PED_INTO_VEHICLE,IS_PED_IN_ANY_VEHICLE,GET_VEHICLE_PED_IS_IN,SET_PED_AS_NO_LONGER_NEEDED,
    SET_VEHICLE_AS_NO_LONGER_NEEDED,TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE,CREATE_PED_INSIDE_VEHICLE,SET_BLOCKING_OF_NON_TEMPORARY_EVENTS,SET_DRIVER_ABILITY,
    SET_DRIVER_AGGRESSIVENESS,GIVE_WEAPON_TO_PED,SET_PED_ACCURACY,CREATE_VEHICLE,SET_ENTITY_AS_MISSION_ENTITY,
    SET_VEHICLE_ENGINE_ON,GET_ENTITY_HEADING,SET_VEHICLE_ON_GROUND_PROPERLY,FREEZE_ENTITY_POSITION,MODIFY_VEHICLE_TOP_SPEED,
    ADD_BLIP_FOR_ENTITY,SET_VEHICLE_SIREN,SET_HELI_BLADES_FULL_SPEED,SET_MODEL_AS_NO_LONGER_NEEDED,TASK_DRIVE_BY,
    CLEAR_PED_TASKS,TASK_VEHICLE_DRIVE_WANDER,TASK_HELI_CHASE,TASK_LEAVE_VEHICLE,CLEAR_PED_TASKS_IMMEDIATELY,
    TASK_HANDS_UP,TASK_AIM_GUN_AT_ENTITY,EXPLODE_VEHICLE,SET_VEHICLE_FORWARD_SPEED,SET_VEHICLE_HANDBRAKE,
    SET_ENTITY_ROTATION,TASK_VEHICLE_CHASE,SET_ENTITY_HEADING,SET_VEHICLE_ENGINE_HEALTH,START_ENTITY_FIRE,
    DRAW_LINE,CREATE_PED,DISABLE_CONTROL_ACTION,IS_DISABLED_CONTROL_JUST_PRESSED,TASK_START_SCENARIO_IN_PLACE,
    TASK_ENTER_VEHICLE,SET_PED_RANDOM_COMPONENT_VARIATION,SET_VEHICLE_DOORS_LOCKED,SET_VEHICLE_DAMAGE,
    DELETE_ENTITY,ATTACH_ENTITY_TO_ENTITY,DETACH_ENTITY,PLAY_PED_AMBIENT_SPEECH_NATIVE,GET_GROUND_Z_FOR_3D_COORD,SET_ENTITY_PROOFS,SET_VEHICLE_DOORS_SHUT,CREATE_OBJECT,PLACE_OBJECT_ON_GROUND_PROPERLY,SET_VEHICLE_TYRE_BURST,PLAYER_PED_ID)
