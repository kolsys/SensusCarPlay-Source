#pragma once
// The song under the map on the driver display, where the car's own navigation writes "Position" and the street, all the time while it
// plays. Only if chosen (cluster.h, Song): else the radio's own notice of a new song is all there is.
// The HMI has DIMManager.exe write there, by a call through a shared memory: which function, a head (what comes, what goes, how many
// lines), and for each line its number, kind, alignment, what to do when it is too long, and its text. The same call can be put by us.
// Were it only that, each new street would flash up between two of our lines. So the way of the HMI's call is turned aside, as with the
// addresses of the map (plane.h): DIMManager.exe has a table of its functions, one address each. The one for this place gets the address of
// a function that only empties the call, and the real one stands in the first free line behind the table, for us alone. Nothing of the
// navigation then reaches the display, and nothing flickers. What the HMI wanted to write stays readable: it is kept, and written when
// the song goes. If it is more than the street, the car's own directions, all is put back at once and the song waits until they are over.
// The HMI writes there only when the street changes: in a parked car never. So the song does not wait for it, only long enough to see
// that the car's own navigation does not lead the way just now; it would write every few seconds.
// The picture: DIMManager.exe takes one here from a file only, and passes a PNG on as it is. So the one that DiPO.exe has laid in a
// shared memory (title.h) is written down as a small one (thumb.h), in two files by turns; without one, an empty picture of the same size.
// Only in the two builds of DIMManager.exe that were looked at, in memory only. The way was found by looking at how these programs behave.
// What stood there before our program ran cannot be read. So at the end the HMI is told what it is told when the display was away
// (ReLoadingDimDisplay): then it forgets what it wrote. It writes when its navigation says that something has changed (ICDTbTInfoUpdated), and
// so in a parked car never of itself: that is said as well, until "Position" is there again. For that it waits until
// DIMManager.exe has drawn the road sign, which is told of a new one only: so the ones that are kept there are thrown away before (Forget).
// No text is in the report, neither the street nor the song.
#include "thumb.h"
#include "turn.h"
namespace under {
enum : unsigned { Table=0xbe878, Area=4, Draw=13, Forget=14, ForgetTo=15, Spare=20, Entry=0x17764, EntryEnd=0x178a4,
    Known=0xbd670, Push=0x89a8, Clear=0x86a8,             // a place that holds the address of the radio's function Push, and where both are in their library
    Room=0x10400, Server=0xe0000, Slots=16, Lines=4, Most=600, Text=60,
    File=0x80000,                                          // of the phone's picture, in bytes: more is not taken
    Tick=40, Setting=2000, Retry=3000, Patience=10000, Ask=400, Asks=6, Tries=60 };        // ms; how often in a row a call may find the way busy
static const unsigned table[Spare]={0x17204,0x17338,0x174f0,0x17624,Entry,0x178a4,0x17a50,0x168dc,0x16920,0x16964,0x169a4,0x169ec,0x16a94,0x17d14,0x17090,0x170b8,0x170fc,0x1713c,0x1717c,0x171bc};
// The builds we know: the sum of Entry, and where the function lies that writes the lines for the display, with its sum. In the second Entry is
// the same but for one address behind it; the other function is longer, but takes the call apart in the same way
static const struct { unsigned entry,draw,end,sum; } builds[]={{0xde8c749f,0x34ee4,0x350c4,0x063a2cf1},{0x7e767cf3,0x34f44,0x35210,0x524321a0}};
// What the arrows of the HUD test need besides, in the second one: the functions Draw and ForgetTo, the five that take the words of a
// call to Draw apart, those that both lead to, and the check whether a sign has been drawn. Of the first we never had these bytes: see exact()
static const struct { unsigned at,end,sum; } drawing[]={{0x17d14,0x17ffc,0xc5e6dde8},{0x170b8,0x170fc,0x204cc946},{0x1cc00,0x1cec8,0x6133f505},{0x1d19c,0x1d230,0xde677c6d},
    {0x1d938,0x1db40,0xeb3d8374},{0x1dfd8,0x1e120,0xb5352821},{0x1e65c,0x1e7c0,0x720775b4},{0x29c44,0x29e28,0x5d81307b},{0x29f10,0x2a03c,0x1710d857},{0x2f0d8,0x2f408,0x55dbcfc9}};
static const unsigned emptying[7]={0xe5903030,0xe3a02000,0xe5832000,0xe5903034,0xe5832000,0xe5802044,0xe12fff1e};
struct Words { unsigned n,w[Most]; };                     // a call behind its function's number
static volatile unsigned over;
static volatile unsigned aside;                           // the HMI's way is turned aside
static HANDLE program;
static bool standing;                                     // our lines (song()) stand on the display: whatever comes next has to take them away
static bool never;
static unsigned clearAt,findAt;
static volatile unsigned *way;                            // the memory of the calls: +0 room, +1 written, +2 read, +3 state (0 free, 1 asked, 4 answered), +4 the words
alignas(8) static unsigned mutex[16],bell[2][16];
static Words last;                                        // what the HMI wrote last
static unsigned trim=1;                                   // how the HMI has a line cut that is too long; 1 until one of its messages has told
static bool made,owed;                                    // last is not the HMI's but ours, empty; a run that was killed has left the song on the display
static bool have,street;                                  // there is one; it is only the street
// The test of the windshield display (trial(), below)
static volatile unsigned *hud;                            // when the driver has asked for it, in shared.h; 0: not, or it is to end
static unsigned stage,dueAt;                              // 0: no test; which step is next, and when
static bool lit;                                          // its lines may stand on the windshield, or its signs be kept
static bool draws,first;                                  // the way this build draws is known (drawing[], exact()); it is the first of the builds
static unsigned untaken;                                  // calls in a row that were put and not taken
// The turns of the phone's route (guide(), below)
static bool (*turns)(hud_turn&,unsigned);                 // the next turn, as guidance.h has it of the phone; false: the phone does not lead the way
static volatile unsigned *guided;                         // the setting, in shared.h
static unsigned live;                                     // 0: they are not shown; 1: how the HUD is has to be asked first; 2: they are shown
static bool spent;                                        // it did not work: not again before the phone leads anew
static hud_turn next;                                     // what the phone wants to be seen now
static unsigned restAt;                                    // when the car's own directions came in between
static bool get(unsigned at,void *to,unsigned n) { DWORD got=0; return quiet::readOf(program,(const void*)(size_t)at,to,n,&got) && got==n; }
static bool set(unsigned slot,unsigned v) { DWORD n=0; return quiet::writeOf(program,(void*)(size_t)(Table+slot*4),&v,4,&n) && n==4; }
static void drop() { if(program) CloseHandle(program); program=0; way=0; aside=0; have=standing=false; }
// 0: it cannot be read
static unsigned sum(unsigned from,unsigned to) {
    static unsigned part[256]; unsigned s=0x811c9dc5;
    if((to-from)/4>256 || !get(from,part,to-from)) return 0;
    for(unsigned i=0;i<(to-from)/4;i++) s=(s^part[i])*0x01000193u;
    return s;
}
// The first build, of 2021-07-15, was asked for arrows over the same way by others, in a car (NOTICE.txt): they give the date in the head of its file
// and the CRC-32 of all its code. The head is read from the file, for the first page often cannot be read in memory. In small pieces, holding nothing, once
static bool summed,right;
static bool exact() {
    enum : unsigned { Code=0x11000, Size=0x82d70, Crc=0x6b0dacab, Date=0x60f0631f };
    static unsigned piece[1024]; static wchar_t name[340];
    if(summed) return right;
    unsigned date=0,crc=~0u; DWORD got=0;
    const DWORD n=GetModuleFileNameW(program,name,339);
    HANDLE f=n && n<339 ? CreateFileW(name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0) : INVALID_HANDLE_VALUE;
    if(f!=INVALID_HANDLE_VALUE) {
        if(ReadFile(f,piece,sizeof piece,&got,0) && got==sizeof piece) { const unsigned pe=piece[15]/4; if((piece[0]&0xffff)==0x5a4d && !(piece[15]&3) && pe<1000 && piece[pe]==0x4550) date=piece[pe+2]; }
        CloseHandle(f);
    }
    for(unsigned at=0;at<Size;at+=sizeof piece) {
        const unsigned many=Size-at<sizeof piece ? Size-at : sizeof piece;
        if(!get(Code+at,piece,many)) { ihu_log(L"[under] the code of the driver display's program cannot be read at %x",Code+at); return false; }
        for(unsigned i=0;i<many;i++) { crc^=((const unsigned char*)piece)[i]; for(int k=0;k<8;k++) crc=crc>>1^(crc&1 ? 0xedb88320u : 0); }
        Sleep(1);
    }
    summed=true; right=date==Date && ~crc==Crc;
    ihu_log(L"[under] the driver display's program: date %x, code %x: %u (60f0631f, 6b0dacab, 1 is good)",date,~crc,(unsigned)right);
    return right;
}
// The program, and that it is one we know. left: turned aside by a run of ours that was killed
static bool open(unsigned &id,bool &left) {
    static programs::Process p; unsigned now[Spare+2]={},push=0,code[7]; id=0; left=false;
    HANDLE h=quiet::snapshot(0x40000002,0);
    if(!h || h==INVALID_HANDLE_VALUE) return false;
    p.size=sizeof p;
    if(quiet::first(h,&p)) do { if(programs::same(p.exe,L"DIMManager.exe")) id=p.id; p.size=sizeof p; } while(!id && quiet::next(h,&p));
    quiet::done(h);
    if(!id || (!(program=quiet::openOf(0,0,id)) && !(program=quiet::openOf(0x1f0fff,0,id)))) return false;
    const bool read=get(Table,now,sizeof now) && get(Known,&push,4);
    const unsigned entry=sum(Entry,EntryEnd),draw[2]={sum(builds[0].draw,builds[0].end),sum(builds[1].draw,builds[1].end)};
    const bool known=(entry==builds[0].entry && draw[0]==builds[0].sum) || (entry==builds[1].entry && draw[1]==builds[1].sum);
    draws=known && entry==builds[1].entry; first=known && !draws;
    for(auto &d:drawing) draws=draws && sum(d.at,d.end)==d.sum;
    clearAt=push-Push+Clear;
    const bool empties=push>0x40000000 && !(clearAt&3) && get(clearAt,code,sizeof code) && !memcmp(code,emptying,sizeof code);
    left=read && known && empties && now[Area]==clearAt && now[Spare]==Entry;
    unsigned same=0;
    while(read && same<Spare && (now[same]==table[same] || (same==Area && left))) ++same;
    if(known && empties && same==Spare && (left || (!now[Spare] && !now[Spare+1]))) return true;
    ihu_log(L"[under] %s: it is left alone. Table %u of 20, sums %x and %x or %x: %u, emptying %u, spare %x %x (20, 1, 1, 0 0 is good)",
            known && empties ? L"another program has changed the driver display's table" : L"a build of the driver display's program that we do not know",same,entry,draw[0],draw[1],(unsigned)known,(unsigned)empties,now[Spare],now[Spare+1]);
    never=true; drop();
    return false;
}
static bool restore() {
    if(!aside) return true;
    // The HMI's way first: ours may only go when nobody needs it
    const bool good=set(Area,Entry) && set(Spare,0);
    if(good) aside=0;
    return good;
}
static bool divert() {
    aside=1;                                              // first: a crash clears it as well
    if(set(Spare,Entry) && set(Area,clearAt)) return true;
    ihu_log(L"[under] the table cannot be written, error %u",GetLastError());
    restore(); never=true;
    return false;
}
// The file is there for as long as the lines may be: a run that is killed cannot take them away, the next one does. It holds the time, for
// they do not outlast a restart of the radio
static void light(bool v) {
    static wchar_t name[340]; const unsigned t=GetTickCount(); lit=v;
    if(!cluster::home) return;
    if(v) check::writeFile(cluster::home,L"hud-lit",&t,4); else { check::path(name,cluster::home,L"hud-lit"); DeleteFileW(name); }
}
static void repair() {
    unsigned id,at; bool left;
    if(!quiet::next) return;
    if(cluster::home && check::readFile(cluster::home,L"hud-lit",&at,4)) {
        const bool stands=at<=GetTickCount();
        if(stands) owed=lit=true; else light(false);
        ihu_log(L"[under] the HUD test of the last run was cut short: %s",stands ? L"its lines are to be cleared" : L"the radio has begun anew since");
    }
    if(!open(id,left)) return;
    if(left) { aside=1; owed=true; ihu_log(L"[under] left turned aside by the last run, put back: %u (1 is good)",(unsigned)restore()); }
    drop();
}
static LONG onCrash(void **p) { if(fault::fatal(p) && program) restore(); return 0; }
// The memory of the calls. Which one is DIMManager's, the list of all servers tells
static bool connect(unsigned id) {
    static HANDLE (*create)(HANDLE,void*,DWORD,DWORD,DWORD,const wchar_t*); static void *(*map)(HANDLE,DWORD,DWORD,DWORD,DWORD);
    static unsigned mine=~0u; static volatile unsigned *mapped;
    if(!__atomic_load_n(&tiles::queue,__ATOMIC_ACQUIRE)) return false;       // tiles.h has the radio's functions for the lock
    if(!create) { HANDLE c=LoadLibraryW(L"coredll.dll"); *(void**)&map=(void*)GetProcAddressW(c,L"MapViewOfFile"); *(void**)&create=(void*)GetProcAddressW(c,L"CreateFileMappingW"); if(!create || !map) { never=true; return false; } }
    auto memory=[](const wchar_t *name) -> unsigned* {
        SetLastError(0);
        HANDLE h=create(INVALID_HANDLE_VALUE,0,4,0,0x100,name);
        const bool there=h && GetLastError()==183;        // only one that is there already
        unsigned *p=there ? (unsigned*)map(h,6,0,0,0) : 0;
        if(!p && h) CloseHandle(h);
        return p;
    };
    static unsigned *all;
    if(!all && !(all=memory(L"UI_FUNCDB_SHAREDINFO_MEMORY"))) return false;
    // Behind its size: +80 how many, +1488 the name of each one's own bell, every 80, +2888 the number of its program
    const unsigned *list=all+1,many=list[0x80/4];
    unsigned n=0;
    while(n<many && n<40 && list[0x2888/4+n]!=id) ++n;
    if(n>=many || n>=40) { static bool said; if(!said) { said=true; ihu_log(L"[under] not among the %u servers",many); } return false; }
    // Half of each call's first word. In an IHU 3.0 it is 13, and 14 is another program's
    if(n!=Server>>16) { ihu_log(L"[under] the driver display is server %u, not 14: it is left alone",n); never=true; return false; }
    if(n!=mine) {
        wchar_t name[80];
        wsprintfW(name,L"UI_FUNCDB_QUEUE_FUNCTION_%02u",n);
        unsigned *p=memory(name);
        if(!p || p[1]!=Room) { ihu_log(L"[under] no way to server %u, room %x",n,p ? p[1] : 0); never=true; return false; }
        memset(mutex,0,sizeof mutex); memset(bell,0,sizeof bell);
        tiles::mutexMake(mutex); tiles::signalMake(bell[0]); tiles::signalMake(bell[1]);
        wsprintfW(name,L"UI_FUNCDB_QUEUE_SYNC_FUNCTION_%02u",n); bool good=tiles::mutexOpen(mutex,name);
        wsprintfW(name,L"UI_FUNCDB_SERVER_FUNCWAIT_%02u",n); good=good && tiles::signalOpen(bell[0],name,0);
        const WORD *own=(const WORD*)((const unsigned char*)list+0x1488+n*0x80); unsigned k=0;
        while(k<63 && own[k]) { name[k]=(wchar_t)own[k]; ++k; }
        name[k]=0; good=good && k && tiles::signalOpen(bell[1],name,0);
        if(!good) { ihu_log(L"[under] no lock for server %u, error %u",n,GetLastError()); never=true; return false; }
        mine=n; mapped=p+1;
        ihu_log(L"[under] the driver display is server %u",n);
    }
    way=mapped;
    return true;
}
// ---- what is written. From w[0]: 1, the head's three, 1, then 16 each of number, kind, alignment, trimming, choice and length, 16 texts, five words more
enum : unsigned { Head=1, Ids=5, Kinds=Ids+Slots, Aligns=Kinds+Slots, Trims=Aligns+Slots, Lengths=Ids+5*Slots, Texts=Ids+6*Slots };
static unsigned size(unsigned letters) { return 1+(letters*2+3)/4; }
// All of it has to be as we know it. Its length in words, 0: something else. The HMI reads the answer in the same way: 16 of each. An emptied
// call it reads from its first word, three words too early; so the last three lengths, always 0, become three empty texts, and from there on
// all fits again, to the same end. That is why the lines from "many" on have to be empty.
static unsigned whole(const unsigned *w,unsigned room) {
    const unsigned many=w[Head+2]; unsigned at=Texts;
    if(w[0]!=1 || w[4]!=1 || !many || many>=Slots || w[Head]>0xffff) return 0;
    for(unsigned k=0;k<6;k++) for(unsigned i=0;i<Slots;i++) if(const unsigned v=w[Ids+k*Slots+i]) if(i>=many || v>0xff) return 0;
    for(unsigned i=0;i<Slots;i++) {
        if(at>=room || w[at]>(i<many ? 0xffu : 0u)) return 0;
        at+=size(w[at]);
    }
    return at+5<=room ? at+5 : 0;
}
static bool onlyStreet(const Words &m) { return !m.w[Head] && m.w[Head+2]==Lines && m.w[Kinds]==1 && m.w[Kinds+1]==1; }
// What stands there without a street, for as long as the HMI has not written one: two lines without letters
static void nothing(Words &to) {
    memset(&to,0,sizeof to);
    to.w[0]=to.w[4]=1; to.w[Head+2]=Lines;
    for(unsigned i=0;i<Lines;i++) { to.w[Ids+i]=i+1; to.w[Aligns+i]=1; }
    for(unsigned i=0;i<2;i++) { to.w[Kinds+i]=1; to.w[Trims+i]=trim; }
    unsigned at=Texts+Slots;
    to.w[at]=to.w[at+1]=to.w[at+2]=~0u; to.w[at+3]=1;
    to.n=at+5;
}
// The song in place of the street, as the lines for directions: only they have a picture on the left, where the arrow is. Which of their
// lines is where no program tells, only the display itself: 1 stands above, 2 is the distance, 3 the street, 4 the arrow. So the title is
// line 1, and the artist line 3. Kind 0 is a picture, its text the file; without a text the line is empty
enum : unsigned { Way=1, Ways=10 };                       // the kind of the lines for directions, and how many they are
// With sign, the number of a sign that the car has drawn (sign()), it is a turn of the HUD test: the car's own pictures of it, and in line 8 the
// text of the windshield; without that text there is no windshield display, and neither arrow nor lanes for it. If that sign is not there, the car leaves everything as it is
static void song(Words &to,const wchar_t *title,const wchar_t *artist,const wchar_t *picture,const wchar_t *far=L"",const wchar_t *turn=L"",unsigned sign=0) {
    static const unsigned char kinds[Slots]={1,1,1,0x21,0x26,0x27,0,1,0x2a,0x2c};
    unsigned at=Texts;
    memset(to.w,0,Texts*4);
    to.w[0]=to.w[4]=1; to.w[Head]=Way; to.w[Head+1]=standing ? Way : 0; to.w[Head+2]=Ways;
    for(unsigned i=0;i<Slots;i++) {
        const wchar_t *text=!i ? title : i==1 ? far : i==2 ? artist : i==3 ? picture : i==7 ? turn : L"";
        const bool letters=!i || i==2 || (sign && kinds[i]==1);
        unsigned n=0;
        while(n<(letters ? (unsigned)Text : 250u) && text[n]) ++n;
        if(i<Ways) { to.w[Ids+i]=i+1; to.w[Kinds+i]=!sign ? letters : i>7 && !*turn ? 0 : kinds[i]; to.w[Aligns+i]=sign ? i>2 : 2; to.w[Trims+i]=sign ? 1 : trim; }
        to.w[Lengths+i]=to.w[at]=n;
        for(unsigned k=0;k<(n+1)/2;k++) to.w[at+1+k]=(unsigned)(WORD)text[k*2]|(k*2+1<n ? (unsigned)(WORD)text[k*2+1]<<16 : 0);
        at+=size(n);
    }
    to.w[at]=to.w[at+1]=to.w[at+2]=~0u;                   // no picture of the navigation
    to.w[at+3]=1;
    if(sign) { to.w[at]=sign; to.w[at+1]=1; to.w[at+3]=0; to.w[at+4]=1; }
    to.n=at+5;
}
// The call that has the car draw one of its own turn signs and keep it under a number: 0 straight on, 2 right, 6 left, in eighths of a turn. It is
// what the HMI itself was seen to ask for, without lanes: five things, each with a 1 before it. Layout, words and the order of the calls are from
// SensusAndroidAutoPlus (pull requests 50 and 60) and sensus-hud-research, who drove with them; see NOTICE.txt. The pictures of the sign are from word 2
// on, 1 and 7 for the driver display and 10 for the windshield, their number before them, and for each a 1 from word 50 on; those of the lanes from word 85 on, 6 and 12, their number before them. up: there is a windshield display
// of: a turn of the phone's route, with the car's numbers for its sign (guidance.h). They stand where the test has its own: the symbol where it has 1,
// where the way leads where it has twice the direction, then the side one drives on, the direction, and the way in and the kind of drawing where it has
// 19 and 1. Which word is which was seen by laying the test's words beside the same call as SensusAndroidAutoPlus makes it inside the program; in a car
// only the three arrows of the test were seen, so every other sign, a roundabout, a turn back, an exit, the destination, is tried here first.
static void sign(Words &to,unsigned number,unsigned direction,bool up,const hud_turn *of=0) {
    static const struct { unsigned at,many,v; } runs[]={{0,1,1},{1,1,3},{2,1,1},{3,1,7},{4,1,10},{50,3,1},{66,1,1},{68,1,~0u},{69,1,1},{72,1,1},{76,1,19},{77,1,1},{78,1,~0u},{81,1,15},{82,1,19},
        {83,1,1},{84,1,2},{85,1,6},{86,1,12},{133,2,1},{149,1,1},{150,1,5},{166,1,1},{182,1,0x7fffffff},{183,9,255},{193,2,32767},{195,1,~0u},{196,1,0x7fffffff},{197,6,255},{203,1,0x7fffffff},{204,6,255},
        {212,1,1},{213,1,5},{229,1,1},{258,1,1},{259,1,288},{260,1,85},{275,1,1}};
    memset(&to,0,sizeof to);
    for(auto &r:runs) for(unsigned i=0;i<r.many;i++) to.w[r.at+i]=r.v;
    if(!up) { to.w[1]=2; to.w[84]=1; to.w[4]=to.w[52]=to.w[86]=0; }
    to.w[67]=number; to.w[71]=direction*2; to.w[75]=direction;
    if(of) { to.w[69]=(unsigned)of->symbol; to.w[71]=(unsigned)of->route; to.w[73]=of->keep_left!=0; to.w[75]=(unsigned)of->direction; to.w[76]=(unsigned)of->link; to.w[77]=(unsigned)of->plot; }
    to.n=362;
}
// ---- the calls, all under the lock that the HMI takes as well
// The HMI puts its words and reads the answer without the lock. Nobody does so any more when all was read, or when nothing has moved for a second.
// An emptied call has no length that could tell; listen() knows it, and takes its number away once it was read
static bool still() {
    static unsigned a,b,c,since; const unsigned t=GetTickCount();
    if(!since || a!=way[1] || b!=way[2] || c!=way[4]) { a=way[1]; b=way[2]; c=way[4]; since=t|1; }
    return (int)(t-since)>1000;
}
static bool unused() { const bool rest=still(); return !way[3] && (rest || (way[1] ? way[1]==way[2] : way[4]!=(Server|Area))); }
// shortcut: the answer to our call wakes the HMI too. Were it just waiting for another program, it would give that one call up. To
// know that, the memories of all servers had to be watched; a song every few minutes is not worth it.
// answer: for a function that gives back one number
static bool call(unsigned slot,const Words &m,unsigned *answer=0) {
    if(!tiles::lock(mutex,50)) { tiles::unlock(mutex); return false; }
    // Answered, and nobody comes for it, as after a run that was killed just then: DIMManager waits for that, and the driver display stands still
    static unsigned stuck; const unsigned now=GetTickCount();
    if(way[3]!=4) stuck=0; else if(!stuck) stuck=now|1; else if((int)(now-stuck)>2000) { stuck=0; way[3]=0; tiles::ring(bell[0]); }
    if(way[0]!=Room || !unused()) { tiles::unlock(mutex); return false; }
    way[4]=Server|slot;
    for(unsigned i=0;i<m.n;i++) way[5+i]=m.w[i];
    way[2]=0; way[1]=(m.n+1)*4;
    __atomic_store_n(&way[3],1u,__ATOMIC_RELEASE);
    // Rung while the lock is ours: the server then stands first in the line for it, and we next. As long as our answer lies there, the HMI
    // cannot put anything, and gives up
    tiles::ring(bell[0]); tiles::ring(bell[1]);
    Sleep(2);
    tiles::unlock(mutex);
    bool good=false;
    for(unsigned t=GetTickCount();;) {
        const bool late=(int)(GetTickCount()-t)>1000;
        if(tiles::lock(mutex,200)) {
            const unsigned s=way[3];
            if((s!=1 && s!=2) || late) {
                // Its answer, the head without what stood before it, counts as read, and is not taken for the HMI's. If the HMI was quicker, all is its own already
                if(s==4) { way[3]=0; if(answer) { if(way[1]==4) *answer=way[4]; way[2]=way[1]; } else if(way[4]==m.w[Head] && way[5]==m.w[Head+1] && way[6]==m.w[Head+2]) { way[2]=way[1]; way[4]=~0u; } }
                else if(s) { way[1]=way[2]=0; way[3]=0; }
                if(s==4) tiles::ring(bell[0]);              // it waits until it is told that its answer was read
                good=s==4 || !s;
                tiles::unlock(mutex);
                break;
            }
        }
        tiles::unlock(mutex);
        if(late) break;
        Sleep(1);
    }
    if(good) untaken=0; else ++untaken;
    return good;
}
// The answer to another message of the HMI's: the same rows of 16 are in all of them, only the head differs. How they are aligned and trimmed goes
// into the report, for the numbers have no names; the trimming is one for all of them
static void learn(const unsigned *raw,unsigned n) {
    static unsigned told,last_;
    for(unsigned k=3;k<80 && k+7*Slots<=n;k++) {
        const unsigned *r=raw+k; unsigned many=0; bool good=r[0]!=0;
        while(many<Slots && r[many] && (!many || r[many]>r[many-1])) ++many;       // the numbers of the lines go up
        for(unsigned i=0;good && i<6*Slots;i++) good=r[i]<256 && (i%Slots<many || !r[i]);
        unsigned at=6*Slots,sum=many;
        for(unsigned i=0;good && i<Slots;i++) { good=k+at<n && r[at]==r[5*Slots+i]; if(good) at+=size(r[at]); }
        if(!good || many<2) continue;
        for(unsigned i=0;i<4*Slots;i++) sum=(sum^r[i])*0x01000193u;
        for(unsigned i=0;i<many;i++) if(r[Slots+i]==1) { trim=r[3*Slots+i]; break; }
        if(sum!=last_ && told<30) { ++told; last_=sum; ihu_log(L"[under] another message, %u lines; kinds %u %u %u %u %u, aligned %u %u %u %u %u, trimmed %u %u",many,r[16],r[17],r[18],r[19],r[20],r[32],r[33],r[34],r[35],r[36],r[48],r[49]); }
        return;
    }
}
// Has the HMI written something? lost: it was turned aside, and does not stand on the display
static bool listen(bool &lost) {
    static Words now; static unsigned raw[Most],rawKey; unsigned others=0; bool strange=false;
    lost=false;
    if(!tiles::lock(mutex,20)) { tiles::unlock(mutex); return false; }
    unsigned n=0; const bool rest=still();
    if(way[0]==Room && !way[3]) {
        if(!way[1]) {
            // Emptied, but still there, until the HMI puts the next one. Seen once it has read it to the end
            if(way[4]==(Server|Area)) {
                for(unsigned i=0;i<Most;i++) now.w[i]=way[5+i];
                // What we do not know is kept as it is, with more behind it than belongs to it: the display takes what it needs
                if(!(n=whole(now.w,Most))) { strange=true; n=Most; }
                if(rest || (!strange && way[2]==(n-2)*4)) { way[4]=0; lost=true; } else n=0;
            }
        } else if(way[1]>=(Texts-2+Slots+5)*4 && way[1]<=(Most-2)*4 && way[4]!=~0u && (rest || way[1]==way[2])) {
            // The answer: the same without the two words that say that something follows
            now.w[0]=now.w[4]=1;
            for(unsigned i=0;i<3;i++) now.w[Head+i]=way[4+i];
            for(unsigned i=Ids;i<Most;i++) now.w[i]=way[4+i-2];
            n=whole(now.w,Most);
            if(n && (n-2)*4!=way[1]) n=0;
            if(n) way[4]=~0u;                             // seen
        }
        const unsigned key=way[1]*31+way[4]*7+way[5]+way[7]*13;
        if(!n && way[4]!=~0u && way[1]>=7*Slots*4 && way[1]<=Most*4 && key!=rawKey && (rest || way[1]==way[2])) { rawKey=key; others=way[1]/4; for(unsigned i=0;i<others;i++) raw[i]=way[4+i]; }
    }
    tiles::unlock(mutex);
    if(others) learn(raw,others);
    if(!n) return false;
    now.n=n;
    const bool was=have && street;
    last=now; have=true; made=false; street=!strange && onlyStreet(last);
    static unsigned told;
    if((!was || !street) && told<40) { ++told; ihu_log(L"[under] the HMI writes %u lines, %u for %u, %s; aligned %u %u, trimmed %u %u",last.w[Head+2],last.w[Head],last.w[Head+1],street ? L"the street" : strange ? L"nothing we know" : L"directions",last.w[Aligns],last.w[Aligns+1],last.w[Trims],last.w[Trims+1]); }
    return true;
}
// ---- one round. wanted: the song is to be shown. on: the setting; as long as it is on, what the HMI writes is followed, for the next song
// The picture of the song, written down for DIMManager.exe. there: the phone gave one; else an empty one of the same size. 0: it could not be written
static const wchar_t *picture(bool there) {
    static void *(*make)(void*); static unsigned char *(*open_)(void*,const wchar_t*); static int (*sizeOf)(const void*),(*begin)(void*,unsigned); static void (*done)(void*),(*close_)(void*);
    static bool tried,good; alignas(8) static unsigned box[32]; static unsigned char bytes[File],small[thumb::Room]; static wchar_t file[2][340]; static unsigned turn;
    if(!tried) {
        tried=good=true; HANDLE u=LoadLibraryW(L"uicommonlib.dll");
        const struct { void *to; const wchar_t *name; } all[]={{&make,L"??0UI_ProcSharedSyncMemory@@QAA@XZ"},{&open_,L"?Open@UI_ProcSharedSyncMemory@@QAAPAEPB_W@Z"},{&sizeOf,L"?GetSize@UI_ProcSharedSyncMemory@@QBAJXZ"},
            {&begin,L"?SynchronizeStart@UI_ProcSharedSyncMemory@@QAAHK@Z"},{&done,L"?SynchronizeEnd@UI_ProcSharedSyncMemory@@QAAXXZ"},{&close_,L"?Close@UI_ProcSharedSyncMemory@@QAAXXZ"}};
        for(auto &a:all) { void *p=u ? (void*)GetProcAddressW(u,a.name) : 0; if(!p) { good=false; ihu_log(L"[under] the radio has no %s",a.name); } memcpy(a.to,&p,sizeof p); }
        if(good) make(box);
    }
    if(!good || !cluster::home) return 0;
    int n=0; unsigned got=0;
    if(const unsigned char *p=there ? open_(box,L"DiPOAppSharedMemoryKey") : 0) {
        if(begin(box,200)) { n=sizeOf(box); if(n>8 && n<(int)File) memcpy(bytes,p,got=(unsigned)n); done(box); }
        close_(box);
    }
    // The same as last time: it is written already
    unsigned sum_=0x811c9dc5; for(unsigned i=0;i<got;i++) sum_=(sum_^bytes[i])*0x01000193u;
    static unsigned before,length; static const wchar_t *written; if(written && before==sum_ && length==got) return written;
    bool known; const unsigned size_=thumb::make(bytes,got,small,known);
    static unsigned told; if(told<40) { ++told; ihu_log(L"[under] the picture has %d bytes, %s",n,known ? L"made small" : got ? L"of a kind we do not know: left empty" : L"not taken: left empty"); }
    wchar_t *to=file[++turn&1]; DWORD put=0;
    wsprintfW(to,L"%sdata\\cover-%u",cluster::home,turn&1);
    HANDLE h=CreateFileW(to,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(h==INVALID_HANDLE_VALUE) return 0;
    const bool all=WriteFile(h,small,size_,&put,0) && put==size_;
    CloseHandle(h);
    if(!all) return 0;
    written=to; before=sum_; length=got;
    return to;
}
static unsigned busy,shown,openAt; static bool tired,back;        // back: the HMI's own is to be written again
static unsigned asks,askAt;                               // how often the HMI is still to be asked for its own
static bool forget;                                       // the road signs are to be thrown away before
static void end() {
    if(!aside) return;
    if(!restore()) { static bool said; if(!said) { said=true; ihu_log(L"[under] the HMI's way cannot be put back, error %u",GetLastError()); } return; }
    ihu_log(L"[under] the place is the navigation's again");
    back=have; busy=0; shown=0;
}
// ---- the test of the windshield display (HUD), by a button on the page Test, for a parked car: does it show a turn that we send, and the driver display
// with it, or alone in a car without a HUD? Straight on, right and left, 10 s each with 3 s between. The arrows are the car's own: it is asked to draw one, says when it has, and is then asked to show it.
// It ends as the song does, and at once when the car's own directions come, at a second tap, or with the receiver
enum : unsigned { Status=9, Drawn=0x8000, Signs=3, Wait=4000, Again=800, Hold=10000, Pause=3000, Fresh=45000, Last=9, Fails=3 };     // Status: the function that tells how the HUD is; Drawn: what passes by here when a sign is drawn; ms, Fresh: so long after the tap it may begin
static void stop(const wchar_t *why) {
    ihu_log(L"[under] HUD test: %s",why);
    stage=busy=shown=0; *hud=0;
}
// Step 1 asks how the HUD is; then for each of the signs, 1 to 3, one step has it drawn, one shows it, one clears it. After the last end() clears
static void trial(unsigned t) {
    static const struct { unsigned direction; const wchar_t *name,*title; } turns[Signs]={{0,L"straight on",L"HUD test 1 of 3"},{2,L"right",L"HUD test 2 of 3"},{6,L"left",L"HUD test 3 of 3"}};
    static Words m; static unsigned askedAt,times; static bool ready,up;
    if((int)(t-dueAt)<0) return;
    if(stage>Last) { stop(L"done"); return; }
    const unsigned n=(stage+1)/3,what=(stage+1)%3,failed=untaken; unsigned pause=0; bool good;
    if(!n) {
        static const Words none={}; unsigned status=~0u;
        good=call(Status,none,&status);
        if(good) ihu_log(L"[under] HUD test: the status is %d (2, 4 or 5: with a HUD)",(int)status);
        if(good && status>0xff) { stop(L"the status cannot be read"); return; }
        if(good) { up=status==2 || status==4 || status==5; if(!up) ihu_log(L"[under] HUD test: no HUD, only the driver display is asked"); }
    } else {
        const auto &turn=turns[n-1];
        if(!aside && !divert()) return;
        if(!what) {
            sign(m,n,turn.direction,up);
            if(!lit) light(true);                         // first: whatever happens then, it is taken away
            good=call(Draw,m);
            if(good) { askedAt=t; times=0; ready=false; ihu_log(L"[under] HUD test, %u of 3, %s: the car is asked to draw it",n,turn.name); }
        } else if(what==1) {
            if(!ready) {
                const bool said=way[4]==Drawn && !way[3];
                if(!said && (int)(t-askedAt)<(int)Wait) return;
                ready=true;
                ihu_log(L"[under] HUD test, %u of 3: after %u ms %s",n,t-askedAt,said ? L"the car says that it is drawn" : L"no word that it is drawn: it is to be shown all the same");
            }
            song(m,turn.title,L"TEST Road",L"",L"300 m",up ? L"300 m TEST Road" : L"",n);
            good=call(Spare,m);
            // Three times: the word may have been for another picture, and then the car has left the first one out
            if(good) { standing=true; ihu_log(L"[under] HUD test, %u of 3: to be shown, taken (time %u of 3)",n,++times); if(times<3) { busy=0; dueAt=t+Again; return; } }
            pause=Hold-2*Again;
        } else {
            nothing(m); m.w[Head+1]=Way;
            good=call(Spare,m);
            if(good) { standing=false; ihu_log(L"[under] HUD test, %u of 3: cleared",n); }
            pause=Pause;
        }
    }
    if(good) { busy=0; dueAt=t+pause; ++stage; return; }
    if(untaken!=failed) ihu_log(L"[under] HUD test, step %u: not taken in a second, taken back (%u of 3)",stage,untaken);
    if(untaken>=Fails) stop(L"the driver display does not take it");
    else if(++busy>Tries) stop(L"the way to the driver display stays busy");
}
// ---- the turns of the phone's route (guidance.h), if chosen: shown as the test shows its own. The car is asked to draw the sign, says when it has, and is
// asked to show it with the words. Another sign only when the picture is another one: the words, the distance above all, change under the same sign.
// Three signs of ours the car keeps, as in the test; before a fourth the lines are taken away and all three forgotten, which leaves the place empty for
// about a second. It ends as the test does: when the phone leads no more, when the car's own directions come, or with the receiver.
// No word of a turn is in the report.
enum : unsigned { Each=500, Rest=30000 };                 // ms between two writings of the words; for so long the car's own directions are left alone before it is looked again
static void quit(const wchar_t *why) {
    ihu_log(L"[under] the phone's turns: %s",why);
    live=0; spent=true; busy=0;
}
static void guide(unsigned t) {
    static Words m; static const Words none={},ours={1,{Signs}};
    static unsigned number,pic,pending,askedAt,times,key,told; static bool up;       // number: the last of our signs; pic: the turn it shows, once it is drawn; pending: the turn that is being drawn; key: the words that stand
    if((int)(t-dueAt)<0) return;
    const unsigned failed=untaken; unsigned pause=0; bool good=true;
    if(live==1) {
        unsigned status=~0u;
        good=call(Status,none,&status);
        if(good && status>0xff) { quit(L"the status of the HUD cannot be read"); return; }
        if(good) { up=status==2 || status==4 || status==5; number=pic=pending=key=times=told=0; live=2; ihu_log(L"[under] the phone's turns: the status is %d (2, 4 or 5: with a HUD, else only the driver display)",(int)status); }
    } else {
        if(!aside && !divert()) return;
        const hud_turn &n=next;
        if(pending) {
            const bool said=way[4]==Drawn && !way[3];
            if(!said && (int)(t-askedAt)<(int)Wait) return;
            if(told<60) ihu_log(L"[under] the phone's turns: sign %u after %u ms, %s",number,t-askedAt,said ? L"the car says that it is drawn" : L"no word that it is drawn: it is to be shown all the same");
            pic=pending; pending=0; key=times=0;
        }
        auto clear=[&]{ nothing(m); m.w[Head+1]=Way; good=call(Spare,m); if(good) { standing=false; key=times=0; } };
        if(n.arrow && n.turn!=pic) {
            if(number>=Signs) {
                // All three are in use. The lines first, for they show one of them
                if(standing) clear();
                else { good=call(ForgetTo,ours); if(good) number=pic=0; }
            } else {
                sign(m,number+1,0,up,&n);
                if(!lit) light(true);                     // first: whatever happens then, it is taken away
                good=call(Draw,m);
                if(good) { ++number; pending=n.turn; askedAt=t; if(told<60) { ++told; ihu_log(L"[under] the phone's turns: the car is asked to draw sign %u: symbol %d, direction %d, leads to %d, drawn as %d",number,n.symbol,n.direction,n.route,n.plot); } }
            }
        } else if(!n.arrow) {
            // A turn that the car has no sign for: nothing of ours stands meanwhile
            if(standing) clear();
        } else {
            static wchar_t label[32],far[32],road[64],line[128]; unsigned k=0x811c9dc5^number;
            auto take=[&](wchar_t *to,const hud_char *from,unsigned room) { unsigned i=0; for(;i+1<room && from[i];i++) { to[i]=(wchar_t)from[i]; k=(k^from[i])*0x01000193u; } to[i]=0; k=(k^0xffffu)*0x01000193u; };
            take(label,n.label,32); take(far,n.far,32); take(road,n.road,64); take(line,n.line,128);
            // Three times, as in the test: the word may have been for another picture. Then only when the words are others
            if(k==key && times>=3) return;
            song(m,label,road,L"",far,up ? line : L"",number);
            good=call(Spare,m);
            if(good) { standing=true; times=k==key ? times+1 : 1; key=k; pause=times<3 ? Again : Each; }
        }
    }
    if(good) { busy=0; dueAt=t+pause; return; }
    if(untaken!=failed) ihu_log(L"[under] the phone's turns: a call was not taken in a second, taken back (%u of 3)",untaken);
    if(untaken>=Fails) quit(L"the driver display does not take it");
    else if(++busy>Tries) quit(L"the way to the driver display stays busy");
}
static void step(bool wanted,bool on) {
    static Words m;
    const unsigned t=GetTickCount(),tap=hud ? *hud : 0;
    if(!quiet::next) return;
    // The phone's turns: not with the test, not while the car's own navigation leads, and only from a place that is clean
    const bool route=!stage && !tap && guided && *guided && turns && turns(next,t);
    static unsigned told;
    if(!route) { spent=false; restAt=0; }
    const bool leads=route && !never && !spent && !(have && !street) && (live || !lit) && (!restAt || (int)(t-restAt)>=(int)Rest);
    if(leads && !live) { live=1; restAt=0; dueAt=t; busy=untaken=0; if(told<40) { ++told; ihu_log(L"[under] the phone's turns: begin"); } }
    if(!leads && live) { live=0; if(route) restAt=t|1; if(told<40) ihu_log(L"[under] the phone's turns: %s",!route ? L"the phone leads no more, or the test is wanted" : L"the car's own directions have come"); }
    if(!tap && stage) stop(L"stopped");
    if(tap && never) stop(L"not possible with this driver display");
    else if(tap && stage<2 && (int)(t-tap)>=(int)Fresh) stop(L"it could not begin");
    else if(tap && !stage && !live && !lit) { stage=1; dueAt=t; busy=untaken=0; ihu_log(L"[under] HUD test: begins"); }
    if(never) return;
    if(tired) wanted=false;
    if(stage || live) wanted=on=true;
    if(!program) {
        unsigned id; bool left;
        if((!on && !owed) || (findAt && (int)(t-findAt)<(int)Retry)) return;
        findAt=t|1;
        if(!open(id,left)) return;
        if(left) { aside=1; owed=true; restore(); }
        if(stage || live || lit) tiles::ready();                  // else only a phone brings the radio's functions for the lock
        if(!connect(id)) { drop(); return; }
        shown=0; back=false; openAt=t;
        if(owed) { nothing(last); have=street=made=back=standing=true; owed=false; busy=0; }
    }
    if((stage || live) && first && !draws) draws=exact();
    if(stage && !draws) { stop(L"not possible with this build of the driver display's program: its way of drawing arrows is not known"); return; }
    if(live && !draws) { quit(L"not possible with this build of the driver display's program: its way of drawing arrows is not known"); return; }
    if(!on && !aside && !back && !asks) { drop(); return; }
    // The program may have begun anew: then its table is as it was, and the HMI writes all again
    unsigned now=0;
    if(!get(Table+Area*4,&now,4) || now!=(aside ? clearAt : (unsigned)Entry)) { ihu_log(L"[under] the program of the driver display has gone"); drop(); owed=owed || lit; return; }
    bool lost; const bool news=listen(lost);
    if(news && !lost) { shown=0; back=standing; busy=0; }       // it stands on the display, in place of what was owed; once more if our lines are still beside it
    if(news && lost && !aside) { back=true; busy=shown=0; }     // it came just before its way was put back
    if(stage && have && !street) stop(L"the car's own directions have come");
    if(live && have && !street) { live=0; restAt=t|1; ihu_log(L"[under] the phone's turns: the car's own directions have come"); }
    if(aside && (!wanted || !street || (lit && !stage && !live))) end();
    // It has forgotten what it wrote (below); only at a word from the car's navigation does it look again
    if(asks && (have || aside)) asks=0;
    if(asks && forget && (int)(t-askAt)>=(int)Ask) { static const Words none={}; if(call(Forget,none)) { forget=false; ihu_log(L"[under] the road signs are thrown away"); } else if(++busy>Tries) forget=false; return; }
    if(asks && (int)(t-askAt)>=(int)Ask) { askAt=t; --asks; const bool good=tiles::post(L"ICDTbTInfoUpdated",0,tiles::Nothing,0,L"Guide"); if(!asks) ihu_log(L"[under] the HMI writes nothing of its own: %u",(unsigned)good); }
    if(back && lit) {
        // First of all, for what comes then may have fewer lines. Then our signs; the HMI's have higher numbers and stay
        static const Words ours={1,{Signs}};
        song(m,L"",L"",L"");
        bool good=call(Area,m);
        if(good) { standing=true; good=call(ForgetTo,ours); }
        if(!good && ++busy<=Tries && untaken<Fails) return;
        busy=0;
        // The sign of the street may have gone with ours, and without it the car would not take the HMI's old words: it is to write anew
        if(good) { light(false); if(street) { nothing(last); made=true; } }
        else { lit=false; if(untaken>=Fails) back=false; }     // the file stays: the next start tries again
        ihu_log(L"[under] the lines on the HUD are cleared and the arrows forgotten: %u (1 is good)",(unsigned)good);
        return;
    }
    if(back) {
        m=last;
        if(standing) m.w[Head+1]=Way;                     // away with our lines
        if(call(Area,m)) {
            back=standing=false;
            if(made) {
                have=made=false; openAt=askAt=t; asks=Asks; forget=true; busy=0;
                ihu_log(L"[under] the HMI is asked to write all anew: %u (1 is good)",(unsigned)tiles::post(L"ReLoadingDimDisplay",0,tiles::Nothing,0,L"DimManager"));
            }
        } else if(++busy>Tries) { back=false; ihu_log(L"[under] it could not be written again"); }
        return;
    }
    if(!wanted || (have ? !street : (int)(t-openAt)<(int)Patience)) return;
    if(!have) { nothing(last); have=street=made=true; ihu_log(L"[under] the HMI has written nothing here yet: the song does not wait for it"); }
    if(stage) { trial(t); return; }
    if(live) { guide(t); return; }
    const unsigned song_=title::told_;
    if(!song_) return;
    // The phone often gives an empty picture first and the right one a moment later: then the song is written once more
    static unsigned drawn,seen; static const wchar_t *file; const title::Song &s=title::song[song_&1]; const unsigned pictures=title::pictures;
    if(drawn!=song_ || seen!=pictures) { const wchar_t *was=file; drawn=song_; seen=pictures; file=picture(s.picture); if(file!=was) shown=0; }
    if(shown==song_) return;
    if(!aside) { if(!divert()) return; ihu_log(L"[under] the place is ours"); }
    song(m,s.title,s.artist,file ? file : L"");
    if(call(Spare,m)) { standing=true; shown=song_; busy=0; static unsigned said; if(said<40) { ++said; ihu_log(L"[under] the song is written, %u and %u letters, picture %u",m.w[Lengths],m.w[Lengths+2],(unsigned)(file!=0)); } }
    else if(++busy>Tries) { ihu_log(L"[under] the driver display does not take it"); tired=true; end(); }
}
// All as it was, before we go
static void finish() {
    guided=0;
    for(int i=0;i<40 && (aside || back || asks || lit);i++) { step(false,false); Sleep(Tick); }
    restore(); drop();
}
static DWORD run(void*) {
    unsigned readAt=0; bool on=false,before=false,repaired=false;
    auto handler=(void*(*)(DWORD,LONG(*)(void**)))GetProcAddressW(LoadLibraryW(L"coredll.dll"),L"AddVectoredExceptionHandler");
    if(handler) handler(1,onCrash);
    while(!over) {
        if(!repaired && quiet::next) { repaired=true; repair(); }
        const unsigned t=GetTickCount(),source=quiet::source&255;
        if(!readAt || (int)(t-readAt)>(int)Setting) { readAt=t|1; const unsigned chosen=cluster::one(cluster::Song); quiet::silent=chosen==cluster::Silent; quiet::calm=on=chosen==1; }
        // Only while the song is what the car plays
        const bool want=on && quiet::shown && title::told_ && (!source || source==0x5d);
        if(want==before) step(want,on);                      // seen twice: a short break is no news
        before=want;
        Sleep(program ? Tick : 200);
    }
    finish();
    return 0;
}
}
