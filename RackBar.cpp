// Offline Homestead compatibility plugin. ViceHook SDK 0.3.4 / game 1.0.2.1
#include "nativecaller.h"
#include <stdio.h>
#include <math.h>
#include <stdarg.h>
using V = Vector3;
using E = Entity;
using U = uint64_t;
using namespace vh;
static constexpr U barModel=0x55ef95680a502ab8ULL;
static constexpr U ajaxBar=0x9d984d14bf5badaeULL;
static constexpr U racks[]={0xa6356b90a4f9242bULL,0xe31261e606f57931ULL,0x35860b8c19fa9aebULL};
static void trace(const char* fmt,...) {
 char msg[512]="[RackBar] "; va_list a;va_start(a,fmt);vsnprintf(msg+10,500,fmt,a);va_end(a);logLine(msg);
}
static V pos(E e){return invoke<V>(0x6C660BB25792A0F9ULL,e,true);}
static U model(E e){return invoke<U>(0x6DEF2C9A2589560CULL,e);}
static E player(){return invoke<E>(0x6471F11FF69D8A77ULL);}
static bool exists(E e){return e.valid() && invoke<bool>(0xD1F0E9882BD42914ULL,e);}
static float heading(E e){return invoke<float>(0x91D0AAF83DCF226AULL,e);}
static int bindex(E e,int id){return invoke<int>(0x41A551CEC0BD72F7ULL,e,id);}
static float dist2(V a,V b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return x*x+y*y+z*z;}


