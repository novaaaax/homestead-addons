#include "nativecaller.h"
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
#include <share.h>
#include <cwchar>
using namespace vh;
using E=Entity;using V=Vector3;using U=uint64_t;
constexpr Hash Lucia=0xd058819f,Jason=0x072b3ff4;
static void trace(const char* fmt,...) {
 char msg[512]="[Evenings] "; va_list a;va_start(a,fmt);vsnprintf(msg+11,501,fmt,a);va_end(a);logLine(msg);
}
static E player(){return invoke<E>(0x6471F11FF69D8A77ull);}
static bool exists(E e){return e.valid()&&invoke<bool>(0xD1F0E9882BD42914ull,e);}
static V pos(E e){return invoke<V>(0x6C660BB25792A0F9ull,e,true);}
static E story(Hash who){E pc=invoke<E>(0xCFF4391AEED220A9ull,who);return pc.valid()?invoke<E>(0x9351E011CE38F58Eull,pc):E{};}
static Hash look(Hash who){return invoke<Hash>(0x8213FCAC2369AA2Bull,who);}
static Hash action(E p){return invoke<Hash>(0xAA78625DD2FA8E44ull,p);}
static int clockMinute(){return 60*invoke<int>(0x3D4E6E6637D30DF7ull)+invoke<int>(0x47DC2440B1E9DDCEull);}
static int inside(E p){return invoke<int>(0xA89B909E4BE89767ull,p);}
static U model(E e){return invoke<U>(0x6DEF2C9A2589560Cull,e);}
static float heading(E p){return invoke<float>(0x91D0AAF83DCF226Aull,p);}

#undef near


struct Piece{Hash item,slot;};
struct Hit{V pos,normal;E entity;};
static Hash (*save)(E);
static BOOL (*apply)(E,Hash);
static void (*release)(Hash);
static int (*worn)(E,Piece*,int);
static int (*ray)(const V*,const V*,int,E,int,Hit*);
static Hash (*states)(Hash*);
static BOOL (*adjust)(E,int,float,float,float,float,float,float);
static void (*reset)(E,int);
static BOOL (*readBuf)(const void*,void*,size_t);
static HMODULE self;
static wchar_t ini[1024],dataDir[1024],mods[1024],lease[1024];
static bool setup(){
 auto h=GetModuleHandleW(L"ViceHook.dll");
 #define findFn(ptr,name) ptr=reinterpret_cast<decltype(ptr)>(GetProcAddress(h,name));if(!ptr)return false
 findFn(save,"outfitSave");findFn(apply,"outfitApply");findFn(release,"outfitRelease");
 findFn(worn,"pedWorn");findFn(ray,"raycast");findFn(states,"gameState");
 findFn(adjust,"pedBoneTransformSet");findFn(reset,"pedBoneTransformClear");findFn(readBuf,"memRead");
 GetModuleFileNameW(self,mods,900);auto last=wcsrchr(mods,L'\\');if(!last)return false;*last=0;
 swprintf(ini,1024,L"%ls\\Evenings.ini",mods);
 swprintf(lease,1024,L"%ls\\Evenings.session",mods);
 DWORD n=GetEnvironmentVariableW(L"LARP_DATA_DIR",dataDir,900);
 if(!n||n>899){GetModuleFileNameW(nullptr,dataDir,900);last=wcsrchr(dataDir,L'\\');if(!last)return false;*last=0;wcscat(dataDir,L"\\data");}
 return true;
}
static int opt(const wchar_t *key,int d){
 struct Entry{const wchar_t *name;int val;U due;};
 static Entry entries[16]{};U now=GetTickCount64();
 for(auto &e:entries)if(!e.name||e.name==key){
 if(now>=e.due||!e.name){e.name=key;e.val=GetPrivateProfileIntW(L"Evenings",key,d,ini);e.due=now+3000;}
 return e.val;}
 return d;
}
static FILE* file(const wchar_t *dir,const wchar_t *name){
 wchar_t path[1100];swprintf(path,1100,L"%ls\\%ls",dir,name);return _wfsopen(path,L"rb",_SH_DENYNO);
}
static float d2(V a,V b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}
struct Home{Hash id;V door;bool near(V v)const{return id&&d2(v,door)<(id==0x73d16432?36*36:65*65);}};
static Home residence(Hash who){
 Home h{};char row[520],label[36];unsigned id=0,key=0,stamp=0,price=0,when=0,cost=0;
 FILE *f=file(dataDir,L"homestead-partner.tsv");if(!f)return {};
 while(fgets(row,sizeof(row),f))if(sscanf(row,"%35s %x %u %u",label,&id,&stamp,&price)==4&&!strcmp(label,who==Lucia?"lucia":"jason")){key=id;break;}
 fclose(f);if(!key)return {};
 f=file(dataDir,L"homestead-owned.tsv");if(!f)return {};
 while(fgets(row,sizeof(row),f))if(sscanf(row,"%u %x %u",&when,&id,&cost)==3&&id==key&&when==stamp&&cost==price){h.id=id;break;}
 fclose(f);if(!h.id)return {};
 f=file(mods,L"Homestead\\listings.tsv");if(!f)return {};
 while(fgets(row,sizeof(row),f))if(sscanf(row,"%x %*u %*x %f %f %f",&id,&h.door.x,&h.door.y,&h.door.z)==4&&id==key){fclose(f);return h;}
 fclose(f);return {};
}
static constexpr Hash rest=0xff422eed;
static bool homeAction(Hash a){
 switch(a){
 case 0x7e3a8c0f:case rest:case 0x45252d74:case 0x966b6182:case 0xa399ea23:case 0x68aa60cb:case 0xa16bac02:
 case 0x2d54e64b:case 0xc5704764:case 0x65591abb:case 0x736f6b34:case 0x53c5566f:case 0x3265f0f6:
 case 0x16a3a5b3:case 0xafd0179d:case 0xf585ec47:case 0xbb88c18b:return true;
 default:return false;
 }}
static bool safe(E p,E me){
 return exists(me)&&exists(p)&&p!=me&&!invoke<bool>(0x18AFB44582A4E077ull,p)&&!invoke<bool>(0xA7E3A4AAB81B1688ull,p)
 &&!invoke<bool>(0xC7E07B7D44331FF4ull,p)&&!invoke<bool>(0x9959D871B7A60E03ull,p,me)
 &&!invoke<bool>(0xE2DA35F466854298ull,p,false,false,false)&&!invoke<bool>(0x28F0B909D4C23165ull,p);
}
static V bone(E p,int tag){return invoke<V>(0xBF1794B1E83F8039ull,p,tag,V{});}
static bool has(E p,Hash a,Hash b){
 Piece parts[160];int count=worn(p,parts,160);if(count<=0||count>160)return false;
 bool top=false,bottom=false;for(int i=0;i<count;++i){top|=parts[i].item==a;bottom|=parts[i].item==b;}return top&&bottom;
}


