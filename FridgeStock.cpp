// Offline Homestead compatibility plugin. ViceHook SDK 0.3.4 / game 1.0.2.1
#include "nativecaller.h"
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
using V = Vector3;
using E = Entity;
using U = uint64_t;
using namespace vh;
static constexpr U fridgeKey=0x4ab6e467100191dcULL;
static void trace(const char* fmt,...) {
 char msg[512]="[FridgeStock] "; va_list a;va_start(a,fmt);vsnprintf(msg+14,498,fmt,a);va_end(a);logLine(msg);
}
static V pos(E e){return invoke<V>(0x6C660BB25792A0F9ULL,e,true);}
static U model(E e){return invoke<U>(0x6DEF2C9A2589560CULL,e);}
static E player(){return invoke<E>(0x6471F11FF69D8A77ULL);}
static bool exists(E e){return e.valid() && invoke<bool>(0xD1F0E9882BD42914ULL,e);}
static float heading(E e){return invoke<float>(0x91D0AAF83DCF226AULL,e);}
static float dist2(V a,V b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}

#include <share.h>
#include <cwchar>
#include <cstdlib>
static V relative(V a,float angle,float dx,float dy,float dz){
 float s=sinf(angle),c=cosf(angle);
 return {a.x+c*dx-s*dy,a.y+s*dx+c*dy,a.z+dz};
}
static void place(E e,V p,float yaw,float roll=0){
 invoke<void>(0x53E25C7ADC65CCAEULL,e,p,true,true,false,-1.0f);
 invoke<void>(0x0121BBE16337CEB2ULL,e,V{0,roll,yaw},2,false);
}
static void park(E e){
 invoke<void>(0xF6BAC47309907DF6ULL,e,false,false,false);
 invoke<void>(0x294E68AB82610485ULL,e,true);
 invoke<void>(0x37B27ED0E86B4B03ull,e,true);
}

// Homestead replaces the appliance when the property streams back in.
// Only trust an event from this game process, verified against the live world.
static wchar_t eventsPath[1024];
static E recent[8];
static void readEvents(){
 static long cursor=0;
 static bool current=false;
 static unsigned next=0;
 WIN32_FILE_ATTRIBUTE_DATA st{};
 if(!GetFileAttributesExW(eventsPath,GetFileExInfoStandard,&st))return;
 if(st.nFileSizeHigh || st.nFileSizeLow>0x7fffffffUL)return;
 if(st.nFileSizeLow<DWORD(cursor)){
  cursor=0;current=false;next=0;for(auto& e:recent)e={};
 }
 if(st.nFileSizeLow==DWORD(cursor))return;
 FILE *f=_wfsopen(eventsPath,L"rb",_SH_DENYNO);if(!f)return;
 if(fseek(f,cursor,SEEK_SET)){fclose(f);return;}
 char line[1536];
 long start=cursor;
 while(cursor-start<262144 && fgets(line,sizeof line,f)){
  if(!strchr(line,'\n') && feof(f))break;
  long offset=ftell(f);if(offset<0)break;cursor=offset;
  if(auto s=strstr(line,"loaded into process ")){
   current=strtoul(s+strlen("loaded into process "),nullptr,10)==GetCurrentProcessId();
   next=0;for(auto& e:recent)e={};
  }
  if(!current)continue;
  auto s=strstr(line,"making: an object of model ");
  if(!s || strtoull(s+strlen("making: an object of model "),nullptr,16)!=fridgeKey)continue;
  s=strstr(s,", entity ");E e{};
  if(s&&sscanf(s,", entity %llx %llx",&e.a,&e.b)==2&&e.valid())recent[next++%8]=e;
 }
 fclose(f);
}
static bool matches(E e,V p){
 return exists(e)&&model(e)==fridgeKey&&dist2(pos(e),p)<.25f;
}
static E findFridge(V p){
 readEvents();
 for(auto e:recent)if(matches(e,p))return e;
 using Near=int(*)(int,const V*,float,E*,int);
 auto nearby=reinterpret_cast<Near>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"),"worldGetNear"));
 if(nearby){
  E list[32]{};
  int n=nearby(2,&p,1.8f,list,32);
  for(int i=0;i<n&&i<32;i++)if(matches(list[i],p))return list[i];
 }
 int items=invoke<int>(0xCCDFF9A55E50E9F7ull,true);
 if(!invoke<bool>(0xAC10A3892CF89A2Eull,items))return {};
 invoke<int>(0xF9ACE1E1A64A83B4ull,p,1.65f,items,3);
 int m=invoke<int>(0x539FE756AA0D1C8Aull,items);
 E found{};
 for(int i=0;i<m&&i<256;i++){
  int item=invoke<int>(0xF05489EDD8A5D1D3ull,i,items);
  E e=invoke<E>(0x2B1050F111FB3F50ull,item);
  if(matches(e,p)){found=e;break;}
 }
 invoke<void>(0xEFAB646D8ED43960ull,items);
 return found;
}

