// src/under.h against a pretended DIMManager.exe, the shared memory of the calls, and an HMI that calls and reads its answers.
// The display takes a call by the table as it is at that moment, so whatever would flicker is seen here.
#include <ihu/ihu.h>
#include "../src/status.h"
#include "../src/programs.h"
#include "../src/boot.h"
#include "../src/quiet.h"
#include "../src/title.h"
#include "../src/tiles.h"
#include "../src/cluster.h"
#include "../src/fault.h"
#include "../src/under.h"
static unsigned clock_=1000; static DWORD error_; static std::function<void()> meanwhile; static void serve(),signal_();
DWORD GetTickCount() { return clock_; } void Sleep(DWORD ms) { clock_+=ms; serve(); signal_(); if(meanwhile) meanwhile(); } DWORD GetLastError() { return error_; } void SetLastError(DWORD e) { error_=e; }
static std::string said; static std::wstring words(const wchar_t *f,va_list v) { std::wstring s(f); for(size_t i;(i=s.find(L"%s"))!=s.npos;) s.replace(i,2,L"%ls"); wchar_t b[400]; vswprintf(b,400,s.c_str(),v); return b; }
void ihu_log(const wchar_t *f,...) { va_list v; va_start(v,f); for(wchar_t c:words(f,v)) said+=(char)c; va_end(v); said+='\n'; }
int wsprintfW(wchar_t *o,const wchar_t *f,...) { va_list v; va_start(v,f); const auto s=words(f,v); va_end(v); wcscpy(o,s.c_str()); return (int)s.size(); }
static std::vector<std::wstring> files; static unsigned long filed;
static bool marked; static unsigned markedAt;           // the file of the HUD test
static unsigned date_=0x60f0631f; static int heads; DWORD GetModuleFileNameW(HANDLE h,wchar_t *o,DWORD) { assert(h==(HANDLE)61); wcscpy(o,L"DIM.exe"); return 7; }   // the program's own file
HANDLE CreateFileW(const wchar_t *n,DWORD a,DWORD,void*,DWORD,DWORD,HANDLE) { if(!wcscmp(n,L"DIM.exe")) { assert(a==GENERIC_READ); ++heads; return (HANDLE)10; } const bool mark=wcsstr(n,L"hud-lit")!=0; if(!(a&GENERIC_WRITE)) return mark && marked ? (HANDLE)9 : INVALID_HANDLE_VALUE; if(mark) { marked=true; markedAt=GetTickCount(); } else files.push_back(n); return (HANDLE)8; } BOOL ReadFile(HANDLE h,void *to,DWORD n,DWORD *g,void*) { if(h==(HANDLE)10) { auto w=(unsigned*)to; memset(to,0,*g=n); w[0]=0x905a4d; w[15]=0x100; w[64]=0x4550; w[66]=date_; return 1; } if(h!=(HANDLE)9) return 0; memcpy(to,&markedAt,*g=4); return 1; } BOOL WriteFile(HANDLE,const void*,DWORD n,DWORD *g,void*) { filed=*g=n; return 1; }
BOOL FlushFileBuffers(HANDLE) { return 1; } DWORD GetFileSize(HANDLE,DWORD*) { return 0; } BOOL DeleteFileW(const wchar_t *n) { if(wcsstr(n,L"hud-lit")) marked=false; return 1; } HANDLE CreateThread(void*,DWORD,DWORD(*)(void*),void*,DWORD,DWORD*) { return 0; } BOOL CloseHandle(HANDLE) { return 1; }
// ---- the memory of the program
static std::map<unsigned,unsigned> mem; static int writes; static bool may=true;
static BOOL rd(HANDLE,const void *a,void *to,DWORD n,DWORD *g) { for(unsigned i=0;i<n/4;i++) { auto m=mem.find((unsigned)(size_t)a+i*4); if(m==mem.end()) return 0; ((unsigned*)to)[i]=m->second; } *g=n; return 1; }
static BOOL wr(HANDLE,void *a,const void *p,DWORD n,DWORD *g) { const unsigned at=(unsigned)(size_t)a; assert(n==4 && (at==0xbe878+16 || at==0xbe878+80)); if(!may) return 0; ++writes; mem[at]=*(const unsigned*)p; *g=4; return 1; }
enum : unsigned { Push=0x427489a8, Empty=Push-0x300 };
static unsigned &slot(unsigned i) { return mem[0xbe878+i*4]; }
// Any words with the sum wanted: the last one is worked out (the step can be undone, the factor being odd)
static void code(unsigned from,unsigned to,unsigned want) {
    unsigned s=0x811c9dc5,inverse=1; for(int i=0;i<5;i++) inverse*=2-0x01000193u*inverse;
    for(unsigned a=from;a<to-4;a+=4) { mem[a]=a*7; s=(s^mem[a])*0x01000193u; }
    mem[to-4]=want*inverse^s;
}
static void program_(int build=0) {
    mem.clear(); for(unsigned i=0;i<20;i++) slot(i)=under::table[i]; slot(20)=slot(21)=0; mem[0xbd670]=Push;
    for(unsigned i=0;i<7;i++) mem[Empty+i*4]=under::emptying[i];
    if(!build) { code(0x17764,0x178a4,0xde8c749f); code(0x34ee4,0x350c4,0x063a2cf1); } else { for(auto &d:under::drawing) code(d.at,d.end,d.sum); code(0x34ee4,0x34f44,1); code(0x17764,0x178a4,0x7e767cf3); code(0x34f44,0x35210,0x524321a0); }
}
// All of its code, with the CRC-32 that the first build has: the last word makes it so
static void all_() {
    unsigned crc=~0u,last=~0x6b0dacabu; for(unsigned a=0x11000;a<0x93d6c;a+=4) { crc^=mem[a]; for(int k=0;k<32;k++) crc=crc>>1^(crc&1 ? 0xedb88320u : 0); }
    for(int k=0;k<32;k++) last=last>>31 ? (last^0xedb88320u)<<1|1 : last<<1;
    mem[0x93d6c]=crc^last;
}
static HANDLE snap(DWORD,DWORD) { return (HANDLE)5; } static BOOL done_(HANDLE) { return 1; } static bool runs=true;
static BOOL first_(HANDLE,void *p) { auto &e=*(programs::Process*)p; e.id=77; wcscpy((wchar_t*)e.exe,runs ? L"DIMManager.exe" : L"other.exe"); return 1; } static BOOL next_(HANDLE,void*) { return 0; }
static HANDLE open_(DWORD,BOOL,DWORD id) { assert(id==77); return (HANDLE)61; }
// ---- the shared memories, behind their size
static unsigned list[0x2000],calls[1+4+0x4100],*q=calls+1; static bool locked,rung,waits; static int shows; static std::vector<std::string> display;
static HANDLE f_create(HANDLE,void*,DWORD,DWORD,DWORD,const wchar_t *n) { error_=183; if(!wcscmp(n,L"UI_FUNCDB_SHAREDINFO_MEMORY")) return (HANDLE)1; assert(!wcscmp(n,L"UI_FUNCDB_QUEUE_FUNCTION_14")); return (HANDLE)2; }
static void *f_map(HANDLE h,DWORD,DWORD,DWORD,DWORD) { return h==(HANDLE)1 ? list : calls; }
static unsigned char art[200000]; static int artSize; static void *a_make(void *p) { return p; } static unsigned char *a_open(void*,const wchar_t *n) { assert(!wcscmp(n,L"DiPOAppSharedMemoryKey")); return artSize ? art : 0; } static int a_size(const void*) { return artSize; } static int a_begin(void*,unsigned) { return 1; } static void a_end(void*) {}
void *GetProcAddressW(HANDLE,const wchar_t *n) { if(wcsstr(n,L"UI_ProcSharedSyncMemory")) return *n==L'?' && n[1]==L'?' ? (void*)a_make : wcsstr(n,L"?Open") ? (void*)a_open : wcsstr(n,L"?GetSize") ? (void*)a_size : wcsstr(n,L"Start") ? (void*)a_begin : (void*)a_end; return !wcscmp(n,L"CreateFileMappingW") ? (void*)f_create : !wcscmp(n,L"MapViewOfFile") ? (void*)f_map : 0; } HANDLE LoadLibraryW(const wchar_t*) { return (HANDLE)1; }
static void *f_make(void *p) { return p; } static std::vector<std::wstring> bells; static int f_open(void*,const wchar_t *n) { return !wcscmp(n,L"UI_FUNCDB_QUEUE_SYNC_FUNCTION_14"); } static int f_bell(void*,const wchar_t *n,int) { bells.push_back(n); return 1; }
static int f_lock(const void*,unsigned) { assert(!locked); locked=true; return 1; } static void f_unlock(const void*) { locked=false; serve(); } static void f_ring(const void *b) { if(b==tiles::bell) return; assert(locked); if(b==under::bell[0]) waits=false; if(q[3]==1) rung=true; }
// The place on the display, as TbTArea reads it: kinds, alignment and texts of its lines
static std::string shown; static bool deaf; static unsigned hudStatus=5; static int thrown; static std::map<unsigned,std::pair<unsigned,unsigned>> signs; static unsigned signalAt; static bool mute,slow; static int asks_; static std::map<unsigned,std::string> lines;    // by their kind: they stand until a call takes them away
static bool live_; static std::vector<unsigned> drew;      // the phone's turns: the words of the last request to draw
static std::string text(const unsigned *w) { std::string s; for(unsigned i=0;i<w[0];i++) s+=(char)(w[1+i/2]>>(i%2*16)); return s; }
// The car's signs: which way, and when it is drawn. Then a word passes by. One that is not drawn is not shown, and all stays as it is
static void signal_() { if(signalAt && clock_>=signalAt && !locked && !q[3]) { signalAt=0; if(!mute) { q[1]=q[2]=0; q[4]=0x8000; } } }
static void area() {
    const unsigned *w=q+5; assert(w[0]==1 && w[4]==1); const unsigned many=w[3]; unsigned at=101; std::string s=many==4 ? "" : "way:";
    for(unsigned i=0;i<16;i++) { if(i<many && (w[5+16+i] || w[at])) s+=text(w+at)+"/"+std::to_string(w[5+32+i])+(w[5+16+i]!=1 ? "*" : "")+" "; at+=1+(w[at]*2+3)/4; }
    if(w[at+1]==1) {
        assert(w[at+2]==~0u && w[at+3]==0 && w[at+4]==1 && many==10 && w[1]==1); const bool up=hudStatus==5; const unsigned kinds[]={1,1,1,0x21,0x26,0x27,0,1,up ? 0x2au : 0,up ? 0x2cu : 0}; assert((w[5+80+7]!=0)==up); for(unsigned i=0;i<16;i++) assert(w[5+16+i]==(i<10 ? kinds[i] : 0));
        ++asks_; auto a=signs.find(w[at]); if(a!=signs.end() && clock_>=a->second.second) { s="turn "+std::to_string(a->second.first)+": "; for(unsigned i=0,k=101;i<16;i++) { if(w[k]) s+=text(w+k)+"/"; k+=1+(w[k]*2+3)/4; } } else { q[1]=0; q[2]=0; return; }
    }
    if(w[2]!=w[1]) lines.erase(w[2]); lines[w[1]]=s; shown=""; for(auto &l:lines) shown+=l.second; display.push_back(shown); ++shows;
    const unsigned head[3]={w[1],w[2],w[3]}; std::vector<unsigned> rest(w+5,w+at+5);           // the answer
    memcpy(q+4,head,12); memcpy(q+7,rest.data(),rest.size()*4); q[1]=(3+(unsigned)rest.size())*4; q[2]=0;
}
static void serve() {
    if(locked || !rung || q[3]!=1 || deaf) return;
    rung=false; assert(q[2]==0); const unsigned id=q[4]; assert(id>>16==0xe);
    waits=true; const unsigned to=slot(id&0xffff);
    if(to==0x17d14) {                                     // word for word as it was tried in cars, but for the number
        // Without a HUD the same but for its picture and that of its lanes
        if(hudStatus!=5) { assert(q[5+1]==2 && !q[5+4] && !q[5+52] && q[5+84]==1 && !q[5+86]); q[5+1]=3; q[5+4]=10; q[5+52]=1; q[5+84]=2; q[5+86]=12; }
        unsigned s=0x811c9dc5; for(unsigned i=5;i<4+q[1]/4;i++) s=(s^q[i])*0x01000193u;
        const unsigned n=q[5+67],d=q[5+75]; assert(q[1]==363*4 && n>=1 && n<=3 && marked);
        if(live_) drew.assign(q+5,q+5+362); else assert(s==(n==1 ? 0x7b259b5 : n==2 ? 0xc5809a5e : 0x996d0e1d));      // a turn of the phone's route is looked at below
        if(!slow) signs[n]={d,clock_+600}; signalAt=clock_+600; memmove(q+4,q+6,361*4); q[1]=361*4; q[2]=0; q[3]=4; return;
    }
    if(to==0x170b8) { assert(q[1]==8); for(auto i=signs.begin();i!=signs.end();) i=i->first<=q[5] ? signs.erase(i) : ++i; q[1]=q[2]=0; q[3]=4; return; } if(to==0x17090) { assert(q[1]==4); ++thrown; signs.clear(); q[1]=q[2]=0; q[3]=4; return; } if(to==0x16964) { assert(q[1]==4); q[4]=hudStatus; q[1]=4; q[2]=0; q[3]=4; return; } if(to==0x17764) area(); else { assert(to==Empty); q[1]=q[2]=0; }
    q[3]=4;
}
// ---- the HMI: it puts its call and reads the answer as it always does
static std::vector<unsigned> message(unsigned what,const std::vector<std::string> &t) {
    std::vector<unsigned> w={1,what,0,(unsigned)t.size(),1}; unsigned a[6][16]={};
    for(unsigned i=0;i<t.size();i++) { a[0][i]=i+1; a[1][i]=t[i]=="" ? 0 : t[i]=="#" ? 0x25 : 1; a[2][i]=3+i; a[3][i]=1; a[5][i]=(unsigned)t[i].size(); }
    for(auto &r:a) w.insert(w.end(),r,r+16);
    for(unsigned i=0;i<16;i++) { const std::string s=i<t.size() ? t[i] : ""; w.push_back((unsigned)s.size()); for(unsigned k=0;k<s.size();k+=2) w.push_back((unsigned)s[k]|(k+1<s.size() ? (unsigned)s[k+1]<<16 : 0)); }
    w.insert(w.end(),{7,8,9,10,1}); return w;
}
static void hmi(unsigned what,const std::vector<std::string> &t) {
    static unsigned before; auto w=message(what,t); w[2]=before; before=what; assert(!locked); q[1]=q[2]=0; q[4]=0xe0004; memcpy(q+5,w.data(),w.size()*4); q[1]=(unsigned)(w.size()+1)*4;
    assert(q[3]==0); q[3]=1; locked=true; rung=true; locked=false; serve(); assert(q[3]==4); q[3]=0; waits=false;
    // Three numbers, six times 16, 16 texts, five more, from wherever it stands
    unsigned at=4+3+96; for(int i=0;i<16;i++) { assert(q[at]<200); at+=1+(q[at]*2+3)/4; } at+=5; q[2]=(at-4)*4; assert(at-4==w.size()-2);
}
static bool want; static bool on=true; static unsigned events[0x4000]; static int guided; static bool asked() {
    bool b=false; for(unsigned at=0;at<events[1];) { const unsigned *e=events+4+at/4; const unsigned k=1+(e[0]*2+3)/4,n=k+1+(e[k]*2+3)/4; const std::string t=text(e)+" "+text(e+k); assert(!e[n] && !e[n+1]); at+=(n+2)*4; if(t=="Guide ICDTbTInfoUpdated") ++guided; else { assert(t=="DimManager ReLoadingDimDisplay"); b=true; } }
    events[1]=0; return b;
}
static void go(int n) { for(;n>0;n--) { under::step(want,on); Sleep(40); assert(!locked && !q[3] && !waits); } }
static void play(const wchar_t *t,const wchar_t *a) { if(!++title::count) title::count=2; auto &s=title::song[title::count&1]; wcscpy(s.title,t); wcscpy(s.artist,a); s.picture=false; title::told_=title::count; }
static bool own() { return slot(4)==0x17764 && !slot(20); }
static std::string tail() { return shown.size()>64 ? shown.substr(64) : "short: "+shown; }
int main() {
    quiet::readOf=rd; quiet::writeOf=wr; quiet::openOf=open_; quiet::snapshot=snap; quiet::done=done_; *(void**)&quiet::first=(void*)first_; *(void**)&quiet::next=(void*)next_;
    tiles::mutexMake=tiles::signalMake=f_make; tiles::mutexOpen=f_open; tiles::signalOpen=f_bell; tiles::lock=f_lock; tiles::unlock=f_unlock; tiles::ring=f_ring; tiles::queue=events; events[0]=tiles::Room;
    program_(); calls[1]=0x10400; list[1+0x20]=20; list[1+0x2888/4+14]=77;
    { const wchar_t *n=L"own bell"; auto *o=(WORD*)((char*)(list+1)+0x1488+14*0x80); for(int i=0;i<=8;i++) o[i]=(WORD)n[i]; }
    // Off: nothing is even looked at. On, but no street yet: nothing is written
    on=false; go(20); assert(!under::program); on=true; want=true; play(L"Song",L"Band"); go(200); assert(under::program && !shows && !writes && bells.size()==2 && bells[0]==L"UI_FUNCDB_SERVER_FUNCWAIT_14" && bells[1]==L"own bell");
    // The HMI writes nothing, as in a parked car: the song comes nevertheless, and stays. At the end the place is empty
    go(60); assert(shown=="way:Song/2 Band/2 " && shows==1 && !own()); go(2400); assert(shows==1 && shown=="way:Song/2 Band/2 ");
    assert(!asked()); want=false; go(4); assert(own() && shown=="/1 /1 " && asked()); { const int n=shows; guided=thrown=0; for(int i=0;i<200;i++) { go(1); assert(!asked()); assert(!guided || thrown==1); } assert(shows==n && thrown==1 && guided==(int)under::Asks); }      // it is told to look again, but writes nothing: some times, then no more
    // The HMI writes all anew when asked: from then on what it wrote is given back, and it need not be asked
    want=true; go(300); assert(shown=="way:Song/2 Band/2 "); want=false; go(4); assert(asked()); go(12); asked(); hmi(0,{"Position","Own","#",""}); assert(shown=="Position/3 Own/4 #/5* "); guided=0; for(int i=0;i<100;i++) { go(1); assert(!asked()); } assert(!guided); want=true; go(5); assert(shown=="way:Song/2 Band/2 "); want=false; go(5); assert(shown=="Position/3 Own/4 #/5* " && !asked()); shows=writes=0;
    // The street, then the song in its place, in the middle, and the road sign is gone
    hmi(0,{"Position","Long Street","#",""}); assert(shown=="Position/3 Long Street/4 #/5* "); want=true; go(5); assert(shown=="way:Song/2 Band/2 " && !own());
    // Streets come and go: not one of them is seen, and nothing is written again
    { const int n=shows; for(int i=0;i<30;i++) { hmi(0,{"Position",std::string((size_t)i,'x')+"y","#",""}); go(i%3); } assert(shows==n); go(10); assert(shows==n && shown=="way:Song/2 Band/2 "); }
    // The next songs, one without an artist, a long one
    play(L"Second",L""); go(5); assert(shown=="way:Second/2 /2 "); { std::wstring l(63,L'z'); play(l.c_str(),L"Odd"); go(5); assert(shown=="way:"+std::string(60,'z')+"/2 Odd/2 "); } want=true; go(3); assert(tail()=="/2 Odd/2 ");
    // Its picture: a JPEG goes into a file, two by turns; anything else gives an empty one
    want=true; cluster::home=L"\\x\\"; art[0]=0xff; art[1]=0xd8; art[2]=0xff; artSize=50000; auto pic=[&](const wchar_t *t){ play(t,L"P"); title::song[title::count&1].picture=true; go(5); };
    pic(L"One"); assert(files.size()==1 && filed>100 && filed<thumb::Room && files[0]==L"\\x\\data\\cover-1" && shown=="way:One/2 P/2 \\x\\data\\cover-1/2* "); art[9]=1; pic(L"Two"); assert(files.size()==2 && shown=="way:Two/2 P/2 \\x\\data\\cover-0/2* "); go(400); assert(files.size()==2);
    { const int n=shows; title::pictures=title::pictures+1; go(20); assert(shows==n && files.size()==2); art[9]=2; title::pictures=title::pictures+1; go(20); assert(shows==n+1 && files.size()==3 && shown=="way:Two/2 P/2 \\x\\data\\cover-1/2* "); }      // the same again; then the right one
    // None, or one that is too large: an empty one of the same size, so that the place does not change
    artSize=0; pic(L"Four"); assert(files.size()==4 && shown=="way:Four/2 P/2 \\x\\data\\cover-0/2* "); play(L"Zz",L"Odd"); go(5); assert(files.size()==4 && shown=="way:Zz/2 Odd/2 \\x\\data\\cover-0/2* "); artSize=0x80000; pic(L"Six"); assert(files.size()==4); artSize=0; cluster::home=0;
    { std::wstring l(63,L'z'); play(l.c_str(),L"Odd"); } want=true; go(5); go(400);
    // Another message of the HMI's: how it trims is taken over, and its texts stay out of the report
    { auto w=message(9,{"Secret","Album","Cover"}); w.resize(w.size()-5); for(int i=0;i<3;i++) w[5+48+i]=2; q[1]=q[2]=0; q[4]=99; memcpy(q+5,w.data(),w.size()*4); q[1]=q[2]=(unsigned)(w.size()+1)*4; q[3]=0; go(4); assert(under::trim==2 && said.find("another message, 3 lines; kinds 1 1 1 0 0, aligned 3 4 5 0 0, trimmed 2 2")!=said.npos); }
    // Directions: at once, all of them, and the way is the HMI's own; then the street again, and the song
    hmi(1,{"300 m","Left","#","a","b","c","d","e","f","g"}); go(2); assert(own() && !shown.find("way:300 m/3 Left/4 #/5* a/6")); hmi(1,{"200 m","Left","#","a","b","c","d","e","f","g"}); assert(!shown.find("way:200 m")); go(20); assert(own() && !shown.find("way:200 m"));
    hmi(0,{"Position","Home","#",""}); go(4); assert(!own() && tail()=="/2 Odd/2 ");
    // Something not known: given back as it came
    { std::vector<std::string> many(16,"q"); auto w=message(1,many); w[3]=16; q[1]=q[2]=0; q[4]=0xe0004; memcpy(q+5,w.data(),w.size()*4); q[1]=4; q[3]=1; rung=true; serve(); q[3]=0; waits=false; go(40); assert(own() && !shown.find("way:q/3 q/4")); }
    hmi(0,{"Position","Home","#",""}); go(4); assert(!own());
    // The end of the song: the street that came last is there again, also one that came at the last moment
    hmi(0,{"Position","Last","#",""}); want=false; go(3); assert(own() && shown=="Position/3 Last/4 #/5* "); { const int n=shows; go(50); assert(shows==n); }
    want=true; go(3); assert(!own()); { bool once=true; under::step(true,on); hmi(0,{"Position","A","#",""}); go(1); want=false; meanwhile=[&]{ if(once && own() && !q[3] && q[1]==q[2]) once=false; }; go(4); meanwhile=0; assert(own() && shown=="Position/3 A/4 #/5* "); }
    // Lost between listening and putting back
    want=true; go(3); assert(!own()); hmi(0,{"Position","B","#",""}); assert(under::restore() && own()); go(4); want=false; go(4); assert(own() && shown=="Position/3 B/4 #/5* ");
    // The HMI is just putting a call: nobody touches it
    want=true; { const int n=shows; q[4]=0x90001; q[1]=20; q[2]=0; go(5); assert(shows==n && q[4]==0x90001 && q[1]==20); q[2]=20; go(3); assert(tail()=="/2 Odd/2 "); }
    // The display does not answer: the call is taken back, in the end all is as it was, for good
    deaf=true; play(L"Third",L"T"); go(80); assert(own() && under::tired && !q[3]); deaf=false; go(80); assert(own()); under::tired=false; under::drop();
    // Turned aside by a run that was killed: put back; a crash does it itself, a mere C++ one does not
    slot(20)=0x17764; slot(4)=Empty; under::repair(); assert(own() && !under::program); lines[1]="way:old "; asked(); want=false; on=false; go(100); assert(own() && !under::program && shown.find("old")==shown.npos && asked()); on=true; want=true; go(3);
    go(80); hmi(0,{"Position","C","#",""}); go(5); assert(!own() && shown=="way:Third/2 T/2 "); { unsigned c=0xe06d7363; void *r=&c,*p[2]={&r,0}; void *x[2]={&c,0}; under::onCrash(x); assert(!own()); c=0xc0000005; under::onCrash(x); assert(own()); } go(5);
    // The program has begun anew
    hmi(0,{"Position","D","#",""}); go(5); assert(!own()); program_(); lines.clear(); go(1); assert(!under::program && own()); go(100); assert(under::program && own()); hmi(0,{"Position","E","#",""}); go(5); assert(!own());
    on=false; want=false; go(5); assert(own() && !under::program && shown=="Position/3 E/4 #/5* ");
    // The test of the HUD. The first build only with the right code and date: else nothing is sent, and the song is as before
    static volatile unsigned tap; under::hud=&tap; cluster::home=L"\\x\\"; on=false; want=false; lines.clear(); go(100); assert(!under::program);
    for(int k=0;k<3;k++) { const int n=shows,h=heads; if(k) all_(); if(k==1) mem[0x50000]^=1; if(k==2) date_^=1; tap=clock_|1; go(200); if(k==1) mem[0x50000]^=1; date_=0x60f0631f; assert(!tap && shows==n && own() && !marked && signs.empty() && said.find("its way of drawing arrows is not known")!=said.npos && under::summed==(k>0) && !under::right);
        tap=clock_|1; go(200); assert(!tap && heads==h+(k ? 1 : 2)); under::summed=false; go(100); }      // what was read once is not read again
    { const std::string was=said; const int h=heads; for(int k=0;k<2;k++) { tap=clock_|1; for(int i=0;i<600 && shown.find("turn 0: HUD test 1 of 3/300 m/TEST Road/300 m TEST Road/");i++) go(1); assert(marked && under::right && heads==h+1); tap=0; go(100); assert(own() && !marked && signs.empty()); } assert(said.find("date 60f0631f, code 6b0dacab: 1")!=said.npos); said=was; }
    asked(); program_(1); lines.clear(); go(100);
    { auto turn=[](int n){ const char *const way[]={"0","2","6"}; return std::string("turn ")+way[n-1]+": HUD test "+std::to_string(n)+" of 3/300 m/TEST Road/300 m TEST Road/"; };
      auto until=[&](const std::string &s,unsigned most){ const unsigned t=clock_; while(shown!=s) { go(1); assert(clock_-t<most); } }; auto none=[&]{ return shown.find("TEST")==shown.npos && !marked && !under::lit && signs.empty(); };
      auto begin=[&]{ clock_+=5000; tap=clock_|1; until(turn(1),16000); assert(marked && !own()); };
      auto count=[&](const char *t){ int n=0; for(size_t i=0;(i=said.find(t,i))!=said.npos;i++) ++n; return n; };
      // The whole of it, with the song wanted meanwhile. Each sign is asked for three times, stands for 10 s, and is gone for 3 s and as long as it takes to draw the next
      asks_=0; begin(); play(L"Meanwhile",L"M"); on=want=true; for(int n=1;n<=3;n++) {
        unsigned t=clock_; if(n<3) { until("/1 /1 ",10500); assert(clock_-t>9500); t=clock_; until(turn(n+1),4500); assert(clock_-t>3500 && marked && tap); } else { on=want=false; while(tap) { go(1); assert(clock_-t<10500); } assert(clock_-t>9500); } }
      go(5); assert(own() && none() && shown=="/1 /1 " && asks_==9 && asked() && count("the status is 5")==1 && count("ms the car says that it is drawn")==3 && count("to be shown, taken")==9 && count(": cleared")==2 && count("HUD test: done")==1); go(100); assert(!under::program);
      // The word that it is drawn does not come: it is shown all the same after 4 s. Nor is it drawn: then the car shows nothing, and all goes on to its end
      mute=true; begin(); assert(count("after 40")==1 && count("ms no word that it is drawn")==1); tap=0; go(8); assert(own() && none()); go(100); slow=true; { const int n=asks_; tap=clock_|1; unsigned t=clock_; while(tap) { go(1); assert(shown.find("TEST")==shown.npos && clock_-t<70000); } go(8); assert(asks_==n+9 && own() && none() && count("ms no word that it is drawn")==4); } mute=slow=false; go(100);
      // A second tap, at any moment: also while a sign is being drawn, or when it stands no more. The street stands there again once the HMI writes anew
      for(int k:{5,12,30,200,400,440}) { asked(); hmi(0,{"Position","S","#",""}); clock_+=5000; tap=clock_|1; for(int i=0;i<400 && !marked;i++) go(1); assert(marked); go(k); tap=0; go(8); assert(own() && none() && asked()); hmi(0,{"Position","S","#",""}); go(100); assert(shown=="Position/3 S/4 #/5* " && !under::program); }
      // The car's own directions: cleared at once, they stand there whole, and only our signs are gone
      begin(); signs[2842]={2,0}; hmi(1,{"300 m","Left","#","a","b","c","d","e","f","g"}); go(8); assert(!tap && own() && !marked && signs.size()==1 && signs.count(2842) && !shown.find("way:300 m/3 Left/4 #/5* a/6") && shown.find("TEST")==shown.npos); go(100); signs.clear(); hmi(0,{"Position","A","#",""}); go(100);
      // It does not take the call: taken back each time, and after three no more. What may stand there is cleared by the next start
      { const std::string was=said; said=""; clock_+=5000; deaf=true; tap=clock_|1; for(int i=0;i<600 && tap;i++) go(1); assert(!tap && count("not taken in a second, taken back")==3 && count("the driver display does not take it")==1 && !marked && !q[3]); go(100); deaf=false; go(100); assert(own());
        begin(); deaf=true; said=""; for(int i=0;i<600 && tap;i++) go(1); assert(!tap && count("not taken in a second, taken back")==3); go(100); assert(own() && marked && !q[3]); deaf=false; under::finish(); under::lit=false; under::untaken=0; under::repair(); assert(under::lit); under::finish(); assert(own() && none()); said=was+said; }
      // Somebody else's request stays in the way: ours is never put, and that one is not touched
      { clock_+=5000; tap=clock_|1; q[1]=20; q[2]=0; q[4]=0x90001; q[3]=1; for(int i=0;i<600 && tap;i++) { under::step(false,false); Sleep(40); assert(q[3]==1 && q[4]==0x90001); } assert(!tap && said.find("the way to the driver display stays busy")!=said.npos); q[1]=q[2]=0; q[3]=0; go(100); }
      // One that was answered and never fetched, by a run that was killed: DIMManager is let go, else it waits for good
      { clock_+=5000; tap=clock_|1; q[1]=q[2]=0; q[4]=0xe000f; q[3]=4; waits=true; for(int i=0;i<600 && waits;i++) { under::step(false,false); Sleep(40); } assert(!waits && !q[3]); until(turn(1),16000); tap=0; go(100); assert(none()); }
      // The receiver ends. It is killed, while a sign is drawn or shown: the next one takes all away, but not after a restart of the radio
      begin(); tap=0; under::finish(); assert(own() && none() && !under::program);
      for(int i=0;i<3;i++) { asked(); signs.clear(); if(i<2) begin(); else { clock_+=5000; tap=clock_|1; for(int k=0;k<400 && !marked;k++) go(1); assert(marked && signs.size()==1); }
        tap=0; under::stage=0; under::lit=under::aside=under::standing=under::have=under::back=false; under::asks=0; under::drop(); under::findAt=0; if(i==1) { program_(1); lines.clear(); signs.clear(); shown=""; marked=true; markedAt=clock_+99999; } under::repair(); assert(under::lit==(i!=1) && own()); under::finish(); assert(own() && none()); under::owed=false; }
      // No HUD: the same three on the driver display only. No answer that we can read, or too late: nothing is written. Any other word in what we have read of the way arrows are drawn: neither
      signs.clear(); asked(); go(100);
      for(unsigned k:{1,0,3}) { hudStatus=k; asks_=0; tap=clock_|1; for(int i=1;i<=3;i++) { std::string t=turn(i); t.resize(t.size()-16); until(t,16000); } while(tap) go(1); go(8); assert(own() && none() && asks_==9); go(100); asked(); }
      hudStatus=~0u; tap=clock_|1; { const int n=shows; go(400); assert(!tap && shows==n && own()); hudStatus=5; tap=(clock_-50000)|1; go(3); assert(!tap && shows==n);
        for(auto &d:under::drawing) { go(100); mem[d.at+8]^=1; tap=clock_|1; go(200); assert(!tap && shows==n && own() && !marked); mem[d.at+8]^=1; } }
      // ---- the turns of the phone's route, if chosen: the same calls as the test. A right turn is word for word the test's second sign
      { static volatile unsigned chosen=1; static hud_turn now_; static bool leads_; const std::string was=said; said="";
        auto put=[](hud_char *to,const std::string &t){ for(size_t i=0;i<t.size();i++) to[i]=(hud_char)t[i]; };
        auto set=[&](unsigned number,int arrow,int symbol,int direction,int route,int plot,const char *label,const char *far,const char *road){
            memset(&now_,0,sizeof now_); now_.turn=number; now_.arrow=arrow; now_.symbol=symbol; now_.direction=direction; now_.route=route; now_.link=19; now_.plot=plot;
            put(now_.label,label); put(now_.far,far); put(now_.road,road); put(now_.line,(*label ? std::string(label)+" " : std::string())+far+" "+road); };
        auto clean=[&]{ return own() && !marked && !under::lit && signs.empty() && shown.find("turn")==shown.npos; };
        under::guided=&chosen; under::turns=[](hud_turn &to,unsigned){ to=now_; to.active=leads_; return leads_; }; live_=true; asked();
        set(1,1,1,2,4,1,"","300 m","Main"); leads_=true; clock_+=5000; until("turn 2: 300 m/Main/300 m Main/",16000);
        assert(marked && !own() && signs.size()==1 && count("the status is 5")==1 && count("asked to draw sign 1:")==1 && count("the car says that it is drawn")==1);
        { auto w=drew; assert(w.size()==362 && w[67]==1); w[67]=2; unsigned sum_=0x811c9dc5; for(unsigned x:w) sum_=(sum_^x)*0x01000193u; assert(sum_==0xc5809a5e); }
        // The distance changes: other words under the same sign, written three times, and then no more
        { const int n=asks_; set(1,1,1,2,4,1,"","200 m","Main"); until("turn 2: 200 m/Main/200 m Main/",2000); go(80); assert(signs.size()==1 && count("asked to draw")==1 && asks_-n==3); }
        // Another turn: another sign, here with the car's numbers for a roundabout. The old one stands until the new one is drawn
        set(2,1,16,6,9,12,"Roundabout","150 m","Ring"); until("turn 6: Roundabout/150 m/Ring/Roundabout 150 m Ring/",3000);
        assert(signs.size()==2 && drew[67]==2 && drew[69]==16 && drew[71]==9 && !drew[73] && drew[75]==6 && drew[76]==19 && drew[77]==12);
        set(3,1,1,6,12,1,"","90 m","Left St"); until("turn 6: 90 m/Left St/90 m Left St/",3000); assert(signs.size()==3 && drew[67]==3 && drew[69]==1 && drew[77]==1);
        // A fourth: the lines go, the three are forgotten, and it is the first again. Here a turn back where one drives on the left
        { const size_t n=display.size(); set(4,1,2,0,0,1,"","50 m","Back"); now_.keep_left=1; until("turn 0: 50 m/Back/50 m Back/",4000); bool empty=false; for(size_t i=n;i<display.size();i++) empty=empty || display[i]=="/1 /1 ";
          assert(empty && signs.size()==1 && drew[67]==1 && drew[69]==2 && drew[73]==1 && count("asked to draw sign 1:")==2); }
        // A turn the car has no sign for: nothing of ours stands, and the sign is kept for the next
        set(5,0,0,0,0,0,"","40 m","X"); until("/1 /1 ",2000); go(60); assert(marked && signs.size()==1 && shown=="/1 /1 ");
        set(6,1,1,2,4,1,"","30 m","Yard"); until("turn 2: 30 m/Yard/30 m Yard/",3000); assert(signs.size()==2);
        // The phone leads no more: all is taken away, and the HMI is asked to write anew
        asked(); leads_=false; go(20); assert(clean() && asked() && count("the phone leads no more")==1); hmi(0,{"Position","A","#",""}); go(100); assert(shown=="Position/3 A/4 #/5* " && !under::program);
        // The car's own directions come: ours go at once and theirs stand there whole
        leads_=true; clock_+=5000; until("turn 2: 30 m/Yard/30 m Yard/",16000); hmi(1,{"300 m","Left","#","a","b","c","d","e","f","g"}); go(8);
        assert(own() && !marked && signs.empty() && !under::live && !shown.find("way:300 m/3 Left/4 #/5* a/6") && shown.find("turn")==shown.npos && count("the car's own directions have come")==1);
        leads_=false; go(100); hmi(0,{"Position","A","#",""}); go(100); assert(!under::program);
        // The setting is turned off on the way, or the test is wanted: the same end, and the test begins from a clean place
        leads_=true; clock_+=5000; until("turn 2: 30 m/Yard/30 m Yard/",16000); chosen=0; go(20); assert(clean()); chosen=1; until("turn 2: 30 m/Yard/30 m Yard/",16000);
        live_=false; tap=clock_|1; until(turn(1),16000); assert(signs.size()==1 && !under::live); tap=0; go(20); assert(clean()); live_=true; until("turn 2: 30 m/Yard/30 m Yard/",16000); leads_=false; go(20); assert(clean()); go(100);
        // No HUD: only the driver display, without the line of the windshield
        hudStatus=3; leads_=true; clock_+=5000; until("turn 2: 30 m/Yard/",16000); assert(count("the status is 3")==1); leads_=false; go(20); assert(clean()); hudStatus=5; go(100);
        // The display does not take the call: three times, then no more before the phone leads anew
        { const std::string before=said; said=""; leads_=true; clock_+=5000; deaf=true; for(int i=0;i<900 && !under::spent;i++) go(1);
          assert(under::spent && !under::live && count("a call was not taken in a second, taken back")==3 && count("the phone's turns: the driver display does not take it")==1 && !marked && !q[3]);
          deaf=false; go(300); assert(!under::live && own() && signs.empty()); leads_=false; go(100); assert(!under::spent); said=before+said; }
        // The receiver ends on the way
        leads_=true; clock_+=5000; until("turn 2: 30 m/Yard/30 m Yard/",16000); under::finish(); assert(clean() && !under::program && !under::guided);
        for(const char *t:{"Main","Ring","Left St","Back","Yard","Roundabout","300 m"}) assert(said.find(t)==said.npos);
        leads_=false; under::turns=0; live_=false; under::untaken=0; said=was+said; }
      under::hud=0; cluster::home=0; asked(); lines.clear(); program_(); }
    // The other build is known as well, and does all the same; one of them with a sum of the other is not
    auto look=[&]{ under::never=false; under::findAt=0; said=""; go(100); }; auto told=[&](const char *t){ return said.find(t)!=said.npos; }; const std::string all=said;
    on=true; want=true; lines.clear(); program_(1); look(); hmi(0,{"Position","G","#",""}); go(5); assert(under::program && !own() && shown.find("way:")==0 && !told("left alone")); slot(20)=0x17764; slot(4)=Empty; under::aside=0; under::drop(); under::repair(); assert(own() && !under::never);
    on=want=false; go(100); on=want=true; const int w=writes;
    for(int k=0;k<2;k++) { program_(k); code(0x17764,0x178a4,k ? 0xde8c749f : 0x7e767cf3); look(); assert(under::never && !under::program && writes==w && told("a build of the driver display's program that we do not know") && told("Table 20 of 20") && told(": 0, emptying 1, spare 0 0")); }
    program_(1); code(0x34f44,0x35210,0x524321a1); look(); assert(under::never && writes==w && told("we do not know: it is left alone. Table 20 of 20, sums 7e767cf3 and ") && told(" or 524321a1: 0, emptying 1, spare 0 0"));
    program_(1); slot(20)=5; look(); assert(under::never && writes==w && told("another program has changed the driver display's table: it is left alone. Table 20 of 20, sums 7e767cf3 and ") && told(" or 524321a0: 1, emptying 1, spare 5 0")); said=all+said;
    // Word for word what was shown in a car, by the sum of each request
    static const unsigned sums[]={0x854048eb,0xffcbec9e,0x3273b965}; under::standing=true;     for(unsigned n=1;n<=3;n++) { static under::Words m; const wchar_t *t[]={L"HUD test 1 of 3",L"HUD test 2 of 3",L"HUD test 3 of 3"}; under::song(m,t[n-1],L"TEST Road",L"",L"300 m",L"300 m TEST Road",n); unsigned s=0x811c9dc5; for(unsigned i=0;i<m.n;i++) s=(s^m.w[i])*0x01000193u; assert(s==sums[n-1]); }
    // In another place of the list of servers it is another program's number that would be in our calls: nothing is put, nor its table changed
    { const int w=writes; const unsigned was=q[4]; list[1+0x2888/4+14]=0; list[1+0x2888/4+13]=77; program_(1); under::never=false; under::findAt=0; on=want=true; go(100); assert(under::never && !under::program && writes==w && q[4]==was && own() && said.find("is server 13, not 14: it is left alone")!=said.npos); list[1+0x2888/4+13]=0; list[1+0x2888/4+14]=77; }
    // Another program, or a table that is not ours, or cannot be written: hands off
    for(int k=0;k<5;k++) { program_(); under::never=false; under::findAt=0; if(k==0) mem[0x17770]^=1; if(k==1) slot(7)=1; if(k==2) slot(20)=5; if(k==3) mem[Empty]^=1; if(k==4) slot(4)=Empty; go(100); assert(under::never && !under::program && writes==w); }
    program_(); under::never=false; under::findAt=0; runs=false; go(100); assert(!under::never && !under::program); runs=true; may=false; go(100); hmi(0,{"Position","F","#",""}); go(5); assert(under::never && own());
    for(const char *t:{"Position","Secret","Album","Song","Band","Long","Home"}) assert(said.find(t)==said.npos);
    puts(said.c_str()); puts("OK");
}
