// BalapD4 - 20 supercar, bertahan sampai tersisa satu, plus taruhan dan lelang.
#include "d4.hpp"
using namespace d4;

static constexpr uint32_t joaat(const char* s){
    uint32_t h=0;
    for(;*s;++s){h+=uint8_t(*s);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;h+=h<<15;return h;
}
static const int BALAP=20,POL=15,BLOK=12,HP=3,TARUHAN=2500,HADIAH=25000,JUMLAH=BALAP+POL;
static constexpr uint32_t SUPER[BALAP]={joaat("zentorno"),joaat("t20"),joaat("turismor"),joaat("osiris"),joaat("entityxf"),
    joaat("adder"),joaat("furia"),joaat("vacca"),joaat("cheetah"),joaat("krieger"),
    joaat("tyrus"),joaat("fmj"),joaat("reaper"),joaat("tempesta"),joaat("pfister811"),
    joaat("prototipo"),joaat("italigtb"),joaat("nero"),joaat("vagner"),joaat("xa21")};
static constexpr uint32_t VAN=joaat("pbus");
// Harga lelang (mobil bekas balapan), urut sama dengan SUPER.
static const int HARGA[BALAP]={250000,350000,770000,175000,680000,280000,230000,155000,85000,55000,
    52000,610000,560000,390000,940000,500000,460000,415000,310000,690000};
static constexpr uint32_t POLISI=joaat("police3"),SOPIR=joaat("a_m_y_stwhi_01"),COP=joaat("s_m_y_cop_01"),
    HELIPOL=joaat("polmav"),SMG=joaat("weapon_microsmg"),SENAPAN=joaat("weapon_carbinerifle"),
    POLA=joaat("firing_pattern_full_auto"),ROKET=joaat("weapon_rpg"),SUV=joaat("sheriff2"),MOTOR=joaat("policeb"),DURI=joaat("p_ld_stinger_s");
// 0-11 unit blokade (diam), 12-14 unit pengejar. Ditambah 3 heli; heli 0 punya senjata khusus.
static constexpr uint32_t PISTOL=joaat("weapon_combatpistol");
static uint32_t tembakPol[POL],tembakHeli[HP],ledakRoket=0;
static uint32_t reloadHeli[HP],slotHeli=0,pengejarBerikut=0;
static uint32_t jenisPolisi(int j){return j<8?POLISI:j<12?SUV:j==14?MOTOR:POLISI;}
static constexpr float NGEBUT=160.0f*0.44704f,NOS=200.0f*0.44704f; // mph ke m/detik
// Rute keliling map. Titik 0 = start sekaligus finis. Koordinat perkiraan.
static const float RUTE[][3]={
    {-410,-495,25},                                                     // start, Del Perro Fwy
    {-1050,-580,16},{-1750,-560,12},                                    // Del Perro Fwy ke barat
    {-2200,-350,13},{-3030,150,11},{-3100,1200,20},{-2550,2300,32},     // Great Ocean Hwy
    {-1100,2690,20},{300,2640,44},{1150,2690,38},                       // Route 68, ke timur
    {1700,1350,87},                                                     // Senora Fwy ke selatan
    {1150,450,90},{800,-1200,45},                                       // Los Santos Fwy
    {-400,-1200,37}};                                                   // La Puerta Fwy. Semua perkiraan.
static const int N_RUTE=int(sizeof(RUTE)/sizeof(RUTE[0])); 
static const float* titik(int k){return RUTE[(k+1)%N_RUTE];}

static int mobil[JUMLAH],sopir[JUMLAH],blip[JUMLAH],tahap[BALAP],kena[BALAP];
static int penembak[POL],sasaran[POL];
static uint32_t mogokSampai[BALAP]; static bool banPecah[BALAP];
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
static bool polisiJalan=false;
static int status[BALAP],sisaElim=0,sisaLedak=0,van=0,sopirVan=0; // status: 0 balapan, 1 menyerah, 2 angkat tangan, 3 meledak
static uint32_t waktuSerah[BALAP],satuSejak=0;
static int lelang[BALAP],arahLelang=0; static int stok[BALAP]; // 0 kosong, 1 sitaan, 2 bangkai

static int blipLelang=0; static bool diam[BALAP]; // mobil asli yang masih dibekukan di lot
static float SITA[3]={-1600.0f,-890.0f,9.0f}; // parkiran Del Perro Beach (perkiraan sampai dikunci)
static int blipSita=0,derek=0,sopirDerek=0,tahapDerek=0,bawaan=0; static uint32_t waktuDerek=0;
static const float LELANG[3]={-1336.0f,-3044.0f,13.9f}; // apron hanggar LSIA, perkiraan
// Adegan hukuman mati di gurun (lapangan terbang Sandy Shores, perkiraan)
static const float GURUN[3]={1700.0f,3250.0f,41.0f};
static const int ALGOJO=8;
static int adegan=0,nTerpidana=0,terpidana[BALAP],algojo[ALGOJO],mobilAdegan=0,mobilJuara=0;
static uint32_t waktuAdegan=0;
static V3 asalAdegan;
// Polisi: pistol memecah satu ban, 1 heli menembak basoka tiap 25 detik.
static uint32_t gelombangBerikut=0;
static int buron=-1;
// Proyektil senjata khusus heli 0
static int khususSasaran=-1; static uint32_t khususMulai=0; static V3 khususAsal;
static const uint32_t KHUSUS_TERBANG=1500;
static uint32_t tertinggal[POL],diamSejak[BALAP],apiBerikut=0;
static uint32_t peringatan[BALAP];
static int duri=0,blokir[2]={-1,-1},giliran=0; static uint32_t duriHabis=0,blokirHabis=0,rintangBerikut=0;
static bool turunKeluar[BALAP]; // sudah disuruh keluar mobil
static uint32_t gugurBerikut=0; // waktu paling cepat untuk tangkap/ledak berikutnya
static const uint32_t JEDA_TANGKAP=90000; // jarak minimal antar penangkapan
static bool bisaTangkap(uint32_t now){return now>=gugurBerikut&&sisaElim>0;}
static const float* tujuan(int i){return titik(tahap[i]);}
// NOS, senjata pelumpuh, dan urutan balap
static const int NEON[7][3]={{0,255,255},{255,0,255},{0,255,60},{255,40,0},{40,80,255},{255,220,0},{150,0,255}};
static uint32_t nosSampai[BALAP],nosBoleh[BALAP],lajuBerikut=0,gantiSasaran[POL];
static int sinarUnit=-1,sinarSasaran=-1; static uint32_t sinarSampai=0,sinarBerikut=0;
static float rusak[BALAP][4],rusakLot[BALAP][4];
static V3 lajuLalu[BALAP]; static uint32_t cekTabrak[BALAP];
static int peringkat[BALAP],naik[BALAP]; static float barisY[BALAP]; static uint32_t naikSampai[BALAP],urutCek=0;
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
static void tulis(const char* t,float x,float y,float skala,int r,int g,int b,int alfa=255){
    call<SET_TEXT_FONT>(4);call<SET_TEXT_SCALE>(bits(0.0f),bits(skala));
    call<SET_TEXT_COLOUR>(r,g,b,alfa);call<SET_TEXT_OUTLINE>();
    call<BEGIN_TEXT_COMMAND_DISPLAY_TEXT>(ptr("STRING"));
    call<ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME>(ptr(t));
    call<END_TEXT_COMMAND_DISPLAY_TEXT>(bits(x),bits(y));
}
// Notifikasi tengah layar: diantrekan, satu per satu, 3 detik, warna mengikuti cat mobil (urut WARNA di modif).
static const char* const MOBIL[BALAP]={"PEGASSI ZENTORNO","PROGEN T20","GROTTI TURISMO R","PEGASSI OSIRIS",
    "OVERFLOD ENTITY XF","TRUFFADE ADDER","GROTTI FURIA","PEGASSI VACCA","GROTTI CHEETAH","BENEFACTOR KRIEGER",
    "PROGEN TYRUS","VAPID FMJ","PEGASSI REAPER","PEGASSI TEMPESTA","PFISTER 811","GROTTI X80 PROTO",
    "PROGEN ITALI GTB","TRUFFADE NERO","DEWBAUCHEE VAGNER","OCELOT XA-21"};
struct Kabar{int i;const char* judul;};
static Kabar antre[BALAP]; static int kepala=0,isiAntre=0; static uint32_t kabarMulai=0;
static void umumkan(int i,const char* judul){
    if(isiAntre>=BALAP)return;
    antre[(kepala+isiAntre)%BALAP]={i,judul}; ++isiAntre;
}
static void kosongkanKabar(){kepala=isiAntre=0;kabarMulai=0;}
static void gambarKabar(uint32_t now){
    static const int RGB[10][3]={{170,170,170},{230,30,30},{255,130,0},{255,220,0},{120,255,60},
        {40,90,255},{80,190,255},{240,190,40},{255,60,180},{170,80,255}};
    if(!isiAntre)return;
    if(!kabarMulai)kabarMulai=now;
    const uint32_t lama=now-kabarMulai;
    if(lama>=3000){kepala=(kepala+1)%BALAP;--isiAntre;kabarMulai=0;return;}
    // 300 ms masuk, 300 ms keluar: memudar, membesar, dan bergeser.
    float k=lama<300?lama/300.0f:lama>2700?(3000-lama)/300.0f:1.0f;
    k=k*k*(3.0f-2.0f*k);
    const Kabar& a=antre[kepala]; const int* w=RGB[a.i%10];
    const int alfa=int(255*k); const float geser=(1.0f-k)*(lama<300?0.06f:-0.06f),besar=0.8f+0.2f*k;
    call<SET_TEXT_CENTRE>(1); tulis(a.judul,0.5f,0.40f+geser,0.65f*besar,255,255,255,alfa);
    call<SET_TEXT_CENTRE>(1); tulis(MOBIL[a.i],0.5f,0.45f+geser,1.0f*besar,w[0],w[1],w[2],alfa);
    call<SET_TEXT_CENTRE>(1); tulis(NAMA[a.i],0.5f,0.52f+geser,0.45f*besar,w[0],w[1],w[2],alfa);
}
static void info(const char* t,uint32_t now){pesan=t;pesanSampai=now+5000;}
static bool balapHidup(int i){return !status[i]&&hidup(mobil[i])&&hidup(sopir[i]);}
// Daftar nama di samping minimap: putih/kuning = hidup, merah = mati.
static void daftarPilih(){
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
static char* sambung(char* d,const char* a);
static char* sambungAngka(char* d,int h);
// Urutan balap: naik/turun bergeser halus seperti papan F1.
static void daftarNama(uint32_t now){
    if(fase==MENU){daftarPilih();return;}
    if(fase==BALAPAN&&now>=urutCek){
        urutCek=now+500;
        float skor[BALAP];
        for(int i=0;i<BALAP;++i){
            skor[i]=-1e9f-i;
            if(!balapHidup(i))continue;
            const V3 m=posisi(mobil[i]); const float* c=tujuan(i);
            skor[i]=tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
        }
        for(int i=0;i<BALAP;++i){
            int r=0;
            for(int k=0;k<BALAP;++k)if(skor[k]>skor[i]||(skor[k]==skor[i]&&k<i))++r;
            if(r!=peringkat[i]&&balapHidup(i)&&now-mulai>3000){naik[i]=peringkat[i]-r;naikSampai[i]=now+2000;}
            peringkat[i]=r;
        }
    }
    for(int i=0;i<BALAP;++i){
        barisY[i]+=(0.30f+peringkat[i]*0.033f-barisY[i])*0.12f;
        const float y=barisY[i]; const bool h=balapHidup(i);
        const bool baru=h&&now<naikSampai[i]; const bool maju=naik[i]>0;
        static char t[BALAP][48];
        sambung(sambung(sambungAngka(sambung(t[i],"P"),peringkat[i]+1),"  "),NAMA[i]);
        const int r=!h?230:baru?(maju?60:255):255,g=!h?40:baru?(maju?255:150):255,bl=!h?40:baru?60:(i==nonton?0:255);
        tulis(t[i],baru?0.182f:0.175f,y,0.33f,r,g,bl);
        if(i==jagoan)tulis("$",0.165f,y,0.33f,80,255,80);
        if(!h)tulis(status[i]==3?"MELEDAK":"DITANGKAP",0.31f,y,0.33f,230,40,40);
        else if(baru){
            static char n[BALAP][16];
            sambungAngka(sambung(n[i],maju?"NAIK +":"TURUN -"),maju?naik[i]:-naik[i]);
            tulis(n[i],0.31f,y,0.33f,r,g,bl);
        }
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
static void bersihkanAdegan();
static void hapusDuri();
static void bubarkanBlokir();
static void lepas(){
    turun(); bersihkanAdegan(); hapusDuri(); bubarkanBlokir(); fase=SANTAI; jagoan=-1; polisiJalan=false; satuSejak=0;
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
    const float* c=tujuan(i);
    call<TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE>(sopir[i],mobil[i],bits(c[0]),bits(c[1]),bits(c[2]),bits(NGEBUT),524348,bits(20.0f));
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
    call<SET_VEHICLE_MOD_KIT>(v,0);
    call<SET_VEHICLE_WHEEL_TYPE>(v,7); // velg high-end
    // spoiler, bodykit, suspensi (15), velg (23), livery (48). Tanpa mesin/rem/transmisi/turbo.
    const int slotMod[]={0,1,2,3,4,6,7,8,9,10,15,23,48};
    for(int m:slotMod){
        const int n=int(call<GET_NUM_VEHICLE_MODS>(v,m));
        if(n<=0)continue;
        call<SET_VEHICLE_MOD>(v,m,m==0?n-1:(i*3+m)%n,0);
    }
    const int nl=int(call<GET_VEHICLE_LIVERY_COUNT>(v));
    if(nl>0)call<SET_VEHICLE_LIVERY>(v,i%nl);
    call<SET_VEHICLE_COLOURS>(v,WARNA[i%10],WARNA[(i+3)%10]);
    for(int k=0;k<4;++k)call<SET_VEHICLE_NEON_ENABLED>(v,k,1);
    const int* c=NEON[i%7];
    call<SET_VEHICLE_NEON_COLOUR>(v,c[0],c[1],c[2]);
}
static int buatKendaraan(uint32_t model,const V3& p,float arah){
    const int v=int(call<CREATE_VEHICLE>(model,bits(p.x),bits(p.y),bits(p.z+0.5f),bits(arah),0,0));
    if(!v)return 0;
    call<SET_ENTITY_AS_MISSION_ENTITY>(v,1,1); // jangan dihapus game
    call<SET_VEHICLE_ENGINE_ON>(v,1,1,0);kebal(v,1);
    return v;
}
static int modelGagal=-1;
static bool muatSemua(){
    bool siap=true;
    modelGagal=-1;
    for(int i=0;i<BALAP;++i)if(!muat(SUPER[i])){siap=false;modelGagal=i;}
    const uint32_t lain[]={POLISI,SOPIR,COP,HELIPOL,VAN};
    for(uint32_t m:lain)siap&=muat(m);
    return siap;
}
// Semua mobil muncul di belakang bandar dalam keadaan diam.
static bool munculkan(){
    if(ada(mobilJuara)){call<FREEZE_ENTITY_POSITION>(mobilJuara,0);call<SET_VEHICLE_AS_NO_LONGER_NEEDED>(ptr(&mobilJuara));}
    mobilJuara=0;
    int jadi=0;
    const float arah=real(uint32_t(call<GET_ENTITY_HEADING>(bandar)));
    for(int i=0;i<BALAP;++i){status[i]=0;kena[i]=0;mogokSampai[i]=0;banPecah[i]=false;}
    buron=-1;
    for(int i=0;i<BALAP;++i)peringatan[i]=0;
    blokir[0]=blokir[1]=-1;rintangBerikut=0;khususSasaran=-1;
    gelombangBerikut=pengejarBerikut=0;ledakRoket=0;kosongkanKabar();berhenti=false;apiBerikut=0;
    for(int j=0;j<POL;++j)tembakPol[j]=0;
    for(int j=0;j<HP;++j){tembakHeli[j]=reloadHeli[j]=0;bidik[j]=-1;}
    slotHeli=0;giliran=0;
    for(int i=0;i<BALAP;++i)diamSejak[i]=0;
    for(int i=0;i<BALAP;++i){turunKeluar[i]=false;nosSampai[i]=nosBoleh[i]=naikSampai[i]=0;
        peringkat[i]=i;naik[i]=0;barisY[i]=0.30f+i*0.033f;}
    sinarSasaran=-1;sinarBerikut=0;lajuBerikut=0;urutCek=0;
    for(int i=0;i<BALAP;++i){cekTabrak[i]=0;for(int k=0;k<4;++k)rusak[i][k]=0;}
    for(int i=0;i<BALAP;++i){ // polisi muncul belakangan, bertahap
        const V3 pos=offset(bandar,i%2?-8.5f:-4.0f,-9.0f*(i/2),-1.0f);
        mobil[i]=buatKendaraan(SUPER[i],pos,arah);
        if(!mobil[i])continue;
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
        modif(mobil[i],i);
        call<SET_VEHICLE_TYRES_CAN_BURST>(mobil[i],1);
        kebal(mobil[i],0); // tanpa armor
        call<FREEZE_ENTITY_POSITION>(mobil[i],1);
        sopir[i]=orang(mobil[i],SOPIR,-1);
        if(!sopir[i])continue;
        kebal(sopir[i],1);
        blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
        if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],1);beriNama(blip[i],NAMA[i]);}
        tahap[i]=0;++jadi;
    }
    // Hanya 8 atau 9 yang meledak, sisanya ditangkap.
    sisaElim=jadi-1; sisaLedak=8+int(cek/1000%2);
    return jadi>=2;
}
// 50 detik setelah start: blokade polisi dipasang, heli polisi datang.
static void mulaiKejar(uint32_t now){
    polisiJalan=true; ledakTerakhir=now; ledakRoket=now;
    slotHeli=now+10000; // tembakan pertama 10 detik setelah heli datang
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
    const V3 m=posisi(mobil[t]);const float* c=tujuan(t);
    const float dx=c[0]-m.x,dy=c[1]-m.y,d=__builtin_sqrtf(dx*dx+dy*dy);
    if(d<1.0f)return false;
    if(!titikJalan({m.x+dx/d*jauh,m.y+dy/d*jauh,m.z},p,arah))return false;
    if(jarak2(p,posisi(ped()))<220.0f*220.0f)return false;
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(p,posisi(mobil[i]))<200.0f*200.0f)return false;
    return true;
}
static void hapusUnit(int j){
    const int c=BALAP+j;
    hapusBlip(blip[c]);
    if(ada(penembak[j]))call<DELETE_ENTITY>(ptr(&penembak[j]));
    if(ada(sopir[c]))call<DELETE_ENTITY>(ptr(&sopir[c]));
    if(ada(mobil[c]))call<DELETE_ENTITY>(ptr(&mobil[c]));
    penembak[j]=sopir[c]=mobil[c]=0;sasaran[j]=-1;
}
// Skor kemajuan: makin besar makin di depan.
static float maju(int i){
    const V3 m=posisi(mobil[i]); const float* c=tujuan(i);
    return tahap[i]*100000.0f-__builtin_sqrtf((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1]));
}
// Pembalap hidup diurutkan dari yang paling tertinggal.
static int urutBelakang(int* u){
    float skor[BALAP]; int n=0;
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const float s=maju(i); int k=n++;
        while(k>0&&skor[k-1]>s){skor[k]=skor[k-1];u[k]=u[k-1];--k;}
        skor[k]=s;u[k]=i;
    }
    return n;
}
static bool modelPolisiSiap(){
    const bool m1=muat(POLISI),m2=muat(SUV),m3=muat(MOTOR),m4=muat(COP);
    return m1&&m2&&m3&&m4;
}
static bool buatUnit(int j,const V3& p,float arah){
    const int i=BALAP+j;
    mobil[i]=buatKendaraan(jenisPolisi(j),p,arah);
    if(!mobil[i])return false;
    call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
    sopir[i]=orang(mobil[i],COP,-1);kebal(sopir[i],1);
    call<SET_VEHICLE_SIREN>(mobil[i],1);
    penembak[j]=jenisPolisi(j)!=MOTOR?orang(mobil[i],COP,1):0;senjata(penembak[j],PISTOL);
    blip[i]=int(call<ADD_BLIP_FOR_ENTITY>(mobil[i]));
    if(blip[i]){call<SET_BLIP_COLOUR>(blip[i],3);beriNama(blip[i],"Polisi");}
    sasaran[j]=-1;pindah[i]=cek;tertinggal[j]=0;
    return true;
}
static bool grupKosong(int g){
    return !ada(mobil[BALAP+g*3])&&!ada(mobil[BALAP+g*3+1])&&!ada(mobil[BALAP+g*3+2]);
}
// Blokade: 3 unit melintang jauh di depan, celah di tengah, tidak pernah berpindah.
// Dicoba dari rombongan paling belakang dulu.
static void tambahBlokade(uint32_t now){
    if(now<gelombangBerikut)return;
    int g=-1;
    for(int k=0;k<BLOK/3;++k)if(grupKosong(k)){g=k;break;}
    if(g<0||!modelPolisiSiap())return;
    gelombangBerikut=now+2000;
    int u[BALAP];const int n=urutBelakang(u);
    V3 p;float arah=0;bool dapat=false;
    for(int k=0;k<n&&k<4&&!dapat;++k){
        if(!posDepan(u[k],400.0f,p,arah))continue;
        dapat=true;
        for(int j=0;j<BLOK;++j) // jangan menumpuk dengan blokade lain
            if(ada(mobil[BALAP+j])&&jarak2(p,posisi(mobil[BALAP+j]))<300.0f*300.0f){dapat=false;break;}
    }
    if(!dapat)return;
    static const float SAMPING[3]={-5.0f,5.0f,-10.0f};
    V3 pos[3]={p,p,p};
    for(int q=0;q<3;++q){
        const int j=g*3+q,i=BALAP+j;
        if(!buatUnit(j,pos[q],arah))break;
        if(q==0){
            for(int m=0;m<3;++m)pos[m]=offset(mobil[i],SAMPING[m],0,-0.5f);
            call<SET_ENTITY_COORDS>(mobil[i],bits(pos[0].x),bits(pos[0].y),bits(pos[0].z+0.5f),0,0,0,0);
        }
        call<SET_ENTITY_HEADING>(mobil[i],bits(arah+(q%2?-90.0f:90.0f)));
        call<SET_VEHICLE_ON_GROUND_PROPERLY>(mobil[i]);
        call<FREEZE_ENTITY_POSITION>(mobil[i],1);
    }
    gelombangBerikut=now+6000;
}
// Pengejar: muncul jauh di belakang pembalap paling tertinggal, di luar pandangan.
static void tambahPengejar(uint32_t now){
    if(now<pengejarBerikut||!grupKosong(BLOK/3)||!modelPolisiSiap())return;
    pengejarBerikut=now+3000;
    int u[BALAP];if(!urutBelakang(u))return;
    V3 p;float arah;
    if(!titikJalan(offset(mobil[u[0]],0,-260.0f,0),p,arah)||jarak2(p,posisi(ped()))<220.0f*220.0f)return;
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(p,posisi(mobil[i]))<200.0f*200.0f)return;
    arah=real(uint32_t(call<GET_ENTITY_HEADING>(mobil[u[0]])));
    for(int q=0;q<3;++q){
        const V3 s={p.x,p.y,p.z};
        if(!buatUnit(BLOK+q,s,arah))break;
        if(q){const V3 b=offset(mobil[BALAP+BLOK],0,-12.0f*q,0);
            call<SET_ENTITY_COORDS>(mobil[BALAP+BLOK+q],bits(b.x),bits(b.y),bits(b.z),0,0,0,0);}
    }
    pengejarBerikut=now+20000;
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
    for(int i=0;i<BALAP;++i)if(mogokSampai[i]&&balapHidup(i)){
        mogokSampai[i]=0;call<SET_VEHICLE_ENGINE_ON>(mobil[i],1,1,0);jalankan(i);
    }
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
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
}
// Pembalap yang mogok total keluar mobil dan angkat tangan.
static void adeganTangkap(uint32_t now){
    for(int i=0;i<BALAP;++i){
        if(status[i]!=1||!hidup(sopir[i]))continue;
        const uint32_t lama=now-waktuSerah[i];
        if(lama<2500)continue; // tunggu mobil benar-benar berhenti
        if(!turunKeluar[i]){
            turunKeluar[i]=true;
            call<CLEAR_PED_TASKS>(sopir[i]);
            call<TASK_LEAVE_VEHICLE>(sopir[i],mobil[i],256);
            continue;
        }
        const bool diDalam=ya(call<IS_PED_IN_ANY_VEHICLE>(sopir[i],0));
        if(diDalam&&lama<9000)continue;
        if(diDalam){ // cadangan kalau pintunya terhalang
            const V3 k=offset(mobil[i],-3.0f,0,0);
            call<CLEAR_PED_TASKS_IMMEDIATELY>(sopir[i]);
            call<SET_ENTITY_COORDS>(sopir[i],bits(k.x),bits(k.y),bits(k.z),0,0,0,0);
        }
        status[i]=2; umumkan(i,"RACER CAPTURED");
        call<TASK_HANDS_UP>(sopir[i],-1,0,-1,0);
    }
}
static void singkirkan(int i,uint32_t now,bool ledak=false){
    if(ledak){
        kebal(mobil[i],0); call<SET_ENTITY_PROOFS>(mobil[i],0,0,0,0,0,0,0,0); call<EXPLODE_VEHICLE>(mobil[i],1,0);
        status[i]=3; if(sisaLedak>0)--sisaLedak; umumkan(i,"SUPERCAR ELIMINATED");
    }else{ // mobil gagal menyala: berhenti, lalu pengemudi keluar angkat tangan
        status[i]=1; waktuSerah[i]=now;
        call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(0.0f));
        call<SET_VEHICLE_HANDBRAKE>(mobil[i],1);
        call<SET_VEHICLE_ENGINE_ON>(mobil[i],0,1,1);
        call<SET_VEHICLE_UNDRIVEABLE>(mobil[i],1);
        gugurBerikut=now+JEDA_TANGKAP;
    }
    --sisaElim; buron=-1; mogokSampai[i]=0; hapusBlip(blip[i]);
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
// Hanya satu ban depan per mobil.
static void pecahBan(int i){
    if(banPecah[i])return;
    banPecah[i]=true;
    call<SET_VEHICLE_TYRES_CAN_BURST>(mobil[i],1);
    call<SET_VEHICLE_TYRE_BURST>(mobil[i],i%2,0,bits(1000.0f));
}
// Pistol polisi, peluang kena 55%. Kena: satu ban pecah + mogok 3 detik. Kena 3x: mogok total.
static void tembakPistol(int j,int t,uint32_t now){
    const int c=BALAP+j;
    const bool kenaKah=rnd(100)<55;
    const V3 a=offset(mobil[c],0,2.8f,0.8f);V3 b=posisi(mobil[t]);b.z+=0.5f;
    if(!kenaKah)b.x+=2.5f;
    call<SHOOT_SINGLE_BULLET_BETWEEN_COORDS>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),
        0,1,PISTOL,penembak[j]?penembak[j]:sopir[c],1,0,bits(200.0f));
    tembakPol[j]=now;
    if(!kenaKah)return;
    if(!peringatan[t]){peringatan[t]=now;info("Polisi menembaki pembalap",now);}
    if(++kena[t]>=3){
        if(bisaTangkap(now)){singkirkan(t,now);return;}
        kena[t]=2;
    }
    pecahBan(t);
    call<SET_VEHICLE_ENGINE_ON>(mobil[t],0,1,1); // mogok sebentar
    mogokSampai[t]=now+3000;
}
static void hapusDuri(){if(ada(duri))call<DELETE_ENTITY>(ptr(&duri));duri=0;}
// Tiap frame: ban pecah kalau mobil melindas spike strip.
static void cekDuri(uint32_t now){
    if(!duri)return;
    if(now>=duriHabis||!ada(duri)){hapusDuri();return;}
    const V3 d=posisi(duri);
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i)||jarak2(posisi(mobil[i]),d)>4.0f*4.0f)continue;
        pecahBan(i);
        info("Spike strip kena! Ban pecah",now);
        hapusDuri();
        if(++kena[i]>=3){if(bisaTangkap(now))singkirkan(i,now);else kena[i]=2;}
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
// Roket heli biasa sengaja jatuh di samping sasaran: ledakan sinematik, tidak mengeliminasi.
static bool tembakMeleset(int j,int t,uint32_t now){
    const float laju=real(uint32_t(call<GET_ENTITY_SPEED>(mobil[t])));
    const V3 b=offset(mobil[t],(j%2?14.0f:-14.0f),laju,-0.5f);
    for(int i=0;i<BALAP;++i)if(balapHidup(i)&&jarak2(b,posisi(mobil[i]))<11.0f*11.0f)return false;
    const V3 a=offset(heli[j],0,6.0f,-2.0f);
    call<SHOOT_SINGLE_BULLET_BETWEEN_COORDS>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),
        0,1,ROKET,gunner[j],1,0,bits(250.0f));
    tembakHeli[j]=now;
    return true;
}
// Tiga heli bergiliran: satu tembakan tiap 10 detik, reload 15 detik (heli 0: senjata khusus, 30 detik).
static void heliKejar(uint32_t now){
    static const float POSISI[HP][3]={{0.0f,-45.0f,40.0f},{-35.0f,-60.0f,48.0f},{35.0f,-75.0f,56.0f}};
    for(int j=0;j<HP;++j){
        if(!hidup(heli[j])||!hidup(pilot[j]))continue;
        if(bidik[j]>=0&&balapHidup(bidik[j]))continue;
        const int t=pilihBuron(now+j*7919);
        if(t<0)return;
        bidik[j]=t;
        call<TASK_HELI_CHASE>(pilot[j],sopir[t],bits(POSISI[j][0]),bits(POSISI[j][1]),bits(POSISI[j][2]));
    }
    if(now<slotHeli||khususSasaran>=0)return;
    const int j=giliran;
    if(!hidup(heli[j])||!hidup(gunner[j])){giliran=(j+1)%HP;return;}
    if(now<reloadHeli[j])return;
    float d;const int t=terdekat(posisi(heli[j]),d);
    if(t<0||d>350.0f*350.0f){giliran=(j+1)%HP;return;}
    if(j==0&&sisaElim>0&&sisaLedak>0){
        khususSasaran=t;khususMulai=now;khususAsal=offset(heli[0],0,4.0f,-2.0f);
        info("Senjata khusus heli ditembakkan!",now);
    }else{
        if(!ya(call<HAS_WEAPON_ASSET_LOADED>(ROKET))||!tembakMeleset(j,t,now))return;
    }
    reloadHeli[j]=now+(j==0?30000:15000);
    slotHeli=now+10000;giliran=(j+1)%HP;
}
// Tiap frame: bola energi ungu mengejar sasaran, meledak saat sampai. Plus indikator reload.
static void efekKhusus(uint32_t now){
    if(!polisiJalan||berhenti)return;
    static char t[64];
    if(!sisaLedak)tulis("SENJATA HELI: HABIS",0.76f,0.08f,0.4f,170,170,170);
    else if(now<reloadHeli[0]){
        sambung(sambungAngka(sambung(t,"SENJATA HELI: "),int((reloadHeli[0]-now+999)/1000))," dtk");
        tulis(t,0.76f,0.08f,0.4f,255,140,0);
    }else tulis("SENJATA HELI: SIAP",0.76f,0.08f,0.4f,80,255,80);
    const int s=khususSasaran;
    if(s<0)return;
    if(!balapHidup(s)){khususSasaran=-1;return;}
    const float k=(now-khususMulai)/float(KHUSUS_TERBANG);
    if(k>=1.0f){
        khususSasaran=-1;
        if(sisaElim>0&&sisaLedak>0)singkirkan(s,now,true);
        return;
    }
    const V3 b=posisi(mobil[s]),a=khususAsal;
    const V3 p={a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,a.z+(b.z-a.z)*k};
    const float r=1.2f+0.4f*((now/60)%2);
    const float sb[6][3]={{r,0,0},{0,r,0},{0,0,r},{r*.6f,r*.6f,r*.6f},{-r*.6f,r*.6f,r*.6f},{r*.6f,-r*.6f,r*.6f}};
    for(const auto& v:sb)
        call<DRAW_LINE>(bits(p.x-v[0]),bits(p.y-v[1]),bits(p.z-v[2]),bits(p.x+v[0]),bits(p.y+v[1]),bits(p.z+v[2]),230,80,255,255);
    const float e=k>0.15f?k-0.15f:0.0f; // ekor
    call<DRAW_LINE>(bits(p.x),bits(p.y),bits(p.z),bits(a.x+(b.x-a.x)*e),bits(a.y+(b.y-a.y)*e),bits(a.z+(b.z-a.z)*e),255,200,255,200);
    call<DRAW_LIGHT_WITH_RANGE>(bits(p.x),bits(p.y),bits(p.z),200,60,255,bits(18.0f),bits(12.0f));
}
static void kejar(uint32_t now){
    call<REQUEST_WEAPON_ASSET>(ROKET,31,0);call<REQUEST_WEAPON_ASSET>(PISTOL,31,0);
    for(int i=0;i<BALAP;++i){
        if(!mogokSampai[i]||now<mogokSampai[i])continue;
        mogokSampai[i]=0;
        if(balapHidup(i)){call<SET_VEHICLE_ENGINE_ON>(mobil[i],1,1,0);jalankan(i);}
    }
    const bool pistolSiap=ya(call<HAS_WEAPON_ASSET_LOADED>(PISTOL));
    int u_[BALAP];const int hidupN=urutBelakang(u_);
    if(!hidupN)return;
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
        if(!hidup(sopir[c])||!hidup(mobil[c]))continue;
        const V3 u=posisi(mobil[c]);
        float d;const int t=terdekat(u,d);
        if(t<0)return;
        if(j>=BLOK){ // pengejar: target yang tertinggal, jaga jarak
            const int incar=u_[(j-BLOK)%(hidupN<3?hidupN:3)];
            if(sasaran[j]!=incar){sasaran[j]=incar;call<TASK_VEHICLE_CHASE>(sopir[c],sopir[incar]);
                call<SET_TASK_VEHICLE_CHASE_IDEAL_PURSUIT_DISTANCE>(sopir[c],bits(60.0f));}
            float batas=75.0f;
            if(jarak2(u,posisi(mobil[incar]))<35.0f*35.0f)
                batas=real(uint32_t(call<GET_ENTITY_SPEED>(mobil[incar])))*0.7f;
            call<SET_ENTITY_MAX_SPEED>(mobil[c],bits(batas));
        }
        if(pistolSiap&&d<110.0f*110.0f&&now-tembakPol[j]>=4000)tembakPistol(j,t,now);
        // Tertinggal jauh dan tidak terlihat: dibubarkan, penggantinya dipasang di depan.
        const bool jauhKah=j<BLOK?(now-pindah[c]>30000&&d>450.0f*450.0f):d>500.0f*500.0f;
        if(!jauhKah){tertinggal[j]=0;continue;}
        if(!tertinggal[j])tertinggal[j]=now;
        if(now-tertinggal[j]>5000&&jarak2(u,posisi(ped()))>200.0f*200.0f)hapusUnit(j);
    }
    heliKejar(now);
    const int depan=pilihBuron(now);
    if(depan>=0&&now>=rintangBerikut)pasangRintangan(depan,now);
}
// Satu mobil polisi membawa pemancar pelumpuh ala film Cars.
static void senjataPelumpuh(uint32_t now){
    if(sinarSasaran>=0){
        if(now<sinarSampai)return;
        const int t=sinarSasaran;sinarSasaran=-1;
        if(!balapHidup(t))return;
        if(bisaTangkap(now))singkirkan(t,now);
        else{ // belum jadwalnya: mesin berasap dan mogok 3 detik
            call<SET_VEHICLE_ENGINE_HEALTH>(mobil[t],bits(300.0f));
            call<SET_VEHICLE_ENGINE_ON>(mobil[t],0,1,1);mogokSampai[t]=now+3000;
        }
        return;
    }
    if(now<sinarBerikut)return;
    for(int j=0;j<POL;++j){
        const int c=BALAP+j;
        if(!hidup(mobil[c])||!hidup(sopir[c]))continue;
        float d;const int t=terdekat(posisi(mobil[c]),d);
        if(t<0||d>90.0f*90.0f)continue;
        sinarUnit=c;sinarSasaran=t;sinarSampai=now+2000;sinarBerikut=now+20000;
        info("Pemancar polisi mengunci pembalap!",now);
        return;
    }
}
// Kerusakan tabrakan dipaksa tampil: 0 depan, 1 belakang, 2 kiri, 3 kanan.
static void penyokkan(int v,int sisi,float parah){
    static const float T[4][2]={{0.0f,2.2f},{0.0f,-2.2f},{-1.0f,0.2f},{1.0f,0.2f}};
    static const int PINTU[4]={4,5,0,1}; // kap, bagasi, pintu kiri, pintu kanan
    call<SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED>(v,1);
    call<SET_VEHICLE_STRONG>(v,0);
    const float kuat=parah>2000.0f?2000.0f:parah;
    for(int k=-1;k<=1;++k){ // tiga titik supaya penyoknya lebar
        const float x=T[sisi][0]+(sisi<2?k*0.6f:0.0f),y=T[sisi][1]+(sisi<2?0.0f:k*0.8f);
        call<SET_VEHICLE_DAMAGE>(v,bits(x),bits(y),bits(0.2f),bits(kuat),bits(120.0f),1);
    }
    if(parah>900.0f){call<SMASH_VEHICLE_WINDOW>(v,sisi<2?6+sisi:sisi-2);}
    if(parah>1400.0f)call<SET_VEHICLE_DOOR_BROKEN>(v,PINTU[sisi],0);
}
// Tiap 100 ms: bentrok + perubahan laju mendadak = tabrakan di sisi itu.
static void cekBenturan(int i,uint32_t now){
    if(now-cekTabrak[i]<100)return;
    const bool baru=now-cekTabrak[i]>500; cekTabrak[i]=now;
    call<GET_ENTITY_SPEED_VECTOR>(mobil[i],1);
    const V3 l=hasil(),d={l.x-lajuLalu[i].x,l.y-lajuLalu[i].y,0}; lajuLalu[i]=l;
    if(baru||!ya(call<HAS_ENTITY_COLLIDED_WITH_ANYTHING>(mobil[i])))return;
    const float ax=d.x<0?-d.x:d.x,ay=d.y<0?-d.y:d.y,keras=ax>ay?ax:ay;
    if(keras<4.0f)return;
    const int sisi=ay>=ax?(d.y<0?0:1):(d.x>0?2:3);
    rusak[i][sisi]+=250.0f+keras*50.0f; // menumpuk: makin sering makin parah
    penyokkan(mobil[i],sisi,rusak[i][sisi]);
}
// Bantuan setir: "mata" di depan dan samping, lalu mobil didorong halus ke sisi kosong.
static uint32_t cekSetir[BALAP];
static bool adaBenda(int v,float x0,float y0,float x1,float y1,int jenis){
    const V3 a=offset(v,x0,y0,0.3f),b=offset(v,x1,y1,0.3f);
    static int kenaSinar,entitas; static uint64_t ujung[3],normal[3]; kenaSinar=0;
    const int h=int(call<START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE>(bits(a.x),bits(a.y),bits(a.z),bits(b.x),bits(b.y),bits(b.z),jenis,v,7));
    call<GET_SHAPE_TEST_RESULT>(h,ptr(&kenaSinar),ptr(ujung),ptr(normal),ptr(&entitas));
    return kenaSinar!=0;
}
static void bantuSetir(int i,uint32_t now){
    if(now-cekSetir[i]<150||mogokSampai[i])return;
    cekSetir[i]=now;
    const int v=mobil[i];
    const float laju=real(uint32_t(call<GET_ENTITY_SPEED>(v)));
    if(laju<8.0f)return;
    const float pandang=10.0f+laju*0.6f; // makin kencang makin jauh melihat
    float dorong=0.0f;
    if(adaBenda(v,0,2.5f,0,pandang,2)){ // mobil di depan: ambil sisi yang kosong
        if(!adaBenda(v,-1.0f,1.0f,-4.0f,pandang,1|2|16))dorong=-1.2f;
        else if(!adaBenda(v,1.0f,1.0f,4.0f,pandang,1|2|16))dorong=1.2f;
    }
    // Pembatas atau tembok di samping / serong depan.
    const bool kiri=adaBenda(v,0,1.0f,-2.6f,1.0f,1|16)||adaBenda(v,-0.9f,2.0f,-2.6f,pandang*0.6f,1|16);
    const bool kanan=adaBenda(v,0,1.0f,2.6f,1.0f,1|16)||adaBenda(v,0.9f,2.0f,2.6f,pandang*0.6f,1|16);
    if(kiri&&!kanan)dorong=1.0f;
    else if(kanan&&!kiri)dorong=-1.0f;
    if(dorong!=0.0f)
        call<APPLY_FORCE_TO_ENTITY>(v,1,bits(dorong),bits(0.0f),bits(0.0f),bits(0.0f),bits(0.0f),bits(0.0f),0,1,1,1,0,1);
}
// Dipanggil tiap frame: sinar, NOS, dan laju tiap pembalap yang berubah-ubah.
static void efekBalap(uint32_t now){
    if(sinarSasaran>=0&&hidup(mobil[sinarUnit])&&balapHidup(sinarSasaran)){
        const V3 a=posisi(mobil[sinarUnit]),b=posisi(mobil[sinarSasaran]);
        for(int n=-1;n<=1;++n)
            call<DRAW_LINE>(bits(a.x+n*0.15f),bits(a.y),bits(a.z+1.2f),bits(b.x+n*0.15f),bits(b.y),bits(b.z),120,255,120,255);
        call<DRAW_LIGHT_WITH_RANGE>(bits(b.x),bits(b.y),bits(b.z+1.0f),120,255,120,bits(8.0f),bits(6.0f));
    }
    const bool ganti=now>=lajuBerikut; if(ganti)lajuBerikut=now+8000;
    call<REQUEST_NAMED_PTFX_ASSET>(ptr("core"));
    const bool ptfx=ya(call<HAS_NAMED_PTFX_ASSET_LOADED>(ptr("core")));
    const bool semburan=now>=apiBerikut; if(semburan)apiBerikut=now+60;
    const V3 saya=posisi(ped());
    for(int i=0;i<BALAP;++i){
        if(!balapHidup(i))continue;
        const int v=mobil[i];
        cekBenturan(i,now);
        bantuSetir(i,now);
        // Laju dasar tiap pembalap beda; yang di belakang dapat sedikit tambahan.
        if(ganti&&!nosSampai[i])call<SET_ENTITY_MAX_SPEED>(v,bits((140+(i*7)%16+rnd(8)+peringkat[i]/2)*0.44704f));
        const float jalanSkrg=real(uint32_t(call<GET_ENTITY_SPEED>(v)));
        if(jalanSkrg>2.0f||mogokSampai[i])diamSejak[i]=0; // berhenti tanpa alasan: beri perintah lagi
        else if(!diamSejak[i])diamSejak[i]=now;
        else if(now-diamSejak[i]>4000){diamSejak[i]=0;call<SET_VEHICLE_ENGINE_ON>(v,1,1,0);jalankan(i);}
        if(!nosSampai[i]&&now>=nosBoleh[i]&&!mogokSampai[i]){
            bool pakai=sinarSasaran==i||khususSasaran==i||(jalanSkrg>25.0f&&rnd(1000)<3);
            const V3 m=posisi(v);
            for(int j=0;j<POL&&!pakai;++j)
                pakai=ada(mobil[BALAP+j])&&jarak2(m,posisi(mobil[BALAP+j]))<15.0f*15.0f;
            if(pakai){
                nosSampai[i]=now+3000;nosBoleh[i]=now+12000;
                float laju=jalanSkrg+15.0f;
                if(laju>NOS)laju=NOS;
                call<SET_ENTITY_MAX_SPEED>(v,bits(NOS));
                call<SET_VEHICLE_FORWARD_SPEED>(v,bits(laju));
            }
        }
        if(!nosSampai[i])continue;
        if(now>=nosSampai[i]){nosSampai[i]=0;call<SET_ENTITY_MAX_SPEED>(v,bits(NGEBUT));continue;}
        if(jarak2(saya,posisi(v))>150.0f*150.0f)continue; // terlalu jauh untuk terlihat
        const int* w=NEON[i%7]; const V3 k=offset(v,0,-2.6f,0.2f);
        call<DRAW_LIGHT_WITH_RANGE>(bits(k.x),bits(k.y),bits(k.z),w[0],w[1],w[2],bits(5.0f),bits(10.0f));
        if(!ptfx||!semburan)continue;
        const float besar=1.6f+rnd(8)*0.1f; // api berkedip
        for(int s=-1;s<=1;s+=2){ // dua knalpot
            call<USE_PARTICLE_FX_ASSET>(ptr("core"));
            call<SET_PARTICLE_FX_NON_LOOPED_COLOUR>(bits(w[0]/255.0f),bits(w[1]/255.0f),bits(w[2]/255.0f));
            call<START_PARTICLE_FX_NON_LOOPED_ON_ENTITY>(ptr("veh_backfire"),v,bits(s*0.45f),bits(-2.3f),bits(0.15f),
                bits(0.0f),bits(0.0f),bits(0.0f),bits(besar),0,0,0);
        }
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
    const int p=ped(); if(!p||adegan)return;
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
        if(!siap)tulis(modelGagal>=0?MOBIL[modelGagal]:"Memuat model...",0.35f,0.17f,0.4f,255,80,80);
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
        fase=BALAPAN; aktif=true; mulai=now; gugurBerikut=now+JEDA_TANGKAP;
        for(int i=0;i<BALAP;++i){
            if(!balapHidup(i))continue;
            call<FREEZE_ENTITY_POSITION>(mobil[i],0);
            call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(20.0f));
            call<SET_DRIVER_ABILITY>(sopir[i],bits(0.75f+(i*3%6)*0.05f));
            call<SET_DRIVER_AGGRESSIVENESS>(sopir[i],bits(0.15f+(i*7%10)*0.06f));
            call<SET_ENTITY_MAX_SPEED>(mobil[i],bits(NGEBUT));
            jalankan(i);
        }
    }else if(now-waktuGo<1500)tulis("GO!",0.47f,0.3f,1.6f,80,255,80);
}