#include <share.h>
#include <cwchar>
#include <cstdlib>
static V sum(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V dif(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V scale(V a,float v){return {a.x*v,a.y*v,a.z*v};}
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
static bool owned(E e){if(!exists(e))return false;U m=model(e);return m==barModel||m==ajaxBar;}
static void clearBar(E &e){
 if(owned(e)){E ref=e;invoke<void>(0x42E65B68B32C7387ULL,&ref);}
 e={};
}
static int kind(U m){for(int i=0;i<3;i++)if(racks[i]==m)return i;return -1;}
struct Saved{U key;V at;float angle;};
struct Seen{E obj;U key;};
static Saved saved[96];
static int nsaved=0,head=0;
static Seen recent[128];
static E lifting{};
static wchar_t logPath[1024],layoutPath[1024];
static void initPaths(){
 wchar_t base[900]={};GetModuleFileNameW(nullptr,base,890);
 auto last=wcsrchr(base,L'\\');if(last)*last=0;
 swprintf(logPath,1024,L"%ls\\mods\\Homestead\\homestead.log",base);
 wchar_t dir[900]={};
 DWORD n=GetEnvironmentVariableW(L"LARP_DATA_DIR",dir,880);
 if(!n||n>879)swprintf(dir,900,L"%ls\\data",base);
 swprintf(layoutPath,1024,L"%ls\\homestead-layout.tsv",dir);
}
static void readLayout(){
 static FILETIME prev{};
 WIN32_FILE_ATTRIBUTE_DATA a{};
 if(!GetFileAttributesExW(layoutPath,GetFileExInfoStandard,&a)){nsaved=0;prev={};return;}
 if(CompareFileTime(&prev,&a.ftLastWriteTime)==0)return;
 FILE *f=_wfsopen(layoutPath,L"rb",_SH_DENYNO);if(!f)return;
 char buf[1024];int n=0;Saved r{};
 while(fgets(buf,sizeof buf,f)&&n<96){
  if(sscanf(buf,"add %*s %*s %*s %*s %llx %f %f %f %f",&r.key,&r.at.x,&r.at.y,&r.at.z,&r.angle)==5&&kind(r.key)>=0&&isfinite(r.angle))saved[n++]=r;
 }
 fclose(f);nsaved=n;prev=a.ftLastWriteTime;trace("layout contains %d squat rack(s)",n);
}
// Homestead owns the gym interaction. Observe its per-process object and
// workout events without changing its files or sending any controls.
static void readEvents(){
 static long cursor=0;
 static bool current=false;
 WIN32_FILE_ATTRIBUTE_DATA st{};
 if(!GetFileAttributesExW(logPath,GetFileExInfoStandard,&st))return;
 if(st.nFileSizeLow==DWORD(cursor))return;
 if(st.nFileSizeLow<DWORD(cursor)){cursor=0; current=false;lifting={};}
 FILE* f=_wfsopen(logPath,L"rb",_SH_DENYNO);if(!f)return;
 fseek(f,cursor,SEEK_SET);
 char b[1536];
 while(fgets(b,sizeof b,f)){
  if(!strchr(b,'\n')&&feof(f))break;
  cursor=ftell(f); char *q;
  if((q=strstr(b,"loaded into process "))){
   current=strtoul(q+strlen("loaded into process "),nullptr,10)==GetCurrentProcessId();
   for(auto &a:recent)a={};lifting={};head=0;
  }
  if(!current)continue;
  E e{};U m=0;
  if((q=strstr(b,"making: an object of model "))&&sscanf(q,"making: an object of model %llx",&m)==1&&kind(m)>=0){
   q=strstr(q,", entity ");
   if(q&&sscanf(q,", entity %llx %llx",&e.a,&e.b)==2){
    recent[head++%128]={e,m};trace("Homestead made rack %llx / %llx",m,e.b);
   }
  }
  if((q=strstr(b,"workout runs on entity "))&&sscanf(q,"workout runs on entity %llx:%llx",&e.a,&e.b)==2)lifting=e;
  if(strstr(b,"workout ended"))lifting={};
 }
 fclose(f);
}

// Ajax Gym uses the same full cage as Homestead. Reference the paired
// J-cups and the 19 weights on its storage pins by in-game model key.
// Local transforms in metres and radians, relative to the cage.
struct Part {U model;V offset,angles;};
static constexpr Part kit[]={
 {0x5aafa3e2d45b23e4ULL,{0.00000f,0.36500f,1.63000f},{0.00000f,0.00000f,0.00000f}},
 {0x10d9b55602cf2c10ULL,{0.75319f,1.05917f,0.33259f},{-0.52360f,1.57080f,-3.14159f}},
 {0x10d9b55602cf2c10ULL,{0.83644f,1.05899f,0.33460f},{-1.57079f,-1.57079f,0.00000f}},
 {0x10d9b55602cf2c10ULL,{-0.75120f,1.06190f,0.33270f},{-1.57080f,-1.57080f,0.00000f}},
 {0x3a497ed7c72c7981ULL,{0.73587f,1.05766f,0.80880f},{-1.57079f,-1.57079f,0.00000f}},
 {0x3a497ed7c72c7981ULL,{-0.74520f,1.06071f,0.80768f},{-0.52360f,-1.57079f,0.00000f}},
 {0x93f4c71cb7334246ULL,{-0.67307f,1.06173f,0.33278f},{-1.57080f,-1.57080f,0.00000f}},
 {0x93f4c71cb7334246ULL,{0.81863f,1.05749f,0.80889f},{-0.52360f,-1.57080f,0.00000f}},
 {0x959e6d384e4c8b6eULL,{0.72702f,1.05780f,1.23833f},{-1.57079f,-1.57079f,0.00000f}},
 {0x959e6d384e4c8b6eULL,{-0.74978f,1.06084f,1.23664f},{-1.04720f,1.57080f,3.14159f}},
 {0x959e6d384e4c8b6eULL,{0.76095f,1.05773f,1.23836f},{-1.04720f,1.57080f,3.14159f}},
 {0x959e6d384e4c8b6eULL,{0.76902f,1.05616f,1.71850f},{-1.57079f,1.57079f,0.00000f}},
 {0x959e6d384e4c8b6eULL,{0.76072f,1.05617f,1.71849f},{1.57079f,-1.57079f,0.00000f}},
 {0x959e6d384e4c8b6eULL,{-0.68789f,1.06071f,1.23670f},{-1.57080f,-1.57080f,0.00000f}},
 {0x959e6d384e4c8b6eULL,{-0.71890f,1.06077f,1.23667f},{-1.57080f,-1.57080f,0.00000f}},
 {0x959e6d384e4c8b6eULL,{-0.79628f,1.05987f,1.71596f},{-1.57079f,-1.57079f,0.00000f}},
 {0xb9c6912ecf673172ULL,{0.72605f,1.05625f,1.71846f},{1.04720f,-1.57080f,0.00000f}},
 {0xb9c6912ecf673172ULL,{-0.69045f,1.06014f,1.71631f},{-1.04720f,1.57080f,3.14159f}},
 {0xb9c6912ecf673172ULL,{-0.74770f,1.06001f,1.71601f},{-1.04720f,-1.57080f,0.00000f}},
 {0xb9c6912ecf673172ULL,{-0.68881f,1.06059f,0.80774f},{-0.52360f,1.57080f,-3.14159f}},
};
static constexpr int countParts=int(sizeof(kit)/sizeof(*kit));

struct Slot{E rack,bar;U key; bool used; bool grip,offHooks; ULONGLONG next,gripTime,returned,retry; E parts[countParts];int pending;float yaw;};
static Slot slots[16];
static E detect(const Saved &r){
 for(int j=1;j<=128;j++){
  Seen &a=recent[(head-j+128)%128];
  if(a.key!=r.key)continue;
  if(!exists(a.obj)||model(a.obj)!=a.key){a={};continue;}
  if(dist2(r.at,pos(a.obj))<0.25f)return a.obj;
 }
 return {};
}
static V hookPos(E rack,int k){
 constexpr float offsets[]={.330f,.30f,.091f};
 constexpr float heights[]={1.335f,1.298f,1.240f};
 return relative(pos(rack),heading(rack),0,offsets[k],heights[k]);
}
static bool isPart(E e,int i){return exists(e)&&model(e)==kit[i].model;}
static void clearKit(Slot &s){
 for(int i=0;i<countParts;i++){
  E &e=s.parts[i];
  if(isPart(e,i)){E ref=e;invoke<void>(0x42E65B68B32C7387ULL,&ref);}
  e={};
 }
 s.retry=0;s.pending=countParts;
}
static V kitPoint(V base,float h,int i){
 V d=kit[i].offset;
 return relative(base,h,d.x,d.y,d.z);
}
static void putPart(E e,V p,float h,int i){
 V r=kit[i].angles;r.z+=h;
 invoke<void>(0x53E25C7ADC65CCAEULL,e,p,true,true,false,-1.f);
 invoke<void>(0x0121BBE16337CEB2ULL,e,r,2,false);
}
static void checkKit(Slot &s){
 if(s.key!=racks[0])return;
 if(!owned(s.bar)||!exists(s.rack)){clearKit(s);return;}
 V base=pos(s.rack);float h=heading(s.rack);
 bool moved=fabsf(remainderf(h-s.yaw,6.2831853f))>.001f;
 s.yaw=h;s.pending=countParts;
 for(int i=0;i<countParts;i++){
  E &e=s.parts[i];
  if(!isPart(e,i)){if(i<s.pending)s.pending=i;continue;}
  V p=kitPoint(base,h,i);
  if(moved||dist2(p,pos(e))>.000004f)putPart(e,p,h,i);
 }
}
// spawnObject yields the game thread for streaming. Stage one missing
// accessory at a time and give workout movement priority over decoration.
static void fillKit(){
 if(lifting.valid())return;
 for(auto &s:slots){
  if(!s.used||s.key!=racks[0]||s.retry>GetTickCount64()||s.pending>=countParts)continue;
  if(!exists(s.rack)||!owned(s.bar))continue;
  for(;s.pending<countParts;){
   int i=s.pending++;
   if(isPart(s.parts[i],i))continue;
   float h=heading(s.rack);V p=kitPoint(pos(s.rack),h,i);
   E e{};
   if(!spawnObject(kit[i].model,p,&e)||!isPart(e,i)){
    trace("Ajax part %d unavailable, will retry",i);s.retry=GetTickCount64()+5000;return;
   }
   s.parts[i]=e;park(e);
   if(!exists(s.rack)||!owned(s.bar)){clearKit(s);return;}
   putPart(e,p,h,i);
   if(!i||s.pending==countParts){
    V q=pos(e);trace("Ajax part %d/%d model %llx at %.3f %.3f %.3f",i+1,countParts,model(e),q.x,q.y,q.z);
   }
   return;
  }
 }
}
static void refresh(V playerPos){
 for(auto& s:slots)s.used=false;
 for(int i=0;i<nsaved;i++){
  auto &r=saved[i];if(dist2(playerPos,r.at)>55.f*55.f)continue;
  E rack=detect(r);
  if(!rack.valid())continue;
  Slot *slot=nullptr;
  for(auto &s:slots)if(s.rack==rack){slot=&s;break;}
  if(!slot)for(auto &s:slots)if(!s.rack.valid()){slot=&s;s.rack=rack;s.key=r.key;break;}
  if(!slot)continue;
  auto& s=*slot;s.used=true;
  if(!owned(s.bar)&&s.bar.valid()){clearKit(s);s.bar={};s.grip=s.offHooks=false;s.returned=0;}
  if(owned(s.bar)){
   if(!s.grip){
    V p=hookPos(rack,kind(s.key));
    float yaw=heading(rack);
    if(dist2(pos(s.bar),p)>.000016f||fabsf(sinf(heading(s.bar)-yaw))>.002f)place(s.bar,p,yaw);
   }
  }else if(GetTickCount64()>=s.next){
   s.next=GetTickCount64()+15000;
   V p=hookPos(rack,kind(r.key)); E b{};
   trace("rack %llx found, placing bar %.3f %.3f %.3f",rack.b,p.x,p.y,p.z);
   if(!spawnObject(s.key==racks[0]?ajaxBar:barModel,p,&b)||!exists(b)){trace("bar spawn unavailable, will retry");continue;}
   trace("spawned bar %llx model %llx",b.b,model(b));
   if(!owned(b))continue;
   s.bar=b;park(b);
   if(!exists(rack)){clearBar(s.bar);continue;}
   place(b,p,heading(rack));
   V actual=pos(b);trace("verified position %.3f %.3f %.3f heading %.3f",actual.x,actual.y,actual.z,heading(b));
  }
  checkKit(s);
 }
 for(auto &s:slots)if(s.rack.valid()&&!s.used){clearKit(s);clearBar(s.bar);s={};}
}

// A wrist moves in an arc while the grip stays on the same shaft. The
// palm normal is mirrored across the skeleton. Measure in bone space.
static bool gripPose(E ped,E rack,V &center,float &yaw,float &tilt,bool held,bool ajax){
 // The Ajax shaft sits 12 mm closer and 9 mm higher in the palms.
 const float normal=ajax?.034f:.047f;
 if(bindex(ped,34606)<0||bindex(ped,22798)<0)return false;
 constexpr U boneCoords=0xBF1794B1E83F8039ull;
 V a=invoke<V>(boneCoords,ped,34606,V{.082f,.010f,normal});
 V b=invoke<V>(boneCoords,ped,22798,V{.082f,.010f,-normal});
 V span=dif(b,a),p=pos(ped);
 float width=hypotf(span.x,span.y);
 V mid=scale(sum(a,b),.5f);
 if(!(width>(held?.64f:.69f)&&width<1.42f&&fabsf(span.z)<(held?.32f:.04f)
    &&mid.z-p.z>(held?-.36f:.24f)&&mid.z-p.z<.98f&&dist2(mid,pos(rack))<5.8f))return false;
 yaw=atan2f(span.y,span.x);
 float angle=remainderf(yaw-heading(rack),6.2831853f);
 if(!(fabsf(angle)<(held?.52f:.10f)))return false;
 tilt=-atan2f(span.z,width);
 center=mid;
 return true;
}
static V originFor(V center,float yaw,float tilt,float pivot){
 // Convert shaft center to the appropriate bar model origin.
 return relative(center,yaw,-pivot*sinf(tilt),0,-pivot*cosf(tilt));
}
static void animate(E ped){
 for(auto &s:slots){
  if(!s.bar.valid()||(!s.grip&&lifting!=s.rack))continue;
  if(!owned(s.bar)||!exists(s.rack))continue;
  auto now=GetTickCount64();
  V center;float yaw,tilt;
  int k=kind(s.key);
  float pivot=k==0?.23025f:.2245f;
  V rest=hookPos(s.rack,k);float h=heading(s.rack);
  if(lifting==s.rack&&exists(ped)&&gripPose(ped,s.rack,center,yaw,tilt,s.grip,k==0)){
   // The full cage uses the same grip line throughout setup. The hands
   // slide sideways independently as the lifter ducks under the bar.
   if(k==0){
    V delta=dif(center,rest);
    float rise=delta.z-pivot,back=delta.x*sinf(h)-delta.y*cosf(h);
    if(!s.grip&&(fabsf(rise)>.025f||fabsf(back)>.032f))continue;
    if(!s.offHooks&&!s.returned){
     if(rise>.030f||(back>.042f&&rise>.005f)){
      s.offHooks=true;trace("lifted clear %llx",s.bar.b);
     }
    }else if(s.offHooks&&fabsf(back)<.040f&&fabsf(rise)<.026f){
     s.offHooks=false;s.returned=now;trace("on hooks %llx",s.bar.b);
    }
    if(!s.offHooks){
     // Blend only during the short handoff, never filter the squat.
     float w;
     if(s.returned){
      // Let the shaft settle before either hand opens.
      w=1.f-float(now-s.returned)/650.f;
      if(rise<-.045f)w=0;
     }else{
      float travel=hypotf(rise,back);
      // At the start of pickup the bar can roll toward the lip
      // before it starts climbing. Keep it on the shelf until then.
      w=fminf((travel-.006f)/.017f,fmaxf((rise-.001f)/.005f,(back-.011f)/.015f));
      if(back>.011f&&rise<0)center.z=rest.z+pivot;
     }
     w=fminf(1.f,fmaxf(0.f,w));
     w=w*w*(3.f-2.f*w);
     V home=rest;home.z+=pivot;
     center=sum(home,scale(dif(center,home),w));
     yaw=h+w*remainderf(yaw-h,6.2831853f);tilt*=w;
    }
   }
   if(!s.grip)trace("picked up %llx",s.bar.b);
   s.grip=true;s.gripTime=now;
   place(s.bar,originFor(center,yaw,tilt,pivot),yaw,tilt);
  }else if(s.grip&&(lifting!=s.rack||now-s.gripTime>95)){
   trace("re-racked %llx",s.bar.b);
   place(s.bar,rest,h);s.grip=s.offHooks=false;s.returned=0;
  }
 }
}

static void run(){
 initPaths();
 trace("1.2 ready - Ajax Gym - Homestead squat racks");
 ULONGLONG scan=0,events=0;
 bool nearby=false;
 for(;;){
  scriptWait(nearby?0:300);
  E ped=player();
  if(!exists(ped)){nearby=false;continue;}
  auto now=GetTickCount64();
  if(now>=events||now>=scan){
   readEvents();events=now+(nearby?30:350);
  }
  if(now>=scan){
   scan=now+500;readLayout();V p=pos(ped);refresh(p);
   nearby=false;
   for(auto &s:slots){
    if(s.bar.valid()&&exists(s.rack)&&(dist2(pos(s.rack),p)<16.f||(s.key==racks[0]&&s.pending<countParts))){nearby=true;break;}
   }
  }
  animate(ped);fillKit();
 }
}


BOOL WINAPI DllMain(HMODULE module,DWORD reason,LPVOID) {
 if(reason==DLL_PROCESS_ATTACH)scriptRegister(module,run);
 else if(reason==DLL_PROCESS_DETACH)scriptUnregister(module);
 return TRUE;
}