#include <initializer_list>
static int contents(Hash c,U *dst,int flags){
 alignas(32) U a[8]={};
 if(!invoke<bool>(0x279EBA5C6B88DD2Full,c,a,flags)||!a[0])return 0;
 U info[5]={};if(!readBuf((void*)a[0],info,sizeof(info)))return 0;
 int n=(int)info[1];if(n<1||n>128||(int)info[2]!=8)return 0;
 return readBuf((void*)(a[0]+40),dst,n*sizeof(U))?n:0;
}
static constexpr Hash base=0x44e21c90;
static bool garment(Hash slot){
 // Only replace clothing groups. Hair, face, skin, build and jewellery are preserved.
 static const char *groups[]={"undies","bras","lingerie","swimsuit","shirts","tshirts","tanktops","sweatshirts","hoodies","jackets","coats","vests","gilets","dress","costume","cycling","pants","shorts","skirts","shoes","boots","socks","gloves","hats","caps","bags","belts"};
 for(const char *s:groups)for(const char *prefix:{"","alt","proxy"}){
 Hash h=0;for(auto t:{prefix,s})for(;*t;t++){h+=*t;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;h+=h<<15;if(h==slot)return true;}
 return false;
}
struct Clothing{
 E ped{}; Hash owner{},original{},top{},bottom{};DWORD pid{};U started{};
 void persist(){
 if(!original){DeleteFileW(lease);return;}
 auto f=_wfopen(lease,L"wb");if(f){fwrite(this,sizeof(*this),1,f);fclose(f);}
 }
 void load(){
 FILE *f=_wfopen(lease,L"rb");if(!f)return;
 Clothing x{};bool ok=fread(&x,sizeof(x),1,f)==1;fclose(f);
 if(ok&&x.pid==GetCurrentProcessId()&&x.original&&x.owner&&(x.owner==Jason||x.owner==Lucia))*this=x;
 else DeleteFileW(lease);
 }
 void finish(bool putBack){
 if(!original)return;
 if(putBack&&exists(ped)&&story(owner)==ped&&ped!=player()){
 bool ok=apply(ped,original);trace("Restoring original outfit %s",ok?"OK":"failed");
 if(!ok)return;
 }
 release(original);*this={};persist();
 }
 bool start(E p,Hash who){
 if(original||p==player()||story(who)!=p||look(who))return false;
 Hash shirt=who==Lucia?0x5768e641:0x55a8710d,shorts=who==Lucia?0xd2112da1:0x4f177835;
 auto before=save(p);if(!before)return false;
 U full[128]={},basic[128]={};
 int all=contents(before,full,1),clothes=contents(before,basic,0);
 Piece parts[160]={};int num=worn(p,parts,160);
 trace("Outfit snapshot %d pieces (%d unmanaged), live %d",all,clothes,num);
 if(all<8||num<=0||num>160||all<=clothes||has(p,shirt,shorts)){release(before);return false;}
 auto night=invoke<Hash>(0xF3C87E2F9F2FF6B1ull);if(!night||(night&65535)==65535){release(before);return false;}
 bool ok=true;int removed=0;
 for(int j=0;j<all;j++){
 Hash id=Hash(full[j]);bool replace=false;
 for(int i=0;i<num;i++)if(parts[i].item==id&&garment(parts[i].slot)){replace=true;break;}
 if(replace){removed++;continue;}
 if(!invoke<bool>(0x702229C7017811F7ull,night,full[j]))ok=false;
 }
 bool a=invoke<bool>(0x702229C7017811F7ull,night,(U(base)<<32)|shirt);
 bool b=invoke<bool>(0x702229C7017811F7ull,night,(U(base)<<32)|shorts);
 trace("Night set: retained %d removed %d top %d bottom %d complete %d",all-removed,removed,a,b,ok);
 if(!ok||!removed||all-removed<8||!a||!b||!safe(p,player())||story(who)!=p){release(night);release(before);return false;}
 *this={p,who,before,shirt,shorts,GetCurrentProcessId(),GetTickCount64()};persist();
 ok=apply(p,night);release(night);
 trace("Temporary outfit request %s",ok?"OK":"failed");
 if(!ok){finish(true);return false;}
 started=GetTickCount64();return true;
 }
};
static Clothing clothes;


struct Bed{V at{};float angle=0;U id=0;float surface=0;};
static constexpr U queen=0x045b437f827c04efull,twin=0xcbde31f1588f3ecdull;
static constexpr U queen6=0xca5009836b65671aULL;
static bool savedBed(Hash home,V here,V &found){
 FILE *f=file(dataDir,L"homestead-layout.tsv");if(!f)return false;
 char row[540];Hash active=0;float nearest=24*24;
 while(fgets(row,sizeof(row),f)){
 if(!strncmp(row,"home\t",5)){sscanf(row+5,"%x",&active);continue;}
 if(active!=home||strncmp(row,"add\t",4))continue;
 U id=0;V q{};
 if(sscanf(row,"add %*u %*f %*f %*f %llx %f %f %f",&id,&q.x,&q.y,&q.z)!=4||id!=queen6)continue;
 float s=d2(q,here);if(s<nearest){nearest=s;found=q;}
 }
 fclose(f);return nearest<24*24;
}
static Bed pickBed(E p,V here,Hash home,bool onBed){
 V origin=here;bool exact=savedBed(home,here,origin)&&(!onBed||d2(origin,here)<6.f);
 if(!exact)origin=here;
 else if(!onBed)origin.z+=.45f;
 if(!exact&&home==0x73d16432&&!onBed)origin={-1451.1f,2991.51f,14.6f};
 // A streamed-in Homestead object can be absent from the area item set.
 // Resolve the saved instance directly, and still verify its model and position.
 E saved=exact?invoke<E>(0xB6C9BC961EBC05DDull,origin,1.f,queen6,false,false,false):E{};
 int list=invoke<int>(0xCCDFF9A55E50E9F7ull,true);
 bool valid=invoke<bool>(0xAC10A3892CF89A2Eull,list);
 float radius=onBed||exact||home==0x73d16432?3.f:20.f;
 if(valid&&!exists(saved))invoke<int>(0xF9ACE1E1A64A83B4ull,origin,radius,list,3);
 int n=valid?invoke<int>(0x539FE756AA0D1C8Aull,list):0;
 Bed best{};float near=500;
 for(int i=-1;i<n&&i<2400;++i){
 E obj=saved;
 if(i>=0){
 int item=invoke<int>(0xF05489EDD8A5D1D3ull,i,list);
 obj=invoke<E>(0x2B1050F111FB3F50ull,item);
 }
 if(!exists(obj))continue;
 auto id=model(obj);if(id!=queen&&id!=twin&&id!=queen6)continue;
 
 auto v=pos(obj);float a=heading(obj);if(!isfinite(a)||fabsf(v.z-here.z)>2)continue;
 if(exact&&(id!=queen6||d2(v,origin)>1.0f))continue;
 float dy=id==queen?1.21f:id==queen6?1.065f:1.09f;
 V c{v.x+sinf(a)*dy,v.y-cosf(a)*dy,v.z+.60f};
 if(id==queen6){c.x-=cosf(a)*.14f;c.y-=sinf(a)*.14f;}
 else if(home==0x73d16432){
 V ref=id==queen?V{-1451.24f,2990.44f,14.84f}:V{-1451.8f,2998.9f,14.84f};
 if(d2(c,ref)<.3f)c=ref;
 }
 float score=d2(here,c);
 if(!onBed&&id!=twin)score*=.04f;
 if(score<near){near=score;best={c,a+3.14159265f,id};}
 }
 if(valid)invoke<void>(0xEFAB646D8ED43960ull,list);
 if(!best.id|| (onBed&&near>1.5f))return {};
 auto &v=best.at; Hit hit{};
 V from{v.x,v.y,v.z+.55f},to{v.x,v.y,v.z-.42f};
 if(ray(&from,&to,-1,p,4,&hit)==1&&hit.normal.z>.65f&&fabsf(hit.pos.z-v.z)<.24f)
 best.surface=hit.pos.z;
 if(opt(L"Diagnostics",0))trace("Bed %016llx %.3f %.3f %.3f yaw %.3f surface %.3f count %d",best.id,v.x,v.y,v.z,best.angle,best.surface,n);
 return best;
}
static float contact(Bed b){
 float z=b.surface?b.surface:b.at.z;
 auto off=b.id==queen6?opt(L"Queen6Mm",-8):opt(b.id==queen?L"QueenMm":L"TwinMm",-30);
 return z+float(off<-180?-180:off>120?120:off)*.001f;
}
static V offset(Bed bed,float across,float back){
 V v=bed.at;
 v.x+=cosf(bed.angle)*across+sinf(bed.angle)*back;
 v.y+=sinf(bed.angle)*across-cosf(bed.angle)*back;
 v.z=contact(bed);
 return v;
}
static V lane(Bed bed){
 if(bed.id!=queen6)return offset(bed,0,0);
 return offset(bed,player()==story(Lucia)?-.285f:.285f,.275f);
}
static void bedtime(E p,Bed bed){
 V target=lane(bed);
 if(!safe(p,player()))return;
 trace("Walking to bed: %.2f %.2f %.3f h %.3f",target.x,target.y,target.z,bed.angle);
 invoke<void>(0xCB50C32EB2E09E03ull,p,rest,target,bed.angle,180000,true,false,0,1.f,false);
}
static bool onMattress(V v,Bed b){return b.id&&d2(v,b.at)<.42f&&fabsf(v.z-b.at.z)<.22f;}
struct Align{
 E p{};int tag=0;float shift=0; Bed bed{};U settled=0,report=0,probe=0;
 void stop(){if(tag&&exists(p))reset(p,tag);*this={};}
 void tick(E ped,Hash home){
 if(ped!=p){stop();p=ped;}
 U now=GetTickCount64();
 if(!bed.id&&now>=probe){bed=pickBed(ped,pos(ped),home,true);probe=now+2200;}
 if(!bed.id)return;
 V q=pos(ped);
 if(d2(q,bed.at)>.7f||fabsf(q.z-bed.at.z)>.28f){if(tag){reset(p,tag);tag=0;shift=0;}settled=0;return;}
 if(!settled)settled=now;
 V hip=bone(ped,56200),head=bone(ped,21030);
 if(now>=report&&opt(L"Preview",0)){
 V m=pos(player());trace("Contact %llu ms: origin %.3f %.3f %.3f hip %.3f head %.3f %.3f %.3f mattress %.3f player %.2f %.2f %.2f",now-settled,q.x,q.y,q.z,hip.z,head.x,head.y,head.z,bed.surface,m.x,m.y,m.z);
 report=now+((now-settled<6500)?600:6000);}
 // The Queen 6/6 uses an offset scenario origin. Leave the entry animation alone.
 if(bed.id==queen6)return;
 // Start blending when the hips reach the bed, independent of time spent walking.
 float height=hip.z-q.z;
 float reach=fminf(1.f,fmaxf(0.f,(.44f-height)/.29f));
 float dz=(contact(bed)-q.z)*reach;
 if(height<.10f&&height>.02f)dz=fmaxf(dz,.092f-height);
 dz=shift+fmaxf(-.008f,fminf(.008f,dz-shift));
 if(fabsf(dz)>.20f||fabsf(shift-dz)<.002f)return;
 tag=56200;
 if(!adjust(p,tag,0,0,dz,1,1,1)){tag=0;return;}
 shift=dz;
 }
};
static Align alignBed;


// A deliberate bedside approach. Ignore walk-throughs, the closet and the headboard.
static bool lookingAtBed(Bed b,V playerPos,V forward,float speed){
 if(!b.id||speed>.28f||fabsf(playerPos.z-b.at.z)>.83f)return false;
 float x=b.at.x-playerPos.x,y=b.at.y-playerPos.y;
 float dist=x*x+y*y;
 if(dist<.80f||dist>3.75f)return false;
 float along=x*sinf(b.angle)-y*cosf(b.angle);
 float across=x*cosf(b.angle)+y*sinf(b.angle);
 if(fabsf(along)>1.1f||fabsf(across)<.76f)return false;
 return forward.x*x+forward.y*y>.68f*sqrtf(dist);
}

struct SceneAPI{
 int (*make)(Hash,const float*);BOOL(*drop)(int);BOOL(*bind)(int,Hash,E);BOOL(*start)(int);BOOL(*enter)(int,E,Hash);int(*state)(int,Hash*);BOOL(*set)(int,Hash,int,double);BOOL(*get)(int,Hash,int,double*);
 bool init(){
 auto h=GetModuleHandleW(L"ViceHook.dll");
 #define sceneFn(var,name) var=reinterpret_cast<decltype(var)>(GetProcAddress(h,"animScene" name));if(!var)return false
 sceneFn(make,"Make");sceneFn(drop,"Release");sceneFn(bind,"Bind");sceneFn(start,"Start");sceneFn(enter,"Enter");sceneFn(state,"State");sceneFn(set,"Set");sceneFn(get,"Get");
 #undef sceneFn
 return true;
 }
};
static SceneAPI scenes;


namespace nest {
static int (*makePrompt)(const char*,Hash);
static BOOL (*pressed)(int),(*shown)(int);
static void (*erase)(int);
static void (*registerEnd)(HMODULE,void(*)());
struct Pad {WORD buttons;BYTE lt,rt;SHORT lx,ly,rx,ry;};
static BOOL (*getPad)(Pad*);
static BOOL (*setLabel)(Hash,const char*);
static bool ready(){
 HMODULE h=GetModuleHandleW(L"ViceHook.dll");
 findFn(makePrompt,"hudPromptFor");findFn(pressed,"hudPromptPressed");
 findFn(shown,"hudPromptShown");findFn(erase,"hudPromptDelete");
 findFn(registerEnd,"unloadHandlerRegister");findFn(getPad,"getPadState");
 findFn(setLabel,"textLabelSet");return scenes.init();
}
static const Hash Y=0xd51b784f, phone=0xa313f24d, sleep=0xe3f63a64, back=0x7576ae41, alarm=0x10e20ab0, accept=0x4c059837;
static const char* targets[]={"Sleep until Morning","Sleep until Noon","Sleep until Evening","Sleep until Night"};
static int defaultAlarm(int hour){return hour>=15&&hour<18?3:hour>=9&&hour<15?2:hour>=3&&hour<9?1:0;}
// The apartment resolves all four alarms through the current day's sun clock.
// Native output arguments must have room for a complete VM slot.
static constexpr float sunTime[]={.25f,.5f,.75f,0.f};
static int alarmMinute(int index){
 static constexpr int fallback[]={360,720,1080,0};
 if(index<0||index>=4)return -1;
 U h=~U(0),m=~U(0),s=~U(0);
 invoke<void>(0x55043C6DE50EE2DDull,sunTime[index],&h,&m,&s);
 unsigned hour=unsigned(h),minute=unsigned(m);
 if(hour>=24||minute>=60||(!hour&&!minute&&index!=3))return fallback[index];
 return int(hour*60+minute);
}

static bool option(int v){return v&&invoke<bool>(0xBF3072E0CFFAE89Eull,v);}
static unsigned control(int v){return invoke<unsigned>(0x53D9A003883D029Eull,v);}

static unsigned edge=0,held=0;
static void controls(){Pad p{};getPad(&p);edge=p.buttons&~held;held=p.buttons;}
static bool tap(Hash key){return invoke<bool>(0xE224B6D0A7FBE8EFull,0,key);}
struct Existing {
 int old=0;U next=0;
 void release(){
 if(old&&option(old)&&control(old)==0xf2bb78bb)invoke<void>(0x9D6986B2C94D16FDull,old);
 old=0;next=0;
 }
 void tick(Bed bed,U now){
 if(now<next)return;next=now+(old?300:830);
 if(old&&option(old)&&control(old)==0xf2bb78bb){
 if(invoke<bool>(0x127634E91716C1A1ull,old,false))invoke<void>(0x5960D85E51D7D4E1ull,old);
 return;}
 old=0;
 FILE* f=file(mods,L"Homestead\\homestead.log");if(!f)return;
 if(!fseek(f,0,SEEK_END)&&ftell(f)>18000)fseek(f,-18000,SEEK_END);else rewind(f);
 char row[1024];int id=0;
 while(fgets(row,sizeof(row),f)){
 char *m=strstr(row,"fixtures: offered Sleep at [");if(!m)continue;
 V p{};U model{};unsigned h=0;
 if(sscanf(m,"fixtures: offered Sleep at [%f, %f, %f], model %llx heading %*f, handle %x",&p.x,&p.y,&p.z,&model,&h)==5&&model==bed.id&&d2(bed.at,p)<2.f)id=h;
 }
 fclose(f);
 if(!option(id)||control(id)!=0xf2bb78bb||!invoke<bool>(0x127634E91716C1A1ull,id,false))return;
 old=id;invoke<void>(0x5960D85E51D7D4E1ull,id);trace("Paused single Sleep %x",old);
 }
} existing;
struct Prompts {
 bool asleep=false;int hint=0;int ids[4]{},menu=0,group=0;float value[4]{};bool down[4]{};
 void clear(){
 if(group&&invoke<bool>(0x930F936E10AE013Eull,group))invoke<void>(0xD00BBC05BA38C563ull,group);
 if(hint)erase(hint);if(menu==1&&ids[0])erase(ids[0]);
 
 *this={};
 }
 void add(int i,Hash label,Hash key){
 int id=invoke<int>(0xA484B343073ABC02ull,group,key);if(!option(id))return;
 ids[i]=id;
 auto flag=[&](Hash f){invoke<void>(0x48226A6B6C29437Cull,id,f);};
 flag(0xc1f3cfa4);flag(0x64bc5360);
 if(key==phone){flag(0x2cfc7c23);flag(0xa68e0305);flag(0xdbec727c);}else flag(0x0176e28b);if(menu==7){flag(0xf9b887a1);}
 invoke<void>(0x1E2183CFA8476A5Bull,id);
 invoke<void>(0x6377BDA09140EF83ull,id,label);
 if(opt(L"Diagnostics",0))trace("Choice %d %x label %x input %x",i,id,label,control(id));
 }
 bool hit(int i,Hash key,int mask){
 if(menu==1)return (ids[i]&&pressed(ids[i]))||tap(Y)||tap(0xf2bb78bb)||(edge&mask);
 if(!option(ids[i]))return false;
 int id=ids[i];
 float v=invoke<float>(0xADD262B0CC2E22FEull,id);
 bool t=invoke<bool>(0xBBCAC00C33D6CC3Cull,id);
 bool raw=tap(control(id));
 if(opt(L"Diagnostics",0)&&(raw||t!=down[i]||v!=value[i]||(edge&mask)))trace("Input %d %x raw%d active%d val%.2f pad %x",i,key,raw,t,v,edge);
 bool now=t||fabsf(v)>.5f;
 bool r=now&&!down[i];down[i]=now;value[i]=v;
 if(menu==7)return raw||v>.5f||invoke<bool>(0x6A8DA5B50C5DE432ull,0,control(id));
 return r||raw;
 }
 int direction(){
 if(!option(ids[0]))return 0;
 int id=ids[0];float v=invoke<float>(0xADD262B0CC2E22FEull,id);
 float n=invoke<float>(0xACD84A9C13C36472ull,0,control(id));
 if(opt(L"Diagnostics",0)&&(v!=value[0]||fabsf(n)>.1f))trace("Dial %f %f %x",v,n,edge);
 float prev=value[0];if(fabsf(v)<.1f)v=n;value[0]=v;
 if(fabsf(prev)<.5f&&fabsf(v)>.5f)return v>0?1:-1;
 return int(tap(0x630034ba)||tap(0xdeb34313)||(edge&8))-int(tap(0xd42bf24a)||tap(0xa65ebab4)||(edge&4));
 }
 void show(int page,bool resident=false){
 if(menu==page&&asleep==resident)return;
 clear();menu=page;asleep=resident;
 if(page==1){
 // Inline game sprites follow the button row when the HUD reorders prompts.
 ids[0]=makePrompt(asleep?"~BLIP_STYLE_PSI_STAMINA~ ~BLIP_EMOJI_RELATIONSHIP_INC_POSITIVE_STATIC~ Rest"
                        :"~BLIP_STYLE_PSI_STAMINA~ Rest",Y);
 if(ids[0])invoke<void>(0x2F2E9D7635DB0AD7ull,ids[0],9);
 return;
 }

 group=invoke<int>(0x4C941FA2C85614FEull,0xaf7c55a7u,V{},player(),V{},true,false,0,false,false);
 if(!group){clear();return;}
 switch(page){
 case 10:case 2:add(1,0x07782097,sleep);add(0,0x21ba7fbd,phone);add(2,0x881e7c2f,back);if(resident){setLabel(0xb9c15bc5,"Embrace");add(3,0xb9c15bc5,accept);}else if(page==10){setLabel(0xb9c15bc6,"Kiss");add(3,0xb9c15bc6,accept);}break;
 case 3:case 4:case 5:case 6:{
 const Hash labels[]={0xb0a67b9f,0x502acf06,0x0ab01db2,0x22b4cdf1};
 Hash lab=0xabb3ce80+page;
 add(0,0xebaad40a,alarm);hint=makePrompt("Alarm",0x4403f97f);add(1,setLabel(lab,targets[page-3])?lab:labels[page-3],accept);add(2,0x847afb8a,back);break;
 }
 case 8:setLabel(0xb9c15bc1,"Embrace");add(0,0xb9c15bc1,sleep);break;
 case 9:setLabel(0xb9c15bc2,"Kiss");setLabel(0xb9c15bc3,"Kiss twice");setLabel(0xb9c15bc4,"Let go");add(0,0xb9c15bc2,sleep);add(1,0xb9c15bc3,accept);add(2,0xb9c15bc4,back);break;
 case 7:add(0,0x4c698ea3,accept);break;
 }
 }
} ui;
struct View {
 int id=0;
 void release(){
 if(!id)return;
 if(invoke<bool>(0x89B028FBEAC52BA8ull,id)){
 invoke<void>(0x1B6BD1B0CCD7EE98ull,false,false,0,true,true,0);
 invoke<void>(0x2802AEBAB1981F49ull,id,false);}
 id=0;
 }
 void set(V p,V r,float f){
 if(!id){
 id=invoke<int>(0xD81D29F467466460ull,0x019286a9u,p,r,f,true,2);
 if(!id||!invoke<bool>(0x89B028FBEAC52BA8ull,id)){id=0;return;}
 invoke<void>(0x1B6BD1B0CCD7EE98ull,true,false,0,true,true,0);
 }else{
 invoke<void>(0x611B6219061182BEull,id,p,false);
 invoke<void>(0xF52878E69C20597Eull,id,r,2,false);
 invoke<void>(0x77262BD6D89991A6ull,id,f);
 }
 }
 void joining(Bed b,float t){
 // Story apartment camera, relative to the pillow end of the bed.
 struct Key {float t,x,y,z,pitch,yaw,fov;};
 static constexpr Key path[]={
 {0,.765f,-1.954f,.655f,-.196f,.805f,37.f},
 {2.2f,.823f,-1.913f,.690f,-.202f,.780f,39.41f},
 {3.2f,.847f,-1.899f,.730f,-.210f,.733f,40.45f},
 {4.2f,.915f,-1.911f,.785f,-.219f,.684f,42.84f},
 {5.2f,.998f,-1.983f,.839f,-.225f,.652f,46.30f},
 {6.8f,1.119f,-2.050f,.876f,-.225f,.681f,49.55f},
 {8.5f,1.119f,-2.050f,.876f,-.225f,.681f,49.55f},
 {9.5f,1.191f,-1.994f,.864f,-.225f,.681f,49.55f}};
 int i=1;while(i<7&&t>path[i].t)++i;
 auto &l=path[i-1],&r=path[i];
 float u=fminf(1.f,fmaxf(0.f,(t-l.t)/(r.t-l.t)));
 auto mix=[u](float x,float y){return x+u*(y-x);};
 float x=mix(l.x,r.x),y=mix(l.y,r.y),yaw=b.angle-3.16163f;
 V o=offset(b,0,1.065f);
 set({o.x+x*cosf(yaw)-y*sinf(yaw),o.y+x*sinf(yaw)+y*cosf(yaw),o.z+mix(l.z,r.z)},
     {mix(l.pitch,r.pitch),0,yaw+mix(l.yaw,r.yaw)},mix(l.fov,r.fov));
 }
 void update(Bed b,int mode){
 // Local camera positions measured relative to the pillow end, in metres and radians.
 float yaw=b.angle-3.16163f;
 float x=mode==1?.232f:mode==2?1.78f:-.798f,y=mode==1?-.759f:mode==2?-1.387f:-2.078f;
 bool female=player()==story(Lucia);
 if(female){x=mode==1?-.501f:mode==2?1.698f:-1.047f;y=mode==1?-.606f:mode==2?-1.176f:-2.069f;}
 V o=offset(b,0,1.065f);
 V v{o.x+x*cosf(yaw)-y*sinf(yaw),o.y+x*sinf(yaw)+y*cosf(yaw),o.z+(female?(mode==1?.555f:mode==2?.695f:.975f):mode==1?.617f:mode==2?.665f:.645f)};
 set(v,{mode==1?-.25f:female&&mode==0?-.27f:-.10f,0,yaw+(female?(mode==1?2.98f:mode==2?1.28f:-.63f):mode==1?2.75f:mode==2?1.18f:-.59f)},mode==1?51.f:49.5503f);
 }
} view;
static bool isPhone(E e){return invoke<bool>(0x7D0DA88AD501AD08ull,e,false);}
static bool canEnter(E me){
 return invoke<bool>(0x4C80A64DFE011982ull,me)&&!invoke<bool>(0x7F07AEBCA854B5CFull,me,true)&&
 !invoke<bool>(0xA7E3A4AAB81B1688ull,me)&&!invoke<bool>(0x32F80E5ECB9E97D7ull,me)&&!isPhone(me);
}
static void clearTask(E me){invoke<void>(0xE9500D321E10C3EDull,me,true,false);}


static constexpr U smart=0x27ff07a669b198f4ULL;
static bool handset(U key){return key==smart;}
static int (*nearby)(int,const V*,float,E*,int);
static int localObjects(V at,float radius,E *out,int count){
 if(!nearby)nearby=reinterpret_cast<decltype(nearby)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"),"worldGetNear"));
 return nearby?nearby(2,&at,radius,out,count):0;
}
struct Handsets {
 bool replacing=false;
 int grip[2]{};E dummy[2]{},hidden[5]{};int n=0;bool away=false,active=false;U retry=0;
 void releaseHand(int i){
 E &o=dummy[i];
 if(exists(o)&&handset(model(o))){
 if(grip[i])invoke<void>(0x4071352C9B321629ull,o,false,false);
 invoke<void>(0x42E65B68B32C7387ull,&o);
 }
 o={};grip[i]=0;
 }
 void releasePlayer(){
 releaseHand(0);
 for(int i=0;i<n;i++)if(exists(hidden[i])&&handset(model(hidden[i])))invoke<void>(0x37B27ED0E86B4B03ull,hidden[i],true);
 n=0;active=false;replacing=false;away=false;
 }
 void remove(){
 releasePlayer();
 releaseHand(1);
 *this={};
 }
 void mask(E obj,V v){
 if(!active||(!away&&player()==story(Lucia))||obj==dummy[0]||obj==dummy[1])return;
 E me=player();
 if(!exists(me)||!invoke<bool>(0x6B68FAC1EAB5C3ADull,obj,me))return;
 if(d2(v,bone(me,22798))>.0625f&&(!away||d2(v,bone(me,34606))>.0625f))return;
 int i=0;for(;i<n&&hidden[i]!=obj;i++){}
 if(i==n&&n<5){
 if(!replacing)trace("Handset located, visible %d",invoke<bool>(0x805BFB3500369134ull,obj));
 hidden[n++]=obj;
 replacing=true;
 }
 if(i<n)invoke<void>(0x37B27ED0E86B4B03ull,obj,false);
 }
 void install(E e,int i,U now,bool initial=false,float settled=1.f,bool joined=false){
 if(!exists(e))return;
 E &o=dummy[i];bool right=initial||e==story(Lucia);U key=smart;
 int tag=right?22798:34606;
 auto w=[&](V q){return invoke<V>(0xBF1794B1E83F8039ull,e,tag,q);};
 V h=w(V{});if(d2(h,pos(e))>3)return;
 float s=right?1.f:-1.f;
 V p=w({.091f,.021f,-.036f*s});
 bool jason=e==story(Jason);
 if(!exists(o)||model(o)!=key){
 if(now<retry)return;
 if(!spawnObject(key,p,&o)||!exists(o)||model(o)!=key){o={};retry=now+1700;return;}
 invoke<void>(0xF6BAC47309907DF6ull,o,false,false,false);
 invoke<void>(0x294E68AB82610485ull,o,true);
 trace("Temporary phone %d",i);
 }
 if(jason){
 // Offsets in metres and order-2 rotations in radians relative to the wrist.
 // Attaching lets the engine apply the transform after animation and IK.
 int pose=right?1:joined?2:3+int(settled*12.f);
 bool bound=invoke<bool>(0x6B68FAC1EAB5C3ADull,o,e);
 if(grip[i]==pose&&bound)return;
 int joint=invoke<int>(0x41A551CEC0BD72F7ull,e,tag);
 if(joint<0)return;
 auto mix=[&](V a,V b){return V{a.x+settled*(b.x-a.x),a.y+settled*(b.y-a.y),a.z+settled*(b.z-a.z)};};
 V loc=mix({.1225f,.0101f,.0628f},{.1368f,.0314f,.0522f});
 V ang=mix({-.50073f,-1.85154f,-2.54752f},{-.63893f,-1.87495f,-2.53968f});
 if(right){loc={.1201f,.0394f,-.0660f};ang={-.09264f,-1.42190f,-2.50263f};}
 if(joined){loc={.1390f,.0493f,.0567f};ang={-.66648f,-1.79363f,-2.40626f};}
 if(bound)invoke<void>(0x4071352C9B321629ull,o,false,false);
 invoke<void>(0x54F86920946442C7ull,o,e,joint,loc,ang,false,false,false,false,2);
 grip[i]=pose;
 return;
 }
 V face=bone(e,21030);
 V r{.15f,0,atan2f(p.y-face.y,p.x-face.x)-1.5707963f};
 invoke<void>(0x53E25C7ADC65CCAEull,o,p,true,true,false,-1.f);
 invoke<void>(0x0121BBE16337CEB2ull,o,r,2,false);
 }
 void replace(E me,U now,float settled=1.f,bool joined=false){
 for(int i=0;i<n;){
 if(!exists(hidden[i])||!handset(model(hidden[i]))){hidden[i]=hidden[--n];continue;}
 invoke<void>(0x37B27ED0E86B4B03ull,hidden[i++],false);
 }
 if(replacing&&me==story(Jason))install(me,0,now,false,settled,joined);
 }
 void update(E me,E p,bool awake,U now){
 active=true;
 replace(me,now,1.f,!awake);
 if(awake)install(p,1,now);
 }
} props;
struct Bedding {
 static constexpr U pillow=0xe14fe2bc28149d9aULL;
 E hidden[12]{},phones[6]{};
 int n=0,hand=0;
 void show(){
 for(auto &e:phones)e={};
 hand=0;
 for(int i=0;i<n;i++)if(exists(hidden[i])&&model(hidden[i])==pillow)invoke<void>(0x37B27ED0E86B4B03ull,hidden[i],true);
 n=0;
 }
 void inspect(Bed b,int phase,E e){
 if(!exists(e))return;V p=pos(e);if(d2(b.at,p)>5.8f)return;
 U m=model(e);
 if(handset(m)&&e!=props.dummy[0]&&e!=props.dummy[1]){
 // Scene props can disappear from proximity searches after attachment.
 // Keep the handles, only masking a live handset attached to the player.
 bool known=false;
 for(auto o:phones)if(o==e){known=true;break;}
 if(!known){phones[hand]=e;hand=(hand+1)%6;}
 props.mask(e,p);
 }
 if(m!=pillow||!phase||d2(offset(b,0,.79f),p)>1.45f)return;
 int j=0;
 for(;j<n&&hidden[j]!=e;j++){}
 if(j==n&&n<12&&invoke<bool>(0x805BFB3500369134ull,e)){hidden[n++]=e;trace("Hiding extra pillow %d",n);}
 if(j<n)invoke<void>(0x37B27ED0E86B4B03ull,e,false);
 }
 void scan(Bed b,int phase){
 // The area item set sometimes omits objects attached by the bed scene.
 if(phase&&props.active&&!props.n){
 for(auto e:phones)if(exists(e)&&handset(model(e)))props.mask(e,pos(e));
 }
 if(phase&&((props.active&&!props.n)||!n||!phones[0].valid())){
 E handles[96]{};
 int found=localObjects(b.at,2.4f,handles,96);
 for(int i=0;i<found&&i<96;i++)inspect(b,phase,handles[i]);
 }
 int list=invoke<int>(0xCCDFF9A55E50E9F7ull,true);
 if(!invoke<bool>(0xAC10A3892CF89A2Eull,list))return;
 invoke<int>(0xF9ACE1E1A64A83B4ull,b.at,2.4f,list,3);
 int count=invoke<int>(0x539FE756AA0D1C8Aull,list);
 for(int i=0;i<count&&i<500;i++){
 int item=invoke<int>(0xF05489EDD8A5D1D3ull,i,list);E e=invoke<E>(0x2B1050F111FB3F50ull,item);
 inspect(b,phase,e);
 }
 invoke<void>(0xEFAB646D8ED43960ull,list);
 }
} bedding;

struct Pocket {
 E held[8]{};U key[8]{},refresh=0;int n=0;
 void restore(){
 for(int i=0;i<n;i++)if(exists(held[i])&&model(held[i])==key[i])
 invoke<void>(0x37B27ED0E86B4B03ull,held[i],true);
 *this={};
 }
 void tick(E p,U now){
 if(now>=refresh&&exists(p)){
 refresh=now+430;
 E list[80]{};V a=bone(p,22798),s=bone(p,34606);
 int num=localObjects(a,.85f,list,80);
 for(int i=0;i<num&&i<80;i++){
 E e=list[i];if(!exists(e)||e==props.dummy[0]||e==props.dummy[1])continue;
 V q=pos(e);if(d2(q,a)>.095f&&d2(q,s)>.095f)continue;
 if(!invoke<bool>(0x6B68FAC1EAB5C3ADull,e,p))continue;
 int j=0;while(j<n&&e!=held[j])j++;
 if(j==n&&n<8&&invoke<bool>(0x805BFB3500369134ull,e)){
 trace("Put away %016llx",model(e));key[n]=model(e);held[n++]=e;}
 }
 }
 for(int i=0;i<n;i++)if(exists(held[i])&&model(held[i])==key[i])
 invoke<void>(0x37B27ED0E86B4B03ull,held[i],false);
 }
} pocket;

struct alignas(16) Motion {
 U header;Hash dict,clip;float f10,end,rate,f1c,in,out;int ms;unsigned char pad[12];U flags[3];float f50;unsigned char rest[60];
};
static_assert(sizeof(Motion)==144);
static bool playing(E p,Hash d,Hash c){return invoke<bool>(0x593B6EB7211B62A3ull,p,d,c,3);}
static float elapsed(E p,Hash d,Hash c){return invoke<float>(0x61D7758C9D8ADFC7ull,p,d,c);}
static void clip(E p,Hash d,Hash c,int duration=-1,bool loop=false,float start=0.f,bool full=false){
 Motion cfg{};cfg.dict=d;cfg.clip=c;cfg.f10=start;cfg.end=cfg.rate=1;cfg.in=cfg.out=.125f;cfg.ms=duration;
 cfg.flags[0]=loop?1:0;cfg.flags[1]=!full&&p==player()?1:0;cfg.flags[2]=0;cfg.f50=-1;
 invoke<void>(0xB818030E885E113Aull,p,&cfg);
}
static void moveHere(E e,V p,float h){
 invoke<void>(0x53E25C7ADC65CCAEull,e,p,false,false,true,0.f);
 invoke<void>(0xBA3B9AE430D463F9ull,e,h);
}

static V anchorAt(Bed b,float x,float y,float z=0){
 V o=offset(b,0,1.065f);
 float r=b.angle-3.16163f;
 return {o.x+x*cosf(r)-y*sinf(r),o.y+x*sinf(r)+y*cosf(r),o.z+z};
}
static void freeze(E p,bool on){invoke<void>(0x294E68AB82610485ull,p,on);}
static void cancelNow(E p){invoke<void>(0x834CDF67555CB075ull,p,true,true);}
static void stopClip(E e,Hash d,Hash c){if(playing(e,d,c))invoke<void>(0x2BF15FF56800C95Eull,e,d,c,4.f);}
static bool ask(Hash d){invoke<void>(0xCDE06B4B579D5D52ull,d);return invoke<bool>(0xFF64BF35D8009017ull,d);}
static void drop(Hash d){invoke<void>(0xAC5CC2B9B89CEBAFull,d);}

struct Approach{
 E actor{};Bed frame{};U issued=0,retry=0;int count=0;bool going=false;
 void guide(E p,E me,Hash a,Bed b,U now,bool welcome){
 if(!welcome||!safe(p,me)||b.id!=queen6||onMattress(pos(p),b)){*this={};return;}
 if(actor!=p||d2(b.at,frame.at)>.1f){*this={};actor=p;frame=b;}
 if(now<retry)return;
 V marker=anchorAt(b,me==story(Lucia)?1.40f:-1.44f,-1.945f,.33f);
 if(d2(pos(me),marker)<.74f||(!onMattress(pos(me),b)&&d2(pos(me),lane(b))<.48f))return;
 V v=pos(p);
 if(d2(v,marker)<.42f){
 if(!going&&a==rest&&now-issued<9500)return;
 bedtime(p,b);going=false;issued=now;retry=now+7500;return;
 }
 if(a==rest&&d2(v,b.at)<2.60f&&now-issued<9500)return;
 if(going&&now-issued<23000&&a==0x6c8555b7&&invoke<float>(0x5ACC207E04945AEFull,p)>.10f)return;
 if(going&&now-issued<3600)return;
 if(count>=4){retry=now+45000;count=0;going=false;return;}
 if(!going&&d2(v,marker)<1.44f&&a!=rest){bedtime(p,b);issued=now;retry=now+8000;going=true;return;}
 invoke<void>(0x8705C177A43BB734ull,p,marker,1.f,E{},false,0,0.f);
 issued=now;going=true;++count;retry=now+600;
 trace("Approaching the open side, attempt %d",count);
 }
} approach;
struct Household {
 E prior{};Hash home=0,lastAction=0;U lastVisit=0,actionSince=0,changeAfter=0,walkAfter=0;
 bool familiar(E p,U now){return p==prior&&lastVisit&&now-lastVisit<75000;}
 void tick(Home h,E me,E p,Hash who,U now,bool occupied,bool shared){
 if(p!=prior||h.id!=home){alignBed.stop();*this={};home=h.id;prior=p;}
 bool here=h.near(pos(me))&&safe(p,me)&&h.near(pos(p))&&inside(me)&&inside(p)==inside(me);
 // Belville's resident lounger is part of the property but has no interior.
 // Require the assigned resident, this exact Homestead activity and its seat.
 if(!here&&h.id==0x73d16432&&inside(me)&&h.near(pos(me))&&safe(p,me)&&!inside(p)
    &&action(p)==0x736f6b34&&d2(pos(p),{-1438.716f,3008.836f,14.560f})<.36f)lastVisit=now;
 Hash a=here?action(p):0;
 if(a!=lastAction){actionSince=now;lastAction=a;if(opt(L"Diagnostics",0))trace("House %08x activity %08x",home,a);}
 if(here&&(homeAction(a)||(a==0x6c8555b7&&now>actionSince+6500&&d2(pos(me),pos(p))<100.f&&invoke<float>(0x5ACC207E04945AEFull,p)<.12f&&!isPhone(p)&&!invoke<bool>(0xA848BFF0F7C2B682ull,p))))lastVisit=now;
 int t=clockMinute();
 bool night=t>=21*60||t<7*60;
 if(clothes.original){
 if(!exists(clothes.ped)||clothes.ped==me||story(clothes.owner)!=clothes.ped)clothes.finish(false);
 else if(now>clothes.started+3500&&(!here||!night||!opt(L"Outfits",1)||!has(p,clothes.top,clothes.bottom))){
 clothes.finish(true);changeAfter=now+8000;
 }
 }
 if(!here||occupied){alignBed.stop();return;}
 if(a==rest&&now>actionSince+500&&!invoke<bool>(0xFF376882F3C34D19ull,p,true))alignBed.tick(p,h.id);
 else alignBed.stop();
 if((!homeAction(a)&&!(a==0x6c8555b7&&familiar(p,now)))||now<actionSince+2200)return;
 if(night&&!clothes.original&&changeAfter<=now&&opt(L"Outfits",1)){
 changeAfter=now+90000;clothes.start(p,who);return;}
 if(!shared&&a!=rest&&(t>=23*60||t<360)&&now>=walkAfter&&opt(L"Bedtime",1)){
 Bed bed=pickBed(p,pos(p),h.id,false);
 if(bed.id&&d2(pos(me),lane(bed))>1.f&&d2(pos(me),bed.at)>1.4f){bedtime(p,bed);walkAfter=now+33000;}
 else walkAfter=now+16000;
 }
 }
} routine;

enum Mode {Off,Prepare,Waiting,Entering,Resting,Phone,Alarm,Rising,Sleeping};

enum Together {Empty,Alone,SideBySide,Embrace,Napping,Joined,Moving,Lounging};
struct Share{
 E actor{},p{};Bed bed{};bool col=false,locked=false;
 Hash d=0,a=0,b=0,who=0;U start=0,settled=0,walk=0,next=0,check=0,hold=0,last=0;
 U mismatch=0,recover=0,idle=0;int variant=0;
 void shift(float t){
 t=fminf(1.f,fmaxf(0.f,(t-.388f)/.29f));t=t*t*(3.f-2.f*t);
 V q=who==Jason?anchorAt(bed,.33f-.263f*t,-.69f+.03f*t,0):anchorAt(bed,-.33f+.262f*t,-.69f+.035f*t,0);
 invoke<void>(0x53E25C7ADC65CCAEull,p,q,true,true,false,-1.f);
 invoke<void>(0xBA3B9AE430D463F9ull,p,bed.angle-.06f+(who==Jason?.255f:-.71f)*t);
 }
 void lean(U now){
 pose=Moving;
 start=now;last=now;check=now+230;
 a=who==Lucia?0x0df825db:0x406137a1;
 b=who==Lucia?0x406137a1:0x0df825db;
 clip(actor,d,a,-1,true);clip(p,d,b,-1,true);
 trace("Leaning");
 }

 int tender=0;U began=0;bool loading=false;U requested=0;
 Hash homeDict()const{return who==Lucia?0xe23aafa7u:0x01c03851u;}
 Hash bondDict()const{return who==Lucia?0x38e2258au:0xfa187a0du;}
 void blend(int step,U now){
 if(pose!=Embrace)return;
 Hash dest=step?bondDict():homeDict();
 if(d!=dest&&!ask(dest))return;
 if(a)stopClip(actor,d,a);if(b)stopClip(p,d,b);
 if(d!=dest){drop(d);d=dest;}
 const Hash clips[][2]={{0x4a48e8b8,0xd731266f},{0x85947aff,0x36355eaf},{0x9d9b3b16,0x65bb07f9},{0xb30e4db0,0xb61082e0},{0xf20f811f,0x634979c5},{0x60e22780,0x1c8e04ba},{0xe15fa98b,0xb173e646}};
 a=clips[step][who==Lucia?0:1];b=clips[step][who==Lucia?1:0];
 clip(p,d,b,-1,true);clip(actor,d,a,-1,true);
 mismatch=0;recover=now+1150;tender=step;began=now;loading=false;check=now+235;idle=now+5400;variant=0;
 trace("Together affection %d",step);
 }
 void embraceTick(U now){
 if(!tender){
 if(loading){
 if(now>requested+5000){drop(bondDict());loading=false;}
 else blend(1,now);
 }else if(now>=idle)vary(now);
 return;
 }
 float f=elapsed(actor,d,a);U t=now-began;
 bool end=f>.976f||(t>400&&(!playing(actor,d,a)||!playing(p,d,b)));
 if(tender==1&&(end||t>(who==Lucia?3060:2470)))blend(2,now);
 else if(tender==2&&t>6500)blend(3,now);
 else if(tender==4&&(end||t>(who==Lucia?5060:8080)))blend(5,now);
 else if(tender==5&&t>850)blend(6,now);
 else if(tender==6&&(end||t>(who==Lucia?2980:2750)))blend(0,now);
 else if(tender==3&&(end||t>(who==Lucia?4910:4590)))blend(0,now);


 }
 void vary(U now){
 if(!a||!b||!d||!playing(p,d,b)||!playing(actor,d,a))return;
 // Finish both halves of each gesture before changing to the next pair.
 // The two partner dictionaries have different lengths and variant counts.
 if(elapsed(p,d,b)<.968f)return;
 static constexpr Hash awake[][2]={
 {0x11384e06,0xff94e875},{0xa71e1b80,0xda32a434},{0x734e9112,0x8ea537a9},
 {0x1ca08544,0xfd69f6c7},{0xe974368e,0x170f745},{0x943a73e9,0xa9d1beac},
 {0xa6eb05b6,0x80a62e10},{0x81d88088,0x2d4c30e4}};
 static constexpr Hash asleep[][2]={
 {0xc06c773e,0x45830223},{0xc0f8ef9e,0x05bdbe6d},
 {0x2ecfa5ca,0x38f8b258},{0xda41a310,0x4a6f7701}};
 bool sleepy=pose==Joined;Hash j=0,l=0;
 int variants=sleepy?(who==Jason?3:4):(who==Jason?7:8);
 if(!(variant&1)){
 int idx=(variant/2)%variants;
 auto pair=sleepy?asleep[idx]:awake[idx];
 j=pair[0];l=pair[1];
 idle=now+1400;
 }else{
 j=sleepy?0x3e5d5c13:0x4a48e8b8;l=sleepy?0x7b05e7d0:0xd731266f;idle=now+3700;
 }
 variant=(variant+1)%(2*variants);
 a=who==Lucia?j:l;b=who==Lucia?l:j;
 clip(p,d,b,-1,true);clip(actor,d,a,-1,true);
 check=now+220;
 }
 int fixCount=0; Together pose=Empty;
 struct RootPose {int tag,flags;float rot[3],translate[3],scale[3];int result;};
 // Offset only the resident's root during the initial ground correction.
 // The batch API lets us clear tag zero without clearing other plugins' poses.
 bool height(float z,bool clear=false,float x=0,float y=0){
 using SetBones=int(*)(E,RootPose*,int,int);
 static SetBones set=nullptr;if(!set)set=reinterpret_cast<SetBones>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"),"pedBonesSet"));
 RootPose root{0,clear?6:2,{},{x,y,z},{1,1,1},0};
 return set&&set(p,&root,1,sizeof root)==1;
 }
 bool lifted=false;
 unsigned moved=0;
 void settle(){
 if(lifted&&exists(p))height(0,true);lifted=false;
 }
 void level(){
 if(!locked)return;
 if(joinBlend&&pose==Joined&&!leaving){
 unsigned t=invoke<unsigned>(0x582C0998B0981713ull)-joinBlend;
 if(t<1400){
 float err=contact(bed)+.197f-bone(p,56200).z;
 if(isfinite(err)&&fabsf(err)<.8f){
 adjust=fminf(.55f,fmaxf(-.35f,adjust+fminf(.06f,fmaxf(-.06f,err*.83f))));
 lifted=height(adjust)||lifted;
 }
 return;
 }
 joinBlend=0;
 }
 if(joining){
 float t=joinAge();
 float u=smoothRoll(t,8.55f,9.64f);
 float target=contact(bed)+.124f+.073f*u;
 float err=target-bone(p,56200).z;
 if(isfinite(err)&&fabsf(err)<1.2f){
 adjust=fminf(.4f,fmaxf(-.95f,adjust+fminf(.075f,fmaxf(-.075f,err*.82f))));
 float a=smoothRoll(t,7.44f,8.67f),back=smoothRoll(t,8.68f,9.76f);
 float turn=.17f+1.f*a-2.11f*back,rot=turn+3.16163f;
 float slide=smoothRoll(t,9.6f,10.38f);
 float dx=-.024f*(back-slide)-.035f*(1.f-a),dy=-.005f*(back-slide)+.012f*(1.f-a);
 invoke<void>(0xBA3B9AE430D463F9ull,p,bed.angle+turn);
 if(t>8.63f){
 V q=pos(p),v=anchorAt(bed,-.18f-.024f*slide,-.90f-.005f*slide,.33f-.660f*smoothRoll(t,8.63f,10.38f));
 if(fabsf(q.z-v.z)>.0006f||d2(q,v)>.000001f){
 adjust+=q.z-v.z;
 invoke<void>(0x53E25C7ADC65CCAEull,p,v,true,true,false,-1.f);
 }
 }
 lifted=height(adjust,false,dx*cosf(rot)+dy*sinf(rot),dy*cosf(rot)-dx*sinf(rot))||lifted;
 }
 return;
 }
 if(leaving||settledExit){
 // The scene normally moves the resident's origin during a roll. Our
 // resident keeps a fixed origin, so follow the mattress at the hips.
 float t=exitAge()*.001f;
 float target=contact(bed)+.128f;
 if(pose==Joined)target+=.069f*fmaxf(0.f,1.f-t*.45f);
 float e=target-bone(p,56200).z;
 if(isfinite(e)&&fabsf(e)<1.2f){
 adjust=fminf(.86f,fmaxf(-.36f,adjust+fminf(.087f,fmaxf(-.087f,e*.79f))));
 float u=fminf(1.f,fmaxf(0.f,(t-6.13f)/3.2f));u=u*u*(3.f-2.f*u);
 bool asleep=pose==Joined||pose==Napping;
 float turn=asleep?-.94f+.94f*u:-.77f+.71f*u;
 float heading=bed.angle+turn;
 float rot=turn+3.16163f;
 float dx=leaving?u*(asleep?.020f:-.277f):0.f,dy=leaving?u*(asleep?.001f:-.037f):0.f;
 if(leaving&&u>0.f)invoke<void>(0xBA3B9AE430D463F9ull,p,heading);
 lifted=height(adjust,false,dx*cosf(rot)+dy*sinf(rot),dy*cosf(rot)-dx*sinf(rot))||lifted;
 if(fabsf(e)>.052f&&opt(L"Diagnostics",0))trace("Exit hip %d %.3f %.3f %.3f",pose,t,e,adjust);
 }
 return;
 }
 unsigned t=invoke<unsigned>(0x582C0998B0981713ull)-moved;
 float z=0;
 if(who==Jason){
 if(pose==SideBySide||pose==Moving||pos(p).z>contact(bed)-.2f){settle();return;}
 z=fmaxf(0.f,.421f-.00059f*t);
 }else if(pose==Joined||pose==Embrace){
 z=fmaxf(0.f,.418f-.00059f*t);
 z+=(pose==Joined?.137f:.069f)*fmaxf(0.f,1.f-t/128.f);
 }else if(pose==SideBySide||pose==Lounging)z=.135f*fmaxf(0.f,1.f-t/128.f);
 else z=-.167f*fmaxf(0.f,1.f-t/128.f);
 if(who==Lucia&&tender>=4&&pose==Embrace){
 float f=elapsed(actor,d,a);
 float v=tender==4?(f-.538f)/.171f:tender==6?(1.f-f)/.135f:1.f;
 v=fminf(1.f,fmaxf(0.f,v));z-=.065f*v*v*(3.f-2.f*v);
 }
 if(who==Jason&&tender>=4&&pose==Embrace){
 float f=elapsed(actor,d,a);
 auto smooth=[](float x){x=fminf(1.f,fmaxf(0.f,x));return x*x*(3.f-2.f*x);};
 float v=tender==4?.44f*smooth((f-.165f)/.15f)+.56f*smooth((f-.62f)/.18f):tender==6?smooth((1.f-f)/.15f):1.f;
 if(v>.001f){lifted=height(z,false,.214f*v,-.201f*v)||lifted;return;}
 }
 if(fabsf(z)<.001f){settle();return;}
 lifted=height(z)||lifted;
 }
 void releaseClips(bool retain=false){
 settle();
 if(loading){drop(bondDict());loading=false;}tender=0;
 if(!retain)props.remove();if(!d)return;
 if(exists(actor)&&a)stopClip(actor,d,a);
 if(exists(p)&&b)stopClip(p,d,b);
 drop(d);d=a=b=0;
 }
 void stop(){
 pocket.restore();releaseClips();
 if(locked&&exists(p)&&story(who)==p){
 bool same=inside(p)&&d2(pos(p),bed.at)<1.85f;
 if(same&&player()!=p&&!(states(nullptr)&0x80000141u)){
 cancelNow(p);
 moveHere(p,anchorAt(bed,who==Jason?1.34f:-1.34f,-1.39f,.34f),bed.angle+1.61f);
 }
 if(col)invoke<void>(0xF6BAC47309907DF6ull,p,true,true,false);
 freeze(p,false);
 }
 *this={};
 }
 bool sleeping()const{return pose==Napping||pose==Joined;}
 void stage(Together kind,U now){
 Hash dict=who==Lucia?0xe23aafa7:0x01c03851;
 Hash j=0,l=0;
 if(kind==Napping){dict=who==Lucia?0x89aa7048:0x59ffb674;j=0x346b73ca;l=0x801b555e;}
 if(kind==SideBySide||kind==Lounging){j=0x4274036a;l=0xc360820f;}
 if(kind==Embrace){j=0x4a48e8b8;l=0xd731266f;}
 if(kind==Joined){j=0x3e5d5c13;l=0x7b05e7d0;}
 if(kind==Alone){j=0x475682d3;l=0x10941123;}
 if(!ask(dict))return;
 bool already=locked;
 if(!locked){
 if(invoke<bool>(0xA848BFF0F7C2B682ull,p)){drop(dict);return;}
 locked=true;freeze(p,true);
 col=!invoke<bool>(0xF0BA562555D0522Cull,p);
 if(col)invoke<void>(0xF6BAC47309907DF6ull,p,false,true,false);
 }
 
 if(leaving&&!a&&(kind==Lounging||kind==Napping)){
 // Exchange the final root offset for the same world position without
 // clearing the resident's task or letting gravity take over.
 Hash previous=d;
 leaving=false;settledExit=true;pose=kind;d=dict;b=l;
 V resting=kind==Napping?anchorAt(bed,-.184f,-.904f,.33f):anchorAt(bed,-.345f,-.692f,0);
 adjust-=resting.z-pos(p).z;
 invoke<void>(0x53E25C7ADC65CCAEull,p,resting,true,true,false,-1.f);
 lifted=height(adjust)||lifted;
 start=now;check=now+70;last=now;fixCount=0;mismatch=0;recover=now+900;
 clip(p,d,b,-1,true);
 drop(previous);
 trace("Settled exit %d",kind);
 return;
 }
 leaving=false;settledExit=false;releaseClips(pose==Moving&&kind==Embrace);d=dict;
 if(kind==Embrace||kind==Joined){props.active=true;bedding.scan(bed,1);}
 a=kind==Napping||kind==Alone||kind==Lounging?0:who==Lucia?j:l;b=who==Lucia?l:j;
 pose=kind;mismatch=0;recover=now+1820;idle=now+5500;variant=0;start=now;last=now;fixCount=0;check=now+320;
 float s=who==Jason?1.f:-1.f;
 V target=anchorAt(bed,s*.33f,-.69f,0);
 float yaw=bed.angle-.06f;
 if(kind==Embrace){target=anchorAt(bed,s*.068f,-.655f,-.346f);yaw=bed.angle+(who==Jason?.08f:-.77f);}
 if(kind==Joined){target=anchorAt(bed,-.204f,-.905f,-.330f);yaw=bed.angle-.94f;}
 if(kind==Alone){target=anchorAt(bed,s*.22f,-.92f,.32f);}
 if(kind==Napping){target=anchorAt(bed,s*.18f,-.90f,.33f);yaw=bed.angle;}
 if(who==Jason){
 if(kind==Embrace){target=anchorAt(bed,.067f,-.66f,-.420f);yaw=bed.angle+.195f;}
 if(kind==Joined){target=anchorAt(bed,.17f,-1.105f,-.405f);yaw=bed.angle-.575f;}
 if(kind==Napping||kind==Alone)target=anchorAt(bed,.235f,-1.065f,already?-.352f:.028f);
 }
 cancelNow(p);moveHere(p,target,yaw);moved=invoke<unsigned>(0x582C0998B0981713ull);level();scriptWait(0);
 if(!exists(p)||!exists(actor)||p==player()){stop();return;}
 clip(p,d,b,-1,true);if(a)clip(actor,d,a,-1,true);
 trace("Together %d partner %x",kind,who);
 }
 U phoneUntil=0;
 bool keepPair()const{return locked&&!tender&&!loading&&(pose==Joined||pose==Embrace);}
 bool leaving=false,settledExit=false;unsigned exitTick=0;float adjust=0;
 bool joining=false;unsigned joinTick=0,joinBlend=0;
 static float smoothRoll(float t,float l,float r){
 float x=fminf(1.f,fmaxf(0.f,(t-l)/(r-l)));return x*x*(3.f-2.f*x);
 }
 float joinAge()const{return (invoke<unsigned>(0x582C0998B0981713ull)-joinTick)*.001f;}
 void joinStart(U now){
 if(!locked||who!=Lucia||pose!=Napping||joining||!playing(p,d,b)||!invoke<Hash>(0x1042FF45EADB37E1ull))return;
 if(!ask(homeDict()))return;
 Hash old=d;d=homeDict();a=0xb118f455;b=0x89167b79;
 joining=true;settledExit=false;adjust=0;check=now+190;last=now;fixCount=0;
 joinTick=invoke<unsigned>(0x582C0998B0981713ull)-4310;
 clip(actor,d,a,-1,false,4.31f/11.13f);
 clip(p,d,b,-1,false,4.31f/11.13f);drop(old);
 trace("Join roll started");
 }
 void joinTickPair(U now){
 float t=joinAge();
 if(t>=5.61f){
 if(!props.active){props.active=true;bedding.scan(bed,1);}
 props.replace(actor,now,1.f,true);
 }
 if(now>=last&&opt(L"Diagnostics",0)){
 trace("Join roll %.3f clips %.3f %.3f adjust %.3f",t,elapsed(actor,d,a),elapsed(p,d,b),adjust);last=now+180;
 }
 if(now<check)return;
 check=now+35;
 if(t>=10.54f||!playing(actor,d,a)||fixCount>3){
 V target=anchorAt(bed,-.204f,-.905f,-.330f);
 adjust-=target.z-pos(p).z;
 if(d2(pos(p),target)>.000001f||fabsf(pos(p).z-target.z)>.001f)
 invoke<void>(0x53E25C7ADC65CCAEull,p,target,true,true,false,-1.f);
 invoke<void>(0xBA3B9AE430D463F9ull,p,bed.angle-.94f);
 lifted=height(adjust)||lifted;
 joining=false;pose=Joined;a=0x3e5d5c13;b=0x7b05e7d0;
 start=now;check=now+170;last=now;recover=now+1250;idle=now+5500;variant=0;fixCount=0;
 joinBlend=invoke<unsigned>(0x582C0998B0981713ull);moved=joinBlend-1200;
 clip(actor,d,a,-1,true);clip(p,d,b,-1,true);
 props.active=true;bedding.scan(bed,1);
 trace("Join roll settled %.3f",t);return;
 }
 if(!playing(p,d,b)){
 ++fixCount;clip(p,d,b,-1,false,elapsed(actor,d,a));check=now+240;
 }
 }
 unsigned exitAge()const{return invoke<unsigned>(0x582C0998B0981713ull)-exitTick;}
 bool beginExit(U now){
 if(!keepPair()||phoneUntil||who!=Lucia||!playing(p,d,b)||!playing(actor,d,a))return false;
 // Jason's arm has to come out from under Lucia before the normal get-up.
 bool sleeping=pose==Joined;
 a=sleeping?0xa21a652cu:0x71aae4adu;
 b=sleeping?0xb7862f21u:0x0dc29854u;
 exitTick=invoke<unsigned>(0x582C0998B0981713ull);
 leaving=true;adjust=0;check=now+250;fixCount=0;
 clip(actor,d,a);clip(p,d,b);
 trace("Shared exit %d",pose);
 return true;
 }
 void releaseExit(){
 if(!leaving||!a)return;
 if(exists(actor))stopClip(actor,d,a);
 a=0;props.releasePlayer();
 trace("Hand over to get up %u",exitAge());
 }
 void exitTickPair(U now){
 unsigned t=exitAge();
 if(a)props.replace(actor,now,1.f,pose==Joined);
 if(pose==Embrace)props.install(p,1,now);
 if(t>(pose==Joined?11370u:11050u)){stage(pose==Joined?Napping:Lounging,now);return;}
 if(now<check)return;
 check=now+55;
 if(playing(p,d,b))return;
 Hash act=action(p);
 if((!homeAction(act)&&act!=0x6c8555b7)||++fixCount>3){stop();return;}
 float part=t/(pose==Joined?11667.f:11333.f);
 clip(p,d,b,-1,false,part);
 check=now+350;
 trace("Shared exit resumed %.3f",part);
 }
 void openPhone(U now){
 if(!locked)return;
 if(!keepPair()){
 hold=now+3800;
 if(pose!=Napping&&pose!=Alone)stage(Alone,now);
 return;
 }
 // Yield the player's secondary animation slot to the interactive task.
 // Keep the resident in the corresponding base pose throughout.
 if(!phoneUntil){
 props.releasePlayer();
 if(a&&exists(actor))stopClip(actor,d,a);
 if(variant&1){
 bool asleep=pose==Joined;
 Hash j=asleep?0x3e5d5c13:0x4a48e8b8,l=asleep?0x7b05e7d0:0xd731266f;
 a=who==Lucia?j:l;b=who==Lucia?l:j;
 clip(p,d,b,-1,true);variant++;
 check=now+220;
 }
 trace("Paired phone begin %d",pose);
 }
 phoneUntil=now+1500;
 }
 void closePhone(U now){
 if(!phoneUntil)return;
 phoneUntil=0;
 if(!keepPair())return;
 if(a&&exists(actor)&&exists(p)&&!playing(actor,d,a))clip(actor,d,a,-1,true,elapsed(p,d,b));
 props.active=true;bedding.scan(bed,1);
 idle=now+2800;check=now+320;
 trace("Paired phone end %d",pose);
 }
 void tick(E me,E partner,Bed frame,Hash resident,Mode mode,U now,Hash flags){
 if(locked&&(partner!=p||actor!=me||!safe(p,me)||inside(p)!=inside(me)||d2(pos(p),frame.at)>1.9f)){
 stop();hold=now+15000;return;}
 if(locked&&mode==Waiting&&pose==Alone&&now>start+5000)stage(Napping,now);
 if(locked&&mode==Waiting&&pose==Lounging&&now>start+12000)stage(Napping,now);
 if(locked&&mode==Waiting&&clockMinute()>=420&&clockMinute()<1260){stop();return;}
 if(locked){level();pocket.tick(p,now);}
 if(locked&&mode==Sleeping&&now>start+6100&&pose==Alone){stop();return;}
 if(!locked&&now<next)return;
 if(!locked){
 if(mode==Sleeping||mode==Rising)return;
 next=now+300;
 if(flags||now<hold||!opt(L"Bedtime",1)||!safe(partner,me))return;
 bool insideHome=inside(partner)==inside(me);
 if(!insideHome&&(inside(partner)||!routine.familiar(partner,now)||d2(pos(partner),frame.at)>625.f))return;
 if(partner!=p){p=partner;actor=me;bed=frame;who=resident;settled=0;walk=0;}
 Hash act=action(p);int tm=clockMinute();bool late=tm>=1380||tm<360;
 bool lying=act==rest&&onMattress(pos(p),frame);
 if(!lying){
 settled=0;
 bool ready=homeAction(act)||(act==0x6c8555b7&&(routine.familiar(p,now)||approach.actor==p));
 if(!insideHome&&act==rest)return;
 if(insideHome&&opt(L"Outfits",1)&&!clothes.original&&now<routine.actionSince+2750&&!approach.going)return;
 approach.guide(p,me,act,frame,now,late&&(mode==Resting||mode==Waiting)&&ready&&d2(pos(p),frame.at)<625.f);
 
 return;
 }
 approach={};if(!settled)settled=now;
 if(now<settled+3200||fabsf(bone(p,56200).z-contact(frame)-.13f)>.092f)return;
 if(mode==Waiting&&late&&now>settled+9100)stage(Napping,now);
 if(mode==Resting&&now>hold&&invoke<Hash>(0x1042FF45EADB37E1ull)>0)stage(SideBySide,now);
 return;
 }
 if(flags&0x80000141u){stop();return;}
 if(joining){joinTickPair(now);return;}
 if(leaving){exitTickPair(now);return;}
 if(mode==Resting&&!flags&&now>hold&&invoke<Hash>(0x1042FF45EADB37E1ull)>0){
 if(pose==Napping||pose==Alone)stage(Joined,now);
 if(pose==Lounging)stage(SideBySide,now);
 if(pose==SideBySide&&now>start+4600){lean(now);}

 }
 if(mode==Phone&&keepPair()&&!phoneUntil)openPhone(now);
 if(phoneUntil){
 if(!keepPair()||(mode!=Resting&&mode!=Phone))phoneUntil=0;
 else if(mode!=Phone&&!isPhone(actor)&&now>=phoneUntil)closePhone(now);
 }
 if((mode==Rising||(mode==Phone&&!phoneUntil)||mode==Sleeping)&&pose!=Alone&&pose!=Napping)stage(Alone,now);
 // This part of the apartment animation moves the resident from her lane
 // towards the centre. Finish even with the alarm open, before root motion
 // begins to lift her off the mattress. Use the stable pose on interruption.
 if(pose==Moving&&(mode==Resting||mode==Alarm)){
 float f=elapsed(actor,d,a);
 if(f>.711f||now>start+6050||(now>=check&&!playing(actor,d,a)))stage(Embrace,now);
 }
 if(pose==SideBySide||pose==Moving||pose==Lounging)props.install(p,1,now,pose!=Moving||elapsed(actor,d,a)<.315f);
 if(pose==Moving){
 float f=elapsed(actor,d,a);
 if(now>=check&&!playing(p,d,b)){
 trace("Interrupted %.2f action%x",f,action(p));
 if(!homeAction(action(p))&&action(p)!=0x6c8555b7){stop();hold=now+8000;return;}
 if(++fixCount>5){stage(Embrace,now);return;}
 cancelNow(p);clip(p,d,b,-1,true,f);check=now+250;
 }

 if(f>.388f&&f<.71f&&playing(p,d,b))shift(f);
 if(now>=start+280&&!props.active){props.active=true;bedding.scan(bed,1);}
 if(props.active)props.replace(actor,now,fminf(1.f,fmaxf(0.f,(float(now-start)-1890.f)/500.f)));

 return;
 }
 if(pose==Embrace||pose==Joined){
 if(phoneUntil){
 if(pose==Embrace)props.install(p,1,now);
 }else{
 if(pose==Embrace&&(tender||loading||(!flags&&mode==Resting)))embraceTick(now);
 else if(mode==Resting&&!flags&&now>=idle)vary(now);
 if(tender>=4&&(who==Jason||tender!=4||now>began+1610)){
 if(!props.away||(!props.n&&now<began+350)){
 props.away=true;bedding.scan(bed,1);
 }
 for(auto o:props.dummy)if(exists(o)&&handset(model(o)))invoke<void>(0x37B27ED0E86B4B03ull,o,false);
 for(int i=0;i<props.n;i++)if(exists(props.hidden[i])&&handset(model(props.hidden[i])))invoke<void>(0x37B27ED0E86B4B03ull,props.hidden[i],false);
 }else{
 if(props.away){
 props.away=false;
 for(auto o:props.dummy)if(exists(o)&&handset(model(o)))invoke<void>(0x37B27ED0E86B4B03ull,o,true);
 }
 props.update(actor,p,pose==Embrace,now);
 }
 }
 }
 
 if(now<check)return;
 check=now+(settledExit?0:35);
 bool alive=playing(p,d,b);
 V hip=bone(p,56200),head=bone(p,21030);
 if(now>=last&&opt(L"Diagnostics",0)){
 trace("Duo %d %.3f %.3f z%.3f hip%.3f head %.2f %.2f %.3f act%x",pose,a?elapsed(actor,d,a):0.f,elapsed(p,d,b),pos(p).z,hip.z,head.x,head.y,head.z,action(p));
 last=now+950;
 }
 if(!alive){
 Hash act=action(p);
 if((!homeAction(act)&&act!=0x6c8555b7&&act!=0x7e3a8c0f)||++fixCount>10){stop();hold=now+8000;return;}
 if(!settledExit&&pose!=Embrace&&pose!=Joined)cancelNow(p);
 recover=now+1250;mismatch=0;
 if(opt(L"Diagnostics",0))trace("Resync %d",pose);
 clip(p,d,b,-1,true,a&&!phoneUntil?elapsed(actor,d,a):0.f);
 check=now+380;return;
 }
 if(now>=recover)fixCount=0;
 if(a&&!phoneUntil&&mode==Resting&&!isPhone(actor)&&!playing(actor,d,a))clip(actor,d,a,-1,true,elapsed(p,d,b));
 {
 if(tender||(who==Jason&&now<start+3100))return;
 float target=contact(frame)+(pose==Joined?(who==Lucia?.197f:.161f):pose==Embrace?.133f:.126f);
 float err=target-hip.z;
 // A freshly restarted task eases into the right height. Moving the
 // character in response to that transient creates a second jump.
 if(fabsf(err)<.069f||fabsf(err)>=.52f||now<recover){mismatch=0;return;}
 if(!mismatch)mismatch=now;
 if(now>=mismatch+830){
 mismatch=0;
 recover=now+2300;
 V v=pos(p);v.z+=fminf(.44f,fmaxf(-.44f,err*.9f));
 if(fabsf(v.z-contact(frame))<.455f){
 invoke<void>(0x53E25C7ADC65CCAEull,p,v,true,true,false,-1.f);
 check=now+95;
 }
 }
 }
 }
} share;

// Only a confirmed join can earn a point. Keep the latch through a player's
// exit and re-entry while the same resident is still resting.
struct SharedRest {
 E resident{}; bool paid=false,pending=false;
 float before=0; U lastSeen=0;
 bool occupied(E p,E me,Bed bed,U now){
  bool present=safe(p,me)&&inside(p)==inside(me)&&
    ((share.locked&&share.p==p&&d2(pos(p),bed.at)<1.9f)||
     (action(p)==rest&&onMattress(pos(p),bed)));
  if(!present){if(now>lastSeen+3000){paid=false;pending=false;}return false;}
  if(resident!=p||now>lastSeen+30000){resident=p;paid=false;pending=false;}
  lastSeen=now;
  return true;
 }
 static float score(){return invoke<float>(0x90E741FD01D39097ull);}
 bool eligible()const{
  if(paid||!opt(L"RelationshipPoints",1)||!invoke<Hash>(0x1042FF45EADB37E1ull))return false;
  float v=score();
  return isfinite(v)&&v>=0&&v<100&&floorf(v)==v;
 }
 void begin(bool together){
  pending=together&&eligible();
  if(pending)before=score();
 }
 void confirm(E p,E me,Bed bed,U now){
  if(!pending)return;
  pending=false;
  if(p!=resident||!occupied(p,me,bed,now)||d2(pos(me),bed.at)>.7f)return;
  float value=score();
  if(!isfinite(value)||value<0||value>100||!isfinite(before))return;
  if(value>before||value>=100){paid=true;return;}
  if(value!=before||floorf(value)!=value)return;
  invoke<void>(0xE511D254B392363Dull,int(value)+1,0);
  float after=score();
  paid=after>value;
  trace("Shared rest score %.2f -> %.2f",value,after);
 }
} sharedRest;

struct Session {
 V start{};float yaw=0;U cell=0;int wakeTime=0;unsigned sleepAt=0,cutAt=0;U verify=0;Bed b{};E actor{};Hash home=0,role=0,phase=0;int room=0,id=0,alarmIndex=0,side=0;
 Mode mode=Off;U stamp=0,next=0,wait=0,status=0;Hash costume=0;
 bool changed=false,clothed=false,requestedRest=false,deferExit=false;
 void go(Mode m,U now){
 trace("Rest mode %d -> %d, phase %08x",mode,m,phase);mode=m;stamp=now;ui.clear();status=0;
 }
 void close(bool cancel=false){
 sharedRest.pending=false;
 if(!mode){share.stop();return;}
 approach={};share.stop();view.release();ui.clear();existing.release();
 if(cancel&&mode>=Entering&&exists(actor)&&player()==actor&&inside(actor)==room&&d2(pos(actor),b.at)<1.f){
 clearTask(actor);
 if(d2(start,b.at)<5.f&&!(states(nullptr)&0x800001c7u)){
 invoke<void>(0x53E25C7ADC65CCAEull,actor,start,false,false,true,0.f);
 invoke<void>(0xBA3B9AE430D463F9ull,actor,yaw);
 }
 }
 bedding.show();if(id)scenes.drop(id);
 if(costume){if(clothed&&exists(actor)&&player()==actor)apply(actor,costume);release(costume);}
 *this={};wait=GetTickCount64()+2000;
 }
 void prepare(E me,Hash key,Bed bed,Hash who,U now){
 b=bed;home=key;actor=me;room=inside(me);role=who==Lucia?0x257e5bac:0x2fe5af54;
 V o=offset(b,0,1.065f);float frame[]={o.x,o.y,o.z-.595f,b.angle-3.14159265f};
 id=scenes.make(who==Lucia?0xf6cb8513u:0xbf75a474u,frame);
 if(!id){share.stop();wait=now+9000;return;}
 bedding.scan(b,0);go(Prepare,now);
 }
 void update(E me,Home h,Hash who,U now,Hash flags){
 if(!mode){
 if(now<wait||now<next||flags||!h.id||!exists(me))return;
 next=now+1200;
 auto v=pos(me);
 if(!h.near(v)||!inside(me)||!canEnter(me))return;
 Bed bed=pickBed(me,v,h.id,false);
 if(bed.id==queen6&&d2(v,bed.at)<24.f&&opt(L"ApartmentBed",1))prepare(me,h.id,bed,who,now);
 return;
 }
 if(!exists(me)||me!=actor||home!=h.id||!h.near(pos(me))||!inside(me)||inside(me)!=room||flags&0x80000141u){close();return;}
 V v=pos(me);float dist=d2(v,b.at);
 if(dist>(mode>=Entering?14.f:48.f)){close();return;}
 Hash old=phase;
 int state=scenes.state(id,&phase);
 if(state<0){trace("Scene invalid");close(true);return;}
 auto age=now-stamp;
 if((phase!=old||now>status)&&opt(L"Diagnostics",0)){
 V cam=invoke<V>(0x13D4BE90ACAD1FDAull);
 trace("Stage %d +%llu flags %x scene %x %08x at %.2f %.2f %.3f camera %.2f %.2f %.2f",mode,age,flags,state,phase,v.x,v.y,v.z,cam.x,cam.y,cam.z);
 status=now+(mode==Sleeping?550:4000);
 }
 if(mode>=Entering)invoke<void>(0xF863094301664992ull,0,0xf2bb78bbu,true);
 
 if(mode>=Waiting&&now>next){
 bedding.scan(b,1);
 bool changing=(share.pose==Moving&&!props.n)||((mode==Entering||mode==Waiting)&&age<1800)||(mode==Resting&&age<8500);
 next=now+(changing?40:props.active&&props.n==0?110:650);
 }

 E other=story(who);
 if(mode==Prepare&&share.locked&&exists(share.p)&&share.p==other&&share.p!=me)share.level();
 if(mode>=Waiting)share.tick(me,other,b,who,mode,now,flags);
 bool together=mode>=Prepare&&sharedRest.occupied(other,me,b,now);
 switch(mode){
 case Prepare:{
 if(!flags&&canEnter(me)&&lookingAtBed(b,v,invoke<V>(0xA44F6468DBED263Full,me),invoke<float>(0x5ACC207E04945AEFull,me))){
 existing.tick(b,now);
 if(!requestedRest){
 ui.show(1,together&&sharedRest.eligible());
 if(ui.hit(0,Y,0x8000)){requestedRest=true;ui.clear();trace("Rest requested while loading");}
 }
 }else{requestedRest=false;ui.clear();existing.release();}
 if(age>18000){close();return;}
 if((state&1)&&!(state&2)){
 
 if(!scenes.start(id)){close();return;}}
 if(state&4){
 scenes.set(id,0x5366b743,1,role==0x2fe5af54);
 go(Waiting,now);}
 break;
 }
 case Waiting:{
 if(!opt(L"ApartmentBed",1)){close();return;}
 if(now>=verify){verify=now+3000;Bed check=pickBed(me,v,home,false);
 if(check.id!=b.id||d2(b.at,check.at)>.0025f||fabsf(b.angle-check.angle)>.035f){close();return;}}
 
 bool nearby=!flags&&canEnter(me)&&lookingAtBed(b,v,invoke<V>(0xA44F6468DBED263Full,me),invoke<float>(0x5ACC207E04945AEFull,me));
 if(nearby){
 invoke<void>(0xF863094301664992ull,0,0xf2bb78bbu,true);
 existing.tick(b,now);
 bool bonus=together&&sharedRest.eligible();
 if(!requestedRest&&(ui.menu!=1||ui.asleep!=bonus)){ui.show(1,bonus);break;}
 if(requestedRest||ui.hit(0,Y,0x8000)){
 requestedRest=false;
 start=v;yaw=heading(me);if(!scenes.enter(id,me,role)){close();return;}
 sharedRest.begin(together);
 go(Entering,now);
 }
 }else {requestedRest=false;ui.clear();existing.release();}break;}
 case Entering:
 if(share.locked&&who==Lucia&&share.pose==Napping&&invoke<Hash>(0x1042FF45EADB37E1ull)>0)
 view.joining(b,share.joining?share.joinAge():age*.000804f);
 if(age>5360&&age<6740&&dist<.7f&&!flags)share.joinStart(now);
 if(share.joining&&age<16000)break;
 if(dist<.7f&&age>4500&&phase!=0xc8beb10c&&phase!=0xf24da9c1&&phase!=0xf378adfd){
 sharedRest.confirm(other,me,b,now);go(Resting,now);
 if(share.pose!=Joined||!share.joinBlend)view.update(b,0);
 }
 else if(age>18000){close(true);}
 break;
 case Resting:
 case Alarm:
 if(dist>1.7f){trace("Distance fallback %.2f",dist);close(true);return;}
 if(isPhone(me)){
 scenes.set(id,0xf505ac9a,1,1);go(Phone,now);view.update(b,1);return;}
 if(flags)break;
 if(mode==Resting){
 
 if(cell&&now<cell){
 if(now>cell-580&&now<cell-490)invoke<bool>(0x045C4FA1175DA798ull,0,0x4cf871d0u,1.f);
 break;}
 bool closePair=share.pose==Embrace&&!share.loading&&!share.tender&&now>share.start+700&&opt(L"Affection",1)&&invoke<Hash>(0x1042FF45EADB37E1ull)>0;
 bool closer=share.pose==Embrace&&share.tender==2&&opt(L"Affection",1)&&invoke<Hash>(0x1042FF45EADB37E1ull)>0;
 ui.show(closer?10:2,closePair);
 if(closer&&now>share.began+360&&ui.hit(3,accept,0x1000)){share.blend(4,now);return;}
 if(closePair&&ui.hit(3,accept,0x1000)){share.loading=true;share.requested=now;return;}
 if(age>240&&(ui.hit(2,back,0x2000)||tap(0x8ffc75d6)||(edge&0x40))){
 deferExit=share.beginExit(now);
 if(deferExit)go(Rising,now);
 else if(scenes.set(id,0x11efb101,1,1)){go(Rising,now);view.release();}else close(true);
 }else if(age>240&&ui.hit(1,sleep,0x4000)){
 alarmIndex=defaultAlarm(clockMinute()/60);go(Alarm,now);
 }else if(ui.hit(0,phone,1)||tap(0x911cb09eu)||tap(0x4cf871d0u)||(edge&1)){
 trace("Phone requested");share.openPhone(now);
 ui.clear();cell=now+900;
 }
 }else {
 ui.show(3+alarmIndex);
 if(age<250)break;
 int move=ui.direction();
 if(move){alarmIndex=(alarmIndex+move+4)%4;ui.show(3+alarmIndex);stamp=now;}
 else if(ui.hit(2,back,0x40))go(Resting,now);
 else if(ui.hit(1,accept,0x4000)){
 if(!costume)costume=save(me);
 int t=clockMinute();
 wakeTime=alarmMinute(alarmIndex);
 if(wakeTime<0){go(Resting,now);break;}
 if(opt(L"Diagnostics",0))trace("Alarm target %d sun clock %02d:%02d",alarmIndex,wakeTime/60,wakeTime%60);
 scenes.set(id,0x4cf23d14,1,(wakeTime-t+1440)%1440<403);
 scenes.set(id,0xf38368d8,2,0);scenes.set(id,0x936926b9,2,0);
 scenes.set(id,0xbd98e064,2,wakeTime/60);scenes.set(id,0x015ed268,2,wakeTime%60);
 scenes.set(id,0x8ebf78a5,1,int(now%2));
 scenes.set(id,0x485859d3,1,invoke<Hash>(0x1042FF45EADB37E1ull)>0);
 if(!scenes.set(id,0x053c9c31,1,1)){go(Resting,now);return;}
 sleepAt=invoke<unsigned>(0x582C0998B0981713ull);
 go(Sleeping,now);view.release();
 }
 }
 break;
 case Phone:
 if(!isPhone(me)&&age>450){
 scenes.set(id,0xf505ac9a,1,0);go(Resting,now);share.closePhone(now);side=2;view.update(b,side);
 }
 break;
 case Rising:
 if(deferExit){
 if(share.leaving&&share.exitAge()<2410)break;
 share.releaseExit();deferExit=false;
 if(!scenes.set(id,0x11efb101,1,1)){close(true);return;}
 view.release();
 }
 if(share.leaving&&age<12500)break;
 if((dist>1.05f&&age>4500)||age>11000){
 int tm=clockMinute();
 if(share.locked&&dist>1.05f&&(tm>=1260||tm<420)){
 view.release();ui.clear();existing.release();
 bedding.show();scenes.drop(id);id=0;
 if(costume){release(costume);costume=0;}
 if(share.pose!=Napping&&share.pose!=Lounging)share.stage(Napping,now);
 Bed retained=b;*this={};prepare(me,h.id,retained,who,now);
 }else close(dist<1.05f);
 }
 break;
 case Sleeping:{
 // The story scene cuts from the bed to the exterior before advancing time.
 // Use game milliseconds so a pause does not consume the dressing prompt.
 unsigned tick=invoke<unsigned>(0x582C0998B0981713ull),t=tick-sleepAt;
 if(!changed&&(phase==0x54b3a862||phase==0x9182a81e||phase==0xefa61938)){
 int minute=clockMinute();
 if(minute!=wakeTime)invoke<void>(0xB8D92EFD5703A770ull,sunTime[alarmIndex],true);
 cutAt=tick;changed=true;trace("Alarm %d, from %d to %d at +%u phase %08x",alarmIndex,minute,clockMinute(),t,phase);
 }
 unsigned elapsedCut=tick-cutAt;
 if(costume&&!clothed&&changed&&phase!=0x54b3a862&&elapsedCut>=5000&&elapsedCut<9000)ui.show(7);else if(ui.menu==7)ui.clear();
 if(ui.menu==7&&ui.hit(0,accept,0x1000)){clothed=true;trace("Dressing chosen");ui.clear();}
 if((t>15500&&dist>1.05f&&!(flags&0x80))||t>30000)close(dist<1.05f);
 break;
 }
 default:break;
 }
 }
} session;

static bool couple(){return invoke<Hash>(0x1042FF45EADB37E1ull)>0;}
static void quietTalk(){invoke<void>(0xF863094301664992ull,0,0xf2bb78bbu,true);}
struct Affection{
 static constexpr Hash dict=0xf6657f60u;
 struct Person {E ped{};V initial{},target{};float angle=0,yaw=0;Hash anim=0;bool col=false;};
 Person pair[2]{};E actor{},other{};int room=0;
 Prompts choice{};int phase=0;bool requested=false;U since=0,next=0,cool=0,deadline=0;
 bool active(){return phase>0;}
 void release(){
 choice.clear();
 for(auto& r:pair){
 if(!exists(r.ped))continue;
 if(r.anim)stopClip(r.ped,dict,r.anim);
 if(r.col)invoke<void>(0xF6BAC47309907DF6ull,r.ped,true,true,false);
 freeze(r.ped,false);
 }
 if(requested)drop(dict);
 *this={};cool=GetTickCount64()+800;
 }
 void pose(int k,U now){
 choice.clear();
 const Hash clips[][2]={{0,0},{0,0},{0x60e22780,0x1c8e04ba},{0x658824b1,0x56dcd8cc},{0xcb999961,0x77811fbf}};
 for(int i=0;i<2;i++){
 auto& r=pair[i];if(r.anim)stopClip(r.ped,dict,r.anim);
 r.anim=clips[k][i];clip(r.ped,dict,r.anim,-1,true,0,true);
 }
 phase=k;since=now;next=now+190;trace("Partner action %d",k);
 }
 void place(float t){
 t=t*t*(3.f-2.f*t);
 for(auto &r:pair){
 V x=r.initial,y=r.target;
 float d=atan2f(sinf(r.yaw-r.angle),cosf(r.yaw-r.angle));
 V q={x.x+(y.x-x.x)*t,x.y+(y.y-x.y)*t,x.z+(y.z-x.z)*t};
 invoke<void>(0x53E25C7ADC65CCAEull,r.ped,q,true,true,false,-1.f);
 invoke<void>(0xBA3B9AE430D463F9ull,r.ped,r.angle+d*t);
 }
 }
 void begin(E me,E partner,Hash who,U now){
 choice.clear();actor=me;other=partner;room=inside(me);
 pair[0].ped=who==Lucia?me:partner;pair[1].ped=who==Lucia?partner:me;
 for(auto &r:pair){r.initial=pos(r.ped);r.angle=heading(r.ped);}
 V j=pair[0].initial,l=pair[1].initial;
 float h=atan2f(j.x-l.x,l.y-j.y);
 float dx=.055f*cosf(h)-.291f*sinf(h),dy=.055f*sinf(h)+.291f*cosf(h);
 pair[0].target={(l.x+j.x-dx)*.5f,(l.y+j.y-dy)*.5f,j.z};
 pair[1].target={(l.x+j.x+dx)*.5f,(l.y+j.y+dy)*.5f,j.z-.086f};
 pair[0].yaw=h;pair[1].yaw=h+3.14159265f;
 for(auto& r:pair){
 cancelNow(r.ped);
 r.col=!invoke<bool>(0xF0BA562555D0522Cull,r.ped);
 if(r.col)invoke<void>(0xF6BAC47309907DF6ull,r.ped,false,true,false);
 freeze(r.ped,true);
 }
 phase=1;since=now;deadline=now+60000;trace("Embrace started");
 }
 bool available(E me,E p,Home h,Hash who){
 if(!who||!h.near(pos(me))||!inside(me)||!safe(p,me)||inside(me)!=inside(p))return false;
 V v=pos(me),q=pos(p);float len=d2(v,q);
 if(len<.11f||len>2.0f||fabsf(q.z-v.z+(who==Lucia?.091f:-.091f))>.135f)return false;
 V f=invoke<V>(0xA44F6468DBED263Full,me);
 if(f.x*(q.x-v.x)+f.y*(q.y-v.y)<.70f*sqrtf(len))return false;
 auto free=[](E e){return invoke<float>(0x5ACC207E04945AEFull,e)<.42f&&!invoke<bool>(0xA848BFF0F7C2B682ull,e)&&bone(e,21030).z-pos(e).z>.34f;};
 if(!canEnter(me)||!free(me)||!free(p)||!couple()||isPhone(p))return false;
 Hash a=action(p);
 if(a!=0x6c8555b7&&!homeAction(a))return false;
 return a!=rest&&invoke<bool>(0xD2DC5E5303200848ull,me,p,false,false)&&opt(L"Affection",1);
 }
 void tick(E me,E p,Home h,Hash who,U now,Hash flags){
 if(!phase){
 if(now<cool||now<next)return;
 if(flags||share.locked||session.mode>=Entering||ui.menu||!available(me,p,h,who)){
 if(requested||choice.menu)release();
 next=now+150;return;
 }
 requested=true;if(!ask(dict))return;
 if(choice.menu!=8){choice.show(8);return;}
 if(choice.hit(0,sleep,0x2000))begin(me,p,who,now);
 return;
 }
 if(flags&0x800001c7u||me!=actor||p!=other||!safe(p,me)||inside(p)!=room||inside(me)!=room||!h.near(pos(me))||d2(pos(me),pos(p))>3.5f){
 release();return;
 }
 quietTalk();
 if(flags){if(now>deadline)release();return;}
 U age=now-since;
 if(phase==1){
 place(fminf(1,age/385.f));if(age>=385)pose(2,now);return;
 }
 if(phase==5){
 place(fmaxf(0,1.f-age/360.f));if(age>=360)release();return;
 }
 if(now>=next){
 next=now+160;
 for(int i=0;i<2;i++){
 auto& r=pair[i];
 if(!playing(r.ped,dict,r.anim)){
 if(!homeAction(action(r.ped))&&action(r.ped)!=0x6c8555b7){release();return;}
 cancelNow(r.ped);place(1);clip(r.ped,dict,r.anim,-1,true,elapsed(pair[1-i].ped,dict,pair[1-i].anim),true);
 }
 }
 }
 if(phase==2&&age>275)choice.show(9);
 if(now>=deadline||(choice.menu==9&&choice.hit(2,back,0x40))){
 choice.clear();phase=5;since=now;return;
 }
 if(phase==2&&choice.menu==9){
 if(choice.hit(0,sleep,0x2000))pose(3,now);
 else if(choice.hit(1,accept,0x4000))pose(4,now);
 }else if((phase==3&&age>=2640)||(phase==4&&age>=3590))pose(2,now);
 }
} affection;

static void unload(){affection.release();session.close(true);alignBed.stop();clothes.finish(true);}

static void run(){
 if(!setup()||!ready())return;
 trace("0.12.28 ready");registerEnd(self,unload);
 clothes.load();Home h{};U next=0,check=0;
 for(;;){
 scriptWait(session.mode||affection.active()||affection.choice.menu?0:120);U now=GetTickCount64();Hash flags=states(nullptr);
 controls();if(flags&0x80000141u){affection.release();session.close();alignBed.stop();continue;}
 E me=player();if(!exists(me)){affection.release();session.close();continue;}
 Hash who=me==story(Jason)?Lucia:me==story(Lucia)?Jason:0;
 if(now>next){next=now+2500;h=who?residence(who):Home{};}
 if(!affection.active()&&!flags&&now>=check){
 check=now+250;
 routine.tick(h,me,who?story(who):E{},who,now,(session.mode>=Entering&&session.mode!=Resting)||share.locked,session.mode>=Waiting);
 }
 if(!affection.active())session.update(me,h,who,now,flags);
 affection.tick(me,who?story(who):E{},h,who,now,flags);
 }
 }
}
using nest::run;
BOOL WINAPI DllMain(HMODULE m,DWORD why,LPVOID){if(why==DLL_PROCESS_ATTACH){self=m;scriptRegister(m,run);}else if(why==DLL_PROCESS_DETACH){scriptUnregister(m);}return TRUE;}