struct Item { U key; float x,y,z,yaw; };
static constexpr Item shelf[]={
 // Patriot
 {0x04677b5a1258641eULL, -0.29f, -0.596f, 0.797f, 0.12f},
 {0x04677b5a1258641eULL, -0.208f, -0.607f, 0.797f, -0.28f},
 {0x04677b5a1258641eULL, -0.292f, -0.506f, 0.797f, -0.65f},
 {0x04677b5a1258641eULL, -0.21f, -0.516f, 0.797f, 0.31f},
 // Zesta
 {0x05cfbb867fab157bULL, -0.097f, -0.593f, 0.797f, -0.09f},
 {0x05cfbb867fab157bULL, -0.013f, -0.588f, 0.797f, 0.33f},
 {0x05cfbb867fab157bULL, -0.068f, -0.504f, 0.797f, 0.73f},
 // Baracoa
 {0x0c2fe8cb190439adULL, 0.099f, -0.61f, 0.797f, -0.27f},
 {0x0c2fe8cb190439adULL, 0.089f, -0.535f, 0.797f, 0.4f},
 // Cherry sparkling water
 {0x05edf7ab3c13518dULL, 0.241f, -0.578f, 0.797f, -0.03f},
 {0x05edf7ab3c13518dULL, 0.266f, -0.488f, 0.797f, 0.65f},
 // Raine
 {0x5a3e5a241134df19ULL, -0.289f, -0.598f, 0.42f, 0.22f},
 {0x5a3e5a241134df19ULL, -0.211f, -0.612f, 0.42f, -0.17f},
 {0x5a3e5a241134df19ULL, -0.286f, -0.509f, 0.42f, -0.5f},
 {0x5a3e5a241134df19ULL, -0.206f, -0.518f, 0.42f, 0.5f},
 // Cerveza
 {0x1450ea743a5583a9ULL, -0.093f, -0.554f, 0.42f, 0.16f},
 {0x1450ea743a5583a9ULL, -0.007f, -0.558f, 0.42f, -0.35f},
 {0x1450ea743a5583a9ULL, -0.046f, -0.469f, 0.42f, -0.32f},
 // Watermelon
 {0x1cc12960ffa07401ULL, 0.083f, -0.609f, 0.42f, -0.15f},
 {0x1cc12960ffa07401ULL, 0.103f, -0.522f, 0.42f, 0.23f},
 // Wrapped sandwiches. The visible base is at the origin, not the bounds minimum.
 {0xada6cc3a105671abULL, 0.192f, -0.582f, 0.42f, -0.11f},
 {0xada6cc3a105671abULL, 0.294f, -0.549f, 0.42f, -0.03f},
};
static constexpr int count=sizeof shelf/sizeof shelf[0];
static E props[count], fridge;
static V saved;
static bool located;
static wchar_t layoutPath[1024];
static void initPath(){
 wchar_t base[900]={};
 GetModuleFileNameW(nullptr,base,890);
 auto end=wcsrchr(base,L'\\');if(end)*end=0;
 swprintf(eventsPath,1024,L"%ls\\mods\\Homestead\\homestead.log",base);
 wchar_t dir[900]={};
 DWORD n=GetEnvironmentVariableW(L"LARP_DATA_DIR",dir,880);
 if(!n||n>879){
  GetModuleFileNameW(nullptr,dir,880);
  auto last=wcsrchr(dir,L'\\');if(last)*last=0;
  wcscat(dir,L"\\data");
 }
 swprintf(layoutPath,1024,L"%ls\\homestead-layout.tsv",dir);
}
// Match only the saved refrigerator nearest the original Belville kitchen.
static void readLayout(){
 static FILETIME prev{};
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(!GetFileAttributesExW(layoutPath,GetFileExInfoStandard,&a)){
  if(GetLastError()==ERROR_FILE_NOT_FOUND){located=false;prev={};}return;
 }
 if(!CompareFileTime(&prev,&a.ftLastWriteTime))return;
 FILE *f=_wfsopen(layoutPath,L"rb",_SH_DENYNO);if(!f)return;
 char buf[1024];U k;V p{};float angle,best=225.f;
 V kitchen{-1438.9314f,2992.4402f,14.235698f};
 bool found=false;V target{};
 while(fgets(buf,sizeof buf,f)){
  if(sscanf(buf,"add %*s %*s %*s %*s %llx %f %f %f %f",&k,&p.x,&p.y,&p.z,&angle)!=5 || k!=fridgeKey)continue;
  float d=dist2(p,kitchen);
  if(d<best && isfinite(angle)){best=d;target=p;found=true;}
 }
 bool ok=!ferror(f);fclose(f);if(!ok)return;
 saved=target;located=found;prev=a.ftLastWriteTime;
 trace("Belville layout match %d",int(found));
}
static bool stockItem(int i){return exists(props[i]) && model(props[i])==shelf[i].key;}
static bool live(){return located && matches(fridge,saved);}
static V point(int i,V at,float h){
 const Item& s=shelf[i];return relative(at,h,s.x,s.y,s.z);
}