static bool init(){return engine==1611||engine==1730;}
static int rnd(int n);
static char* sambung(char* d,const char* a);
static char* sambungAngka(char* d,int h);
// Satu baris petak parkir: titik petak pertama + jarak ke petak sebelahnya.
// Setelah dikunci di game, angka di layar bisa ditulis tetap di sini.
static float geserX=3.4f,geserY=0.0f,arahParkir=0.0f;
static bool tempatSiap=false; static int langkahKunci=0;
static V3 slot(int i){return {SITA[0]+geserX*i,SITA[1]+geserY*i,SITA[2]+0.5f};}
// Berdiri di tengah petak, hadap sesuai arah parkir, tahan D-pad bawah 2 detik.
// Ulangi di petak sebelahnya.
static void kunciParkir(uint32_t now){
    static uint32_t tahanSejak=0; static bool sudah=false; static char teks[128];
    const int p=ped(); if(!p||ya(call<IS_PED_IN_ANY_VEHICLE>(p,0)))return;
    const V3 v=posisi(p);
    const float dx=v.x-SITA[0],dy=v.y-SITA[1];
    if(langkahKunci==0&&dx*dx+dy*dy>500.0f*500.0f)return;
    if(!tempatSiap)tulis(langkahKunci?"Pindah ke petak SEBELAH, tahan D-pad bawah":
        "Berdiri di petak parkir pertama, tahan D-pad bawah",0.3f,0.07f,0.4f,255,220,0);
    call<DISABLE_CONTROL_ACTION>(0,19,1);
    if(!ya(call<IS_DISABLED_CONTROL_PRESSED>(0,19))){tahanSejak=0;sudah=false;return;}
    if(!tahanSejak)tahanSejak=now;
    if(sudah||now-tahanSejak<2000)return;
    sudah=true;
    if(langkahKunci==0){
        SITA[0]=v.x;SITA[1]=v.y;SITA[2]=v.z-1.0f;
        arahParkir=real(uint32_t(call<GET_ENTITY_HEADING>(p)));
        langkahKunci=1;tempatSiap=false;info("Petak pertama tersimpan",now);
    }else{
        if(dx*dx+dy*dy<2.0f*2.0f||dx*dx+dy*dy>8.0f*8.0f){info("Harus di petak tepat sebelahnya",now);return;}
        geserX=dx;geserY=dy;langkahKunci=0;tempatSiap=true;hapusBlip(blipSita);
        for(int i=0;i<BALAP;++i)if(ada(lelang[i])){call<FREEZE_ENTITY_POSITION>(lelang[i],1);diam[i]=true;}
        char* d=sambung(teks,"Parkir terkunci. X ");
        const float a[6]={SITA[0],SITA[1],SITA[2],arahParkir,geserX*100.0f,geserY*100.0f};
        const char* nama[6]={""," Y "," Z "," H "," GX "," GY "};
        for(int k=0;k<6;++k){
            d=sambung(d,nama[k]);
            if(a[k]<0)d=sambung(d,"-");
            d=sambungAngka(d,int(a[k]<0?-a[k]:a[k]));
        }
        info(teks,now);pesanSampai=now+30000; // screenshot lalu kirim
    }
}
// Mobil sitaan dan bangkai asli dipindah ke lot, kerusakannya ikut.
static void kecepatanNormal(int v){
    call<MODIFY_VEHICLE_TOP_SPEED>(v,bits(0.0f));
    call<SET_ENTITY_MAX_SPEED>(v,bits(540.0f));
}
static void sita(int i){
    if(!ada(mobil[i]))return;
    kecepatanNormal(mobil[i]);
    for(int k=0;k<4;++k){rusakLot[i][k]=rusak[i][k];if(rusak[i][k]>0)penyokkan(mobil[i],k,rusak[i][k]);}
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
// ---------- Hukuman mati di gurun ----------
static void bersihkanAdegan(){
    for(int k=0;k<BALAP;++k){if(ada(terpidana[k]))call<DELETE_ENTITY>(ptr(&terpidana[k]));terpidana[k]=0;}
    for(int k=0;k<ALGOJO;++k){if(ada(algojo[k]))call<DELETE_ENTITY>(ptr(&algojo[k]));algojo[k]=0;}
    if(adegan>=2){ // pemain dikembalikan ke posisi semula
        const int p=ped();
        if(p){
            call<FREEZE_ENTITY_POSITION>(p,0);
            call<SET_ENTITY_COORDS>(p,bits(asalAdegan.x),bits(asalAdegan.y),bits(asalAdegan.z),0,0,0,0);
            if(ada(mobilAdegan))call<SET_PED_INTO_VEHICLE>(p,mobilAdegan,-1);
            kebal(p,0);
        }
    }
    adegan=0;nTerpidana=0;mobilAdegan=0;
}
static int orangGurun(uint32_t model,float x,float y,float z,float arah){
    const int o=int(call<CREATE_PED>(4,model,bits(x),bits(y),bits(z),bits(arah),0,0));
    if(o)call<SET_BLOCKING_OF_NON_TEMPORARY_EVENTS>(o,1);
    return o;
}
// true kalau adegan sudah selesai.
static bool adeganHukum(uint32_t now){
    const uint32_t lama=now-waktuAdegan;
    if(!adegan){
        for(int i=0;i<BALAP;++i)if(!status[i]&&ada(mobil[i])){ // mobil juara berhenti & diam di tempat
            call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(0.0f));
            call<FREEZE_ENTITY_POSITION>(mobil[i],1);
        }
        nTerpidana=0;
        for(int i=0;i<BALAP;++i)if(status[i]==1||status[i]==2){
            ++nTerpidana;
            if(ada(sopir[i]))call<DELETE_ENTITY>(ptr(&sopir[i]));
            sopir[i]=0;
        }
        if(!nTerpidana)return true;
        turun();
        adegan=1;waktuAdegan=now;
    }else if(adegan==1){
        const int p=ped();if(!p)return false;
        asalAdegan=posisi(p);
        mobilAdegan=ya(call<IS_PED_IN_ANY_VEHICLE>(p,0))?int(call<GET_VEHICLE_PED_IS_IN>(p,0)):0;
        kebal(p,1);
        call<SET_ENTITY_COORDS>(p,bits(GURUN[0]),bits(GURUN[1]-17.0f),bits(GURUN[2]+1.0f),0,0,0,0);
        call<SET_ENTITY_HEADING>(p,bits(0.0f));
        call<FREEZE_ENTITY_POSITION>(p,1);
        adegan=2;waktuAdegan=now;
    }else if(adegan==2){
        call<REQUEST_COLLISION_AT_COORD>(bits(GURUN[0]),bits(GURUN[1]),bits(GURUN[2]));
        const bool m1=muat(SOPIR),m2=muat(COP);
        static float z; z=0;
        const bool tanah=ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(GURUN[0]),bits(GURUN[1]),bits(GURUN[2]+10.0f),ptr(&z),0));
        if(lama<2000||((!m1||!m2||!tanah)&&lama<10000))return false;
        if(!tanah)z=GURUN[2];
        for(int k=0;k<nTerpidana;++k){ // berbaris, menghadap regu
            terpidana[k]=orangGurun(SOPIR,GURUN[0]+(k-(nTerpidana-1)*0.5f)*1.6f,GURUN[1],z,180.0f);
            if(terpidana[k])call<TASK_HANDS_UP>(terpidana[k],-1,0,-1,0);
        }
        for(int k=0;k<ALGOJO;++k){
            algojo[k]=orangGurun(COP,GURUN[0]+(k-(ALGOJO-1)*0.5f)*3.0f,GURUN[1]-10.0f,z,0.0f);
            senjata(algojo[k],SENAPAN);
        }
        const int p=ped();if(p)call<FREEZE_ENTITY_POSITION>(p,0);
        info("Hukuman mati para pembalap",now);
        adegan=3;waktuAdegan=now;
    }else if(adegan==3&&lama>=3000){
        for(int k=0;k<ALGOJO;++k){
            const int sasar=terpidana[k*nTerpidana/ALGOJO];
            if(hidup(algojo[k])&&hidup(sasar))call<TASK_SHOOT_AT_ENTITY>(algojo[k],sasar,4000,POLA);
        }
        adegan=4;waktuAdegan=now;
    }else if(adegan==4&&lama>=2000){
        for(int k=0;k<nTerpidana;++k)if(ada(terpidana[k])){kebal(terpidana[k],0);call<SET_ENTITY_HEALTH>(terpidana[k],0,0);}
        adegan=5;waktuAdegan=now;
    }else if(adegan==5&&lama>=6000){
        bersihkanAdegan();
        return true;
    }
    return false;
}
static V3 posLalu[BALAP]; static uint32_t posWaktu[BALAP];
// 15 detik tidak bergeser 150 m = muter/nyangkut: taruh di titik jalan ke arah tujuan.
static void cekMuter(int i,uint32_t now){
    const V3 m=posisi(mobil[i]);
    if(now-posWaktu[i]>30000){posWaktu[i]=now;posLalu[i]=m;return;}
    if(now-posWaktu[i]<15000)return;
    const bool diam_=jarak2(m,posLalu[i])<150.0f*150.0f;
    posWaktu[i]=now;posLalu[i]=m;
    if(!diam_||mogokSampai[i])return;
    const float* c=tujuan(i);
    const float dx=c[0]-m.x,dy=c[1]-m.y,d=__builtin_sqrtf(dx*dx+dy*dy);
    V3 q;float arah;
    if(d<1.0f||!titikJalan({m.x+dx/d*80.0f,m.y+dy/d*80.0f,m.z},q,arah))return;
    float beda=arah-__builtin_atan2f(-dx,dy)*57.2958f;
    while(beda>180)beda-=360; while(beda<-180)beda+=360;
    if(beda>90||beda<-90)arah+=180.0f;
    call<SET_ENTITY_COORDS>(mobil[i],bits(q.x),bits(q.y),bits(q.z+0.5f),0,0,0,0);
    call<SET_ENTITY_HEADING>(mobil[i],bits(arah));
    call<SET_VEHICLE_FORWARD_SPEED>(mobil[i],bits(25.0f));
    jalankan(i);
}
static void balapan(uint32_t now){
    if(menangPada){ // 5 detik bertahan sudah lewat: hukuman di gurun
        if(!adeganHukum(now))return;
        for(int i=0;i<BALAP;++i){
            if(status[i]){stok[i]=status[i]==3?2:1;sita(i);}
            else if(ada(mobil[i])){ // mobil juara ditinggal di tempat, sopirnya hilang
                mobilJuara=mobil[i];mobil[i]=0;hapusBlip(blip[i]);kecepatanNormal(mobilJuara);
                call<FREEZE_ENTITY_POSITION>(mobilJuara,1);
            }
        }
        lepas();berikut=now+60000; // lepas() menghapus semua sopir
        return;
    }
    if(!polisiJalan&&now-mulai>=50000)mulaiKejar(now);
    int sisa=0,akhir=-1;
    for(int i=0;i<BALAP;++i){
        if(balapHidup(i)){++sisa;akhir=i;}
    }
    for(int i=0;i<BALAP;++i){ // rusak sungguhan: hancur = meledak, mesin mati = ditangkap
        if(status[i]||!ada(mobil[i]))continue;
        if(!hidup(mobil[i])){
            status[i]=3;--sisaElim;if(sisaLedak>0)--sisaLedak;hapusBlip(blip[i]);umumkan(i,"RACER ELIMINATED");
        }else if(!mogokSampai[i]&&sisaElim>0&&!ya(call<IS_VEHICLE_DRIVEABLE>(mobil[i],0)))singkirkan(i,now);
    }
    adeganTangkap(now);
    if(polisiJalan&&sisa>1){
        tambahBlokade(now);tambahPengejar(now);senjataPelumpuh(now);
        // Cadangan: 30 detik lewat jadwal belum ada yang kena, pilih satu secara acak.
        if(now>=gugurBerikut+30000&&sisaElim>0){
            const int k=pilihBuron(now);
            if(k>=0)singkirkan(k,now);
        }
    }
    for(int i=0;i<BALAP;++i){ // rute diputari terus sampai tersisa satu
        if(!balapHidup(i))continue;
        const float* c=tujuan(i); const V3 m=posisi(mobil[i]);
        if((m.x-c[0])*(m.x-c[0])+(m.y-c[1])*(m.y-c[1])>300.0f*300.0f){cekMuter(i,now);continue;}
        ++tahap[i];
        jalankan(i);
    }
    if(sisa==1){
        if(!satuSejak){satuSejak=now;hentikanPolisi();}
        if(now-satuSejak<5000)return;
        menangPada=now;
        if(akhir==jagoan){ubahUang(HADIAH);info("Jagoanmu menang! Kamu dapat $25000",now);}
        else info("Jagoanmu kalah. Taruhan hangus",now);
        if(blip[akhir])call<SET_BLIP_COLOUR>(blip[akhir],2);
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
    // Sama seperti saat balapan, ditambah lecet bekas sitaan.
    for(int k=0;k<4;++k)if(rusakLot[i][k]>0||k==0||k==3)penyokkan(v,k,rusakLot[i][k]+400.0f);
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
        if(!tempatSiap)continue;
        if(!ada(lelang[i])){pajang(i);diam[i]=true;}
        if(!ada(lelang[i])||!diam[i])continue;
        static float z; z=0; const V3 q=slot(i);
        if(!ya(call<GET_GROUND_Z_FOR_3D_COORD>(bits(q.x),bits(q.y),bits(q.z+3.0f),ptr(&z),0)))continue;
        call<SET_ENTITY_COORDS>(lelang[i],bits(q.x),bits(q.y),bits(z+0.5f),0,0,0,0);
        call<FREEZE_ENTITY_POSITION>(lelang[i],0);
        call<SET_ENTITY_HEADING>(lelang[i],bits(arahParkir));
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
    if(fase!=SANTAI&&!adegan)daftarNama(now);
    if(fase==HITUNG||fase==BALAPAN)hitungMundur(now);
    if(fase==HITUNG||fase==BALAPAN){
        call<SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME>(bits(0.1f));
        call<SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME>(bits(0.1f));
    }
    if(fase==BALAPAN){cekDuri(now);efekBalap(now);efekKhusus(now);}
    if(fase==SANTAI){kunciParkir(now);sitaTick();lelangTick(now);}
    gambarKabar(now);
    if(now<pesanSampai)tulis(pesan,0.3f,0.22f,0.5f,255,220,0);
    static uint32_t cekKejar=0;
    if(fase==BALAPAN&&polisiJalan&&!berhenti&&now-cekKejar>=250){cekKejar=now;kejar(now);}
    if(now-cek<1000)return;
    cek=now;
    const int p=ped(); if(!p)return;
    rawatTanda();
    if(ada(mobilJuara)&&jarak2(posisi(p),posisi(mobilJuara))<100.0f*100.0f)call<FREEZE_ENTITY_POSITION>(mobilJuara,0);
    rawatBandar(posisi(p));
    if(fase==BALAPAN)balapan(now);
}
D4_PLUGIN_V2(init,tick,0,GET_VEHICLE_LIVERY_COUNT,SET_VEHICLE_LIVERY,SET_TEXT_CENTRE,SET_TASK_VEHICLE_CHASE_IDEAL_PURSUIT_DISTANCE,DRAW_LINE,DRAW_LIGHT_WITH_RANGE,
    SET_VEHICLE_MOD_KIT,SET_VEHICLE_WHEEL_TYPE,GET_NUM_VEHICLE_MODS,SET_VEHICLE_MOD,TOGGLE_VEHICLE_MOD,
    SET_VEHICLE_COLOURS,SET_VEHICLE_NEON_ENABLED,SET_VEHICLE_NEON_COLOUR,SHOOT_SINGLE_BULLET_BETWEEN_COORDS,REQUEST_WEAPON_ASSET,HAS_WEAPON_ASSET_LOADED,SET_VEHICLE_UNDRIVEABLE,
    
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
    CREATE_PED,SET_VEHICLE_TYRES_CAN_BURST,SET_VEHICLE_EXTRA_COLOURS,SET_VEHICLE_WINDOW_TINT,
    DO_SCREEN_FADE_OUT,DO_SCREEN_FADE_IN,REQUEST_COLLISION_AT_COORD,TASK_SHOOT_AT_ENTITY,SET_ENTITY_HEALTH,DISABLE_CONTROL_ACTION,IS_DISABLED_CONTROL_JUST_PRESSED,TASK_START_SCENARIO_IN_PLACE,
    TASK_ENTER_VEHICLE,SET_PED_RANDOM_COMPONENT_VARIATION,SET_VEHICLE_DOORS_LOCKED,SET_VEHICLE_DAMAGE,
    DELETE_ENTITY,ATTACH_ENTITY_TO_ENTITY,DETACH_ENTITY,PLAY_PED_AMBIENT_SPEECH_NATIVE,GET_GROUND_Z_FOR_3D_COORD,SET_ENTITY_PROOFS,SET_VEHICLE_DOORS_SHUT,CREATE_OBJECT,PLACE_OBJECT_ON_GROUND_PROPERLY,SET_VEHICLE_TYRE_BURST,GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING,SET_ENTITY_MAX_SPEED,REQUEST_NAMED_PTFX_ASSET,HAS_NAMED_PTFX_ASSET_LOADED,GET_ENTITY_SPEED,USE_PARTICLE_FX_ASSET,SET_PARTICLE_FX_NON_LOOPED_COLOUR,START_PARTICLE_FX_NON_LOOPED_ON_ENTITY,IS_VEHICLE_DRIVEABLE,SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME,SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME,SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED,SET_VEHICLE_STRONG,SMASH_VEHICLE_WINDOW,SET_VEHICLE_DOOR_BROKEN,GET_ENTITY_SPEED_VECTOR,HAS_ENTITY_COLLIDED_WITH_ANYTHING,START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE,GET_SHAPE_TEST_RESULT,APPLY_FORCE_TO_ENTITY,IS_DISABLED_CONTROL_PRESSED,PLAYER_PED_ID)