// Keep the live handle list in this process only, so Insert can reuse the
// props even if the host leaves them spawned. Never persist game handles.
static char cacheKey[80];
static void remember(){
 char buf[2048]={};int n=0;
 for(auto e:props)n+=snprintf(buf+n,sizeof(buf)-n,"%llx %llx ",e.a,e.b);
 SetEnvironmentVariableA(cacheKey,buf);
}
static void recover(){
 snprintf(cacheKey,sizeof cacheKey,"FridgeStock_v1_%lu",GetCurrentProcessId());
 char buf[2048]={};DWORD size=GetEnvironmentVariableA(cacheKey,buf,sizeof buf);
 if(!size||size>=sizeof buf)return;
 char* s=buf;
 for(auto &e:props){
  int n=0;
  if(sscanf(s,"%llx %llx %n",&e.a,&e.b,&n)!=2||n<=0){e={};break;}
  s+=n;
 }
}
static void clearStock(){
 bool changed=false;
 for(int i=0;i<count;++i)if(props[i].valid()){
  if(stockItem(i)){E e=props[i];invoke<void>(0x42E65B68B32C7387ull,&e);}
  props[i]={};changed=true;
 }
 if(changed){SetEnvironmentVariableA(cacheKey,nullptr);trace("Cleared shelf objects");}
 fridge={};
}
static void run(){
 initPath();recover();trace("1.1 automatic restock ready");
 ULONGLONG poll=0,retry[count]={},report=0;int last=-1;
 for(;;){
  scriptWait(250);
  auto now=GetTickCount64();
  if(now>=poll){readLayout();poll=now+1300;}
  E ped=player();
  if(!located){
   clearStock();last=-1;scriptWait(650);continue;
  }
  if(!live()){
   // Once stocked, keep the shelves for the full life of the appliance.
   // Only start a new search near the house.
   if(!exists(ped)||dist2(pos(ped),saved)>55.f*55.f){
    clearStock();last=-1;scriptWait(650);continue;
   }
   fridge=findFridge(saved);
   if(!live()){
    if(now>=report){trace("Waiting for the saved Belville fridge");report=now+60000;}
    clearStock();last=-1;scriptWait(350);continue;
   }
   trace("Found live Belville fridge, checking shelves");
   for(auto &t:retry)t=0;
   last=-1;
  }
  V at=pos(fridge);float h=heading(fridge);
  if(!isfinite(h))continue;
  bool dirty=false;
  for(int i=0;i<count;i++){
   if(!live())break;
   V q=point(i,at,h);
   if(!stockItem(i)){
    if(now<retry[i])continue;
    E obj{};
    if(!spawnObject(shelf[i].key,q,&obj)||!exists(obj)||model(obj)!=shelf[i].key){
     retry[i]=GetTickCount64()+8000;
     trace("Retrying slot %d later",i+1);continue;
    }
    props[i]=obj;park(obj);remember();
    place(obj,q,h+shelf[i].yaw);scriptWait(0);
   }else if(dist2(pos(props[i]),q)>.000004f){
    place(props[i],q,h+shelf[i].yaw);dirty=true;
   }
  }
  if(!live()){clearStock();last=-1;continue;}
  int good=0;
  for(int i=0;i<count;++i)
   if(stockItem(i)&&dist2(pos(props[i]),point(i,at,h))<.000025f)++good;
  if(last!=good){trace("%d/%d shelf objects in position",good,count);last=good;}
  if(!dirty&&good==count)scriptWait(300);
 }
}

BOOL WINAPI DllMain(HMODULE module,DWORD reason,LPVOID) {
 if(reason==DLL_PROCESS_ATTACH)scriptRegister(module,run);
 else if(reason==DLL_PROCESS_DETACH)scriptUnregister(module);
 return TRUE;
}
