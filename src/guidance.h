#pragma once
// CarPlay RouteGuidance over AirPlay stream 130 (iAP2 tunnel) and iAPSendMessage on the event channel.
// Converts Apple iAP2 0x5201 (RouteGuidanceUpdate) and 0x5202 (RouteGuidanceManeuverUpdate) into
// the car's numbers for a sign and the words beside it (turn.h), which under.h has the driver display show.
//
// Freestanding C++: no STL, no heap, fixed static buffers.
// iAP2 link/CSM protocol ported from MotoCompanion (PlayPort, GPL-3.0); hud_sign numbers after
// SensusAndroidAutoPlus by aaayd (GPL-3.0). Road names are never written to logs.
#include "turn.h"
namespace guidance {
using U = unsigned;
using u8 = unsigned char;

static const char ClientUuid[] = "e9459fd0-bcad-4c45-820f-1e72447ef2f2";
enum : U {
    PkgHeader = 32,
    PkgComm = 0x636f6d6du,          // "comm"
    MaxPkg = 65536,
    RouteCompId = 42,
    NoAngle = 1000,
    HoldMs = 4000,
    HoldOnCarPlayMs = 90000,
    MaxManeuvers = 16,
    OutSlots = 16,
    OutRoom = 2048,
    SynEveryMs = 500,
    MaxSyns = 20,
};

// ---- iAP2 tunnel link state (zeroAck mode)
static const u8 Marker[6] = {0xff, 0x55, 0x02, 0x00, 0xee, 0x10};
static struct {
    bool on, synced, up, dead;
    bool identified, authAsked, authenticated, subscribed;
    bool markerPending;
    U synAt, syns, peerMost, peerMaxAcks;
    u8 sent, seen, mac[6];
    U rxLen, csmLen;
    u8 rx[8192], csm[8192];
    U outHead, outTail, outLen[OutSlots];
    u8 out[OutSlots][OutRoom];
} link;

// ---- route state & maneuver cache
struct Maneuver {
    bool used;
    U index;
    int type, drivingSide, exitAngle;
    char road[128];
};
static struct {
    bool activeSeen, turnByTurn;
    U activeAt;
    int routeState;
    int current;
    long distRemaining, distToManeuver;
    char far[32];                   // the distance to the turn as the phone writes it, with its unit; empty: only metres are known
    char app[64];
    Maneuver man[MaxManeuvers];
    bool hasLast;
    hud_turn last;
    U turnNumber;
} nav;

static u8 sumOf(const u8 *p, U n) {
    u8 s = 0;
    while (n--) s = (u8)(s - *p++);
    return s;
}
static U be16(const u8 *p) { return (U)p[0] << 8 | p[1]; }
static U be32(const u8 *p) { return (U)p[0] << 24 | (U)p[1] << 16 | (U)p[2] << 8 | p[3]; }
static int sbe16(const u8 *p) { return (int)(short)((unsigned short)(p[0] << 8 | p[1])); }

static void enqueue(const u8 *p, U n) {
    if (!n || n > OutRoom) return;
    if (link.outHead - link.outTail >= OutSlots) return;
    const U slot = link.outHead % OutSlots;
    memcpy(link.out[slot], p, n);
    link.outLen[slot] = n;
    link.outHead++;
}
static bool popOut(const u8 *&p, U &n) {
    if (link.outTail == link.outHead) return false;
    const U slot = link.outTail % OutSlots;
    p = link.out[slot];
    n = link.outLen[slot];
    link.outTail++;
    return true;
}
static void packet(U control, U session, const u8 *p, U n) {
    static u8 b[OutRoom];
    if (n + 10 > sizeof b) return;
    const U total = n ? n + 10 : 9;
    b[0] = 0xff; b[1] = 0x5a;
    b[2] = (u8)(total >> 8); b[3] = (u8)total;
    b[4] = (u8)control; b[5] = link.sent; b[6] = link.seen; b[7] = (u8)session;
    b[8] = sumOf(b, 8);
    if (n) { memcpy(b + 9, p, n); b[9 + n] = sumOf(p, n); }
    enqueue(b, total);
}
static void sendSyn(U nowMs) {
    // zeroAck mode: retransmitMs=0, ackMs=0, maxRetransmissions=0, maxAcks=0
    static const u8 wish[] = {1, 4, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 10, 0, 2, 11, 2, 1, 12, 1, 2};
    link.synAt = nowMs;
    link.syns++;
    packet(0x80, 0, wish, sizeof wish);
}

// ---- CSM message builder & parser
static struct Msg {
    u8 b[2000]; U n;
    void start(U id) { b[0] = b[1] = 0x40; b[4] = (u8)(id >> 8); b[5] = (u8)id; n = 6; }
    U open(U id) { const U at = n; if (n + 4 > sizeof b) return n; b[n + 2] = (u8)(id >> 8); b[n + 3] = (u8)id; n += 4; return at; }
    void shut(U at) { b[at] = (u8)((n - at) >> 8); b[at + 1] = (u8)(n - at); }
    void raw(U id, const void *p, U k) {
        if (n + 4 + k > sizeof b) return;
        const U at = open(id);
        if (k) memcpy(b + n, p, k);
        n += k; shut(at);
    }
    void flag(U id) { raw(id, 0, 0); }
    void one(U id, U v) { const u8 x = (u8)v; raw(id, &x, 1); }
    void two(U id, U v) { const u8 x[2] = {(u8)(v >> 8), (u8)v}; raw(id, x, 2); }
    void word(U id, const char *s) { U k = 0; while (s[k]) k++; raw(id, s, k + 1); }
    void send() {
        b[2] = (u8)(n >> 8); b[3] = (u8)n;
        const U most = link.peerMost && link.peerMost < 1500 ? link.peerMost : 1500;
        for (U at = 0; at < n;) {
            const U k = n - at < most ? n - at : most;
            link.sent = (u8)(link.sent + 1);
            packet(0x40, 10, b + at, k);
            at += k;
        }
    }
} msg;

struct Params {
    const u8 *p; U n, id, size; const u8 *at;
    bool next() {
        if (n < 4) return false;
        const U k = be16(p);
        if (k < 4 || k > n) return false;
        id = be16(p + 2); at = p + 4; size = k - 4;
        p += k; n -= k;
        return true;
    }
    U uval() const {
        U v = 0;
        if (!size || size > 4) return 0;
        for (U i = 0; i < size; i++) v = (v << 8) | at[i];
        return v;
    }
};

static bool routeActive(int s) { return s == 1 || s == 3 || s == 4 || s == 5 || s == 6; }
static void forgetRoute() {
    memset(nav.man, 0, sizeof nav.man);
    nav.routeState = 0;
    nav.current = -1;
    nav.distRemaining = -1;
    nav.distToManeuver = -1;
    nav.far[0] = 0;
    nav.activeSeen = false;
    nav.activeAt = 0;
}
static U routes, turns; static int stateTold, farTold;         // for the report: messages about the route and about turns, and the state that was told last
static bool wireless, retold;          // the wireless CarPlay component is told in the identification; it was told a second time
static void reset() {
    memset(&link, 0, sizeof link);
    const bool tbt = nav.turnByTurn;
    const U num = nav.turnNumber;
    memset(&nav, 0, sizeof nav);
    nav.turnByTurn = tbt;
    nav.turnNumber = num;
    nav.current = -1;
    nav.distRemaining = -1;
    nav.distToManeuver = -1;
}
// air: the session runs over Wi-Fi. The phone then wants the accessory to say so in its identification (see identify)
static void start(const u8 mac[6], U nowMs, bool air = false) {
    reset();
    memcpy(link.mac, mac, 6);
    wireless = air; retold = false; routes = turns = 0; stateTold = -2; farTold = -1;
    link.on = true;
    link.sent = 99;
    link.peerMost = 1500;
    link.markerPending = true;
    enqueue(Marker, sizeof Marker);
    sendSyn(nowMs);
    ihu_log(L"[guidance] iAP2 tunnel started");
}
static void setTurnByTurn(bool on) { nav.turnByTurn = on; }
static bool guiding(U nowMs) {
    if (routeActive(nav.routeState)) return true;
    if (!nav.activeSeen) return false;
    const U hold = nav.turnByTurn ? HoldOnCarPlayMs : HoldMs;
    return (U)(nowMs - nav.activeAt) < hold;
}
static bool active(U nowMs) { return guiding(nowMs); }
static void expire(U nowMs) {
    if (nav.activeSeen && !guiding(nowMs)) forgetRoute();
}
static void tick(U nowMs) {
    expire(nowMs);
    if (!link.on || link.up || link.dead) return;
    if ((U)(nowMs - link.synAt) >= SynEveryMs) {
        if (link.syns < MaxSyns) sendSyn(nowMs);
        else { link.dead = true; ihu_log(L"[guidance] iAP2 tunnel handshake timed out"); }
    }
}

static void identify() {
    static const u8 sends[] = {0xaa, 0x01, 0xaa, 0x03, 0x52, 0x00, 0x52, 0x03};
    static const u8 receives[] = {0xaa, 0x00, 0xaa, 0x02, 0xaa, 0x04, 0xaa, 0x05, 0x52, 0x01, 0x52, 0x02};
    static const char Name[] = "SensusCarPlay";
    msg.start(0x1d01);
    msg.word(0, Name); msg.word(1, Name); msg.word(2, Name);
    msg.word(3, "0123456"); msg.word(4, "1.0.0"); msg.word(5, "1.0");
    msg.raw(6, sends, sizeof sends);
    msg.raw(7, receives, sizeof receives);
    msg.one(8, 0); msg.two(9, 0);
    msg.word(12, "en"); msg.word(13, "en");
    U at = msg.open(17);
    msg.two(0, 0); msg.word(1, "blue"); msg.flag(2); msg.raw(3, link.mac, 6); msg.word(4, "blue"); msg.flag(5);
    msg.shut(at);
    // As bluetooth.h tells it over Bluetooth, where the same phone took it: a number of its own, a name, iAP2 and CarPlay go over it
    if (wireless) { at = msg.open(24); msg.two(0, 1); msg.word(1, Name); msg.flag(2); msg.flag(4); msg.shut(at); }
    at = msg.open(30);
    msg.two(0, RouteCompId); msg.word(1, "RouteGuidance");
    msg.two(2, 64); msg.two(4, 64); msg.two(6, 8);
    msg.shut(at);
    msg.send();
    ihu_log(L"[guidance] sent 0x1d01 identification, wireless component: %u", (U)wireless);
}
static void subscribe() {
    msg.start(0x5200);
    msg.two(0, RouteCompId); msg.flag(1); msg.flag(2);
    msg.send();
    link.subscribed = true;
    ihu_log(L"[guidance] subscribed to RouteGuidance (0x5200)");
}

static void copyStr(char *to, U room, const u8 *p, U n) {
    if (n && !p[n - 1]) n--;
    if (n >= room) n = room - 1;
    memcpy(to, p, n);
    to[n] = 0;
}
static bool sameStr(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}
static Maneuver *slotFor(U idx, bool create) {
    int empty = -1;
    for (U i = 0; i < MaxManeuvers; i++) {
        if (nav.man[i].used && nav.man[i].index == idx) return &nav.man[i];
        if (!nav.man[i].used && empty < 0) empty = (int)i;
    }
    if (!create) return 0;
    const U s = empty >= 0 ? (U)empty : (idx % MaxManeuvers);
    nav.man[s].used = true;
    nav.man[s].index = idx;
    nav.man[s].type = -1;
    nav.man[s].drivingSide = 0;
    nav.man[s].exitAngle = NoAngle;
    nav.man[s].road[0] = 0;
    return &nav.man[s];
}

static void handleNav(U id, const u8 *body, U len, U nowMs) {
    Params p = {body, len, 0, 0, 0};
    if (id == 0x5201) {
        int state = -1, cur = -1;
        long rem = -1, to = -1;
        int unit = -1;
        char app[64] = {}, text[24] = {};
        while (p.next()) {
            if (p.id == 1 && p.size >= 1 && p.size <= 4) state = (int)p.uval();
            else if (p.id == 7 && p.size >= 1 && p.size <= 4) rem = (long)p.uval();
            else if (p.id == 10 && p.size >= 1 && p.size <= 4) to = (long)p.uval();
            else if (p.id == 11 && p.size) copyStr(text, sizeof text, p.at, p.size);
            else if (p.id == 12 && p.size >= 1 && p.size <= 4) unit = (int)p.uval();
            else if (p.id == 13 && p.size >= 2) cur = (int)be16(p.at);
            else if (p.id == 19 && p.size) copyStr(app, sizeof app, p.at, p.size);
        }
        if (app[0] && !sameStr(app, nav.app)) {
            forgetRoute();
            copyStr(nav.app, sizeof nav.app, (const u8 *)app, (U)strlen(app));
        }
        if (state >= 0) nav.routeState = state;
        if (!routes++ || state != stateTold) { stateTold = state; ihu_log(L"[guidance] the route, message %u: state %d (-1: not said; 1 and 3 to 6: it guides)", routes, state); }
        if (routeActive(nav.routeState)) { nav.activeSeen = true; nav.activeAt = nowMs; }
        if (state == 0) return;
        if (cur >= 0) nav.current = cur;
        if (rem >= 0) nav.distRemaining = rem;
        if (to >= 0) nav.distToManeuver = to;
        // The phone writes the distance itself as its screen shows it, in miles and feet where the driver has chosen those; only the
        // unit comes as a number (after the branch hud-wired by alecmeelan). Without its words the metres are written, as before.
        if (to >= 0 || text[0]) {
            static const char *const units[] = {"km", "mi", "m", "yd", "ft"};
            const bool written = to && text[0] && unit >= 0 && unit < 5;
            nav.far[0] = 0;
            if (written) {
                U at = (U)strlen(text);
                memcpy(nav.far, text, at);
                nav.far[at++] = ' ';
                for (const char *u = units[unit]; *u; u++) nav.far[at++] = *u;
                nav.far[at] = 0;
            }
            if (farTold != (written ? unit : 9)) {
                farTold = written ? unit : 9;
                if (written) ihu_log(L"[guidance] the phone writes the distance itself, unit %d (0 km, 1 mi, 2 m, 3 yd, 4 ft)", unit);
                else ihu_log(L"[guidance] the phone gives the distance in metres only (its own words: %d, unit %d)", text[0] != 0, unit);
            }
        }
    } else {
        if (!turns++) ihu_log(L"[guidance] the first message about a turn");
        int idx = -1, type = -1, side = -1, angle = NoAngle;
        char road[128] = {};
        bool hasRoad = false;
        while (p.next()) {
            if (p.id == 1 && p.size >= 1 && p.size <= 4) idx = (int)p.uval();
            else if (p.id == 3 && p.size >= 1 && p.size <= 4) type = (int)p.uval();
            else if (p.id == 4 && p.size) { copyStr(road, sizeof road, p.at, p.size); hasRoad = true; }
            else if (p.id == 8 && p.size >= 1 && p.size <= 4) side = (int)p.uval();
            else if (p.id == 11 && p.size >= 2) angle = sbe16(p.at);
        }
        if (idx >= 0 && type >= 0) {
            Maneuver *m = slotFor((U)idx, true);
            m->type = type;
            m->drivingSide = side >= 0 ? side : 0;
            m->exitAngle = angle;
            if (hasRoad) copyStr(m->road, sizeof m->road, (const u8 *)road, (U)strlen(road));
        }
    }
}

static void handleMessage(const u8 *b, U n, U nowMs) {
    const U id = be16(b + 4);
    const u8 *body = b + 6;
    const U len = n - 6;
    Params p = {body, len, 0, 0, 0};
    if (id != 0x5201 && id != 0x5202) ihu_log(L"[guidance] iAP2 msg %x, %u bytes", id, n);
    if (id == 0x1d00) {
        identify();
    } else if (id == 0x1d02) {
        link.identified = true;
        ihu_log(L"[guidance] identified");
    } else if (id == 0x1d03) {
        U bad = 0;
        while (p.next()) if (p.id < 32) bad |= 1u << p.id;
        ihu_log(L"[guidance] identification rejected, fields %x", bad);
        // Over Wi-Fi a phone refused an identification without the wireless CarPlay component, naming field 24 (seen in a car, 2.0.10).
        // So that field is added, or left out if it was there, and it is told once more. Not a second time.
        if ((bad & 1u << 24) && !retold) { retold = true; wireless = !wireless; identify(); }
    } else if (id == 0xaa00) {
        // In a car the phone accepted the identification first and asked for the proof of the chip only then: the subscription had gone out in
        // between, and no route came (2.0.11). So what was asked before the proof does not count, and it is asked again after it.
        if (link.subscribed) ihu_log(L"[guidance] the proof is asked for after the subscription: it is sent again afterwards");
        link.subscribed = false;
        link.authAsked = true;
        const u8 *cert = 0;
        const U k = pairing::certificate(cert);
        if (!k) { link.dead = true; return; }
        msg.start(0xaa01); msg.raw(0, cert, k); msg.send();
    } else if (id == 0xaa02) {
        link.authAsked = true;
        static u8 proof[512];
        bool ok = false;
        while (!ok && p.next()) ok = !p.id;
        if (!ok || p.size != 20) {
            ihu_log(L"[guidance] MFi challenge size %u (expected 20)", ok ? p.size : 0);
            link.dead = true;
            return;
        }
        const U k = pairing::sign(p.at, proof, sizeof proof);
        if (!k) { link.dead = true; return; }
        msg.start(0xaa03); msg.raw(0, proof, k); msg.send();
    } else if (id == 0xaa04) {
        link.dead = true;
        ihu_log(L"[guidance] MFi authentication failed");
    } else if (id == 0xaa05) {
        link.authenticated = true;
        ihu_log(L"[guidance] MFi authenticated");
    } else if (id == 0x5201 || id == 0x5202) {
        handleNav(id, body, len, nowMs);
    }
    if (link.identified && (!link.authAsked || link.authenticated) && !link.subscribed) subscribe();
}

static void feedCsm(const u8 *p, U n, U nowMs) {
    if (n > sizeof link.csm - link.csmLen) {
        link.csmLen = 0;
        if (n > sizeof link.csm) return;
    }
    memcpy(link.csm + link.csmLen, p, n);
    link.csmLen += n;
    U at = 0;
    while (link.csmLen - at >= 6) {
        if (link.csm[at] != 0x40 || link.csm[at + 1] != 0x40) { at++; continue; }
        const U k = be16(link.csm + at + 2);
        if (k < 6) { at++; continue; }
        if (link.csmLen - at < k) break;
        handleMessage(link.csm + at, k, nowMs);
        at += k;
    }
    if (at) { memmove(link.csm, link.csm + at, link.csmLen - at); link.csmLen -= at; }
}

static void takeFrame(const u8 *b, U size, U nowMs) {
    const U control = b[4];
    const U seq = b[5];
    const U sess = b[7];
    const U n = size > 9 ? size - 10 : 0;
    const u8 *p = b + 9;
    if (control & 0x10) { ihu_log(L"[guidance] peer reset iAP2 link"); link.dead = true; return; }
    if (control & 0x80) {
        if (n >= 10 && p[0] == 1) {
            const U most = be16(p + 2);
            link.peerMost = most > 10 ? most - 10 : 1;
            link.peerMaxAcks = p[9];
            link.seen = (u8)seq;
            link.synced = true;
        }
        if (link.synced) packet(0x40, 0, 0, 0);
    }
    if ((control & 0x40) && !link.up && link.synced) {
        link.up = true;
        ihu_log(L"[guidance] iAP2 link up, max payload %u", link.peerMost);
    }
    if ((control & ~0x40u) || !n || !link.up) return;
    if ((u8)(seq - link.seen) != 1) {
        if (link.peerMaxAcks) packet(0x40, 0, 0, 0);
        return;
    }
    link.seen = (u8)seq;
    if (link.peerMaxAcks) packet(0x40, 0, 0, 0);
    if (sess == 10) feedCsm(p, n, nowMs);
}

static void feedIap(const u8 *p, U n, U nowMs) {
    while (link.on && !link.dead && n) {
        const U room = (U)sizeof link.rx - link.rxLen;
        const U k = n < room ? n : room;
        if (!k) { link.rxLen = 0; break; }
        memcpy(link.rx + link.rxLen, p, k);
        link.rxLen += k;
        p += k; n -= k;
        U at = 0;
        while (at < link.rxLen) {
            const u8 *b = link.rx + at;
            const U left = link.rxLen - at;
            U same = 0;
            while (same < sizeof Marker && same < left && b[same] == Marker[same]) same++;
            if (same == sizeof Marker) { at += same; link.markerPending = false; continue; }
            if (same == left && link.markerPending) break;
            if (b[0] != 0xff || b[1] != 0x5a) { at++; continue; }
            if (left < 9) break;
            const U size = be16(b + 2);
            if (sumOf(b, 9) || size < 9 || size > 4096) { at++; continue; }
            if (left < size) break;
            if (size == 9 || !sumOf(b + 9, size - 9)) {
                link.markerPending = false;
                takeFrame(b, size, nowMs);
            }
            at += size;
        }
        if (at) { memmove(link.rx, link.rx + at, link.rxLen - at); link.rxLen -= at; }
    }
}

// Stream 130 packages: 32-byte header (BE size at +0, BE type at +16), payload follows.
static bool feedComm(u8 *plain, U &pn, U nowMs) {
    U at = 0;
    while (pn - at >= PkgHeader) {
        const U pkgSize = be32(plain + at);
        if (pkgSize < PkgHeader || pkgSize > MaxPkg) return false;
        if (pn - at < pkgSize) break;
        if (be32(plain + at + 16) == PkgComm && pkgSize > PkgHeader)
            feedIap(plain + at + PkgHeader, pkgSize - PkgHeader, nowMs);
        at += pkgSize;
    }
    if (at) { memmove(plain, plain + at, pn - at); pn -= at; }
    return true;
}

// ---- mapping to DIMManager hud_turn
static int mapSign(hud_turn &t, int type, int drivingSide, int exitAngle, char *label, U labelRoom) {
    t.symbol = 1; t.direction = 0; t.keep_left = 0; t.link = 19; t.plot = 1; t.route = 0;
    label[0] = 0;
    const bool leftHand = drivingSide == 1;
    switch (type) {
    case 0: case 3: case 5: case 11: case 16: case 17: case 51: break;
    case 15: t.symbol = 256; break;                         // ferry
    case 1: case 20: t.direction = 6; break;                // left
    case 2: case 21: t.direction = 2; break;                // right
    case 47: t.direction = 5; break;                        // sharp left
    case 48: t.direction = 3; break;                        // sharp right
    case 49: t.direction = 7; break;                        // slight left
    case 50: t.direction = 1; break;                        // slight right
    case 13: case 22: case 52: t.symbol = 4; t.plot = 20; t.direction = 7; break;  // fork/keep/exit left
    case 8: case 14: case 23: case 53: t.symbol = 4; t.plot = 20; t.direction = 1; break; // fork/keep/exit right
    case 9: copyStr(label, labelRoom, (const u8 *)"Merge", 5); break;
    case 4: case 18: case 26: t.symbol = 2; t.keep_left = leftHand ? 1 : 0; return 1; // U-turn
    case 10: case 12: case 24: case 25: case 27: t.symbol = 64; t.link = 1; break;    // arrive
    case 6: case 7: case 19:
    default:
        if (type == 6 || type == 7 || type == 19 || (type >= 28 && type <= 46)) {
            int b = 0;
            if (exitAngle >= -180 && exitAngle <= 180) {
                b = ((exitAngle % 360) + 360) % 360;
            } else if (type == 19) {
                b = 180;
            } else if (type >= 28 && type <= 46) {
                const int n = type - 27;
                const int rh = 90 - (n - 1) * 90;
                const int clamped = rh < -160 ? -160 : rh;
                b = ((clamped % 360) + 360) % 360;
                if (leftHand && b) b = 360 - b;
            }
            t.symbol = 16; t.plot = 12; t.keep_left = leftHand ? 1 : 0;
            t.direction = (2 * b + 45) / 90 % 8;
            t.route = (b + 15) / 30 % 12;
            if (type >= 28 && type <= 46) {
                const int n = type - 27;
                char tmp[32] = "Roundabout, exit ";
                U at = 17;
                if (n >= 10) tmp[at++] = (char)('0' + n / 10);
                tmp[at++] = (char)('0' + n % 10);
                tmp[at] = 0;
                copyStr(label, labelRoom, (const u8 *)tmp, at);
            } else {
                copyStr(label, labelRoom, (const u8 *)"Roundabout", 10);
            }
            return 1;
        }
        return 0;
    }
    t.route = t.direction * 2;
    return 1;
}

static void appendDec(char *to, U &at, U room, U v) {
    char d[12]; U k = 0;
    do d[k++] = (char)('0' + v % 10); while (v /= 10);
    while (k && at + 1 < room) to[at++] = d[--k];
}
static void formatFar(long metres, char *out, U room) {
    U at = 0;
    out[0] = 0;
    if (metres < 0 || room < 8) return;
    if (metres < 1000) {
        const long rounded = metres < 50 ? (metres + 2) / 5 * 5 : (metres + 5) / 10 * 10;
        if (rounded < 1000) {
            appendDec(out, at, room, (U)rounded);
            if (at + 2 < room) { out[at++] = ' '; out[at++] = 'm'; }
            out[at] = 0;
            return;
        }
        metres = 1000;
    }
    if (metres < 10000) {
        const U tenths = (U)((metres + 50) / 100);
        appendDec(out, at, room, tenths / 10);
        if (at + 2 < room) { out[at++] = '.'; out[at++] = (char)('0' + tenths % 10); }
    } else {
        appendDec(out, at, room, (U)((metres + 500) / 1000));
    }
    if (at + 3 < room) { out[at++] = ' '; out[at++] = 'k'; out[at++] = 'm'; }
    out[at] = 0;
}

static void utf8To16(hud_char *to, U cap, const char *s) {
    U o = 0;
    const u8 *p = (const u8 *)s;
    while (*p && o + 1 < cap) {
        U cp = 0;
        const u8 c = *p++;
        if (c < 0x80) cp = c;
        else if ((c & 0xe0) == 0xc0 && (p[0] & 0xc0) == 0x80) { cp = (U)(c & 0x1f) << 6 | (p[0] & 0x3f); p++; }
        else if ((c & 0xf0) == 0xe0 && (p[0] & 0xc0) == 0x80 && (p[1] & 0xc0) == 0x80) { cp = (U)(c & 0x0f) << 12 | (U)(p[0] & 0x3f) << 6 | (p[1] & 0x3f); p += 2; }
        else if ((c & 0xf8) == 0xf0 && (p[0] & 0xc0) == 0x80 && (p[1] & 0xc0) == 0x80 && (p[2] & 0xc0) == 0x80) { p += 3; cp = '?'; }
        else cp = '?';
        to[o++] = (hud_char)cp;
    }
    while (o < cap) to[o++] = 0;
}

static void fillTurn(hud_turn &t, bool enabled, U nowMs) {
    memset(&t, 0, sizeof t);
    expire(nowMs);
    if (!enabled || !guiding(nowMs)) return;
    t.active = 1;
    Maneuver *m = nav.current >= 0 ? slotFor((U)nav.current, false) : 0;
    char label[64] = {}, far[32] = {}, road[128] = {}, line[256] = {};
    if (m && m->type >= 0) {
        t.arrow = mapSign(t, m->type, m->drivingSide, m->exitAngle, label, sizeof label);
        if (!t.arrow) { t.symbol = t.direction = t.keep_left = t.link = t.plot = t.route = 0; }
        copyStr(road, sizeof road, (const u8 *)m->road, (U)strlen(m->road));
    }
    if (nav.far[0]) copyStr(far, sizeof far, (const u8 *)nav.far, (U)strlen(nav.far));
    else formatFar(nav.distToManeuver, far, sizeof far);
    U at = 0;
    auto add = [&](const char *s) {
        if (!s[0]) return;
        if (at && at + 1 < sizeof line) line[at++] = ' ';
        for (U i = 0; s[i] && at + 1 < sizeof line; i++) line[at++] = s[i];
    };
    add(label); add(far); add(road);
    line[at] = 0;
    utf8To16(t.label, 32, label);
    utf8To16(t.far, 32, far);
    utf8To16(t.road, 64, road);
    utf8To16(t.line, 128, line);
    const unsigned arrowBytes = (unsigned)(sizeof t.arrow + sizeof t.symbol + sizeof t.direction + sizeof t.keep_left +
                                           sizeof t.link + sizeof t.plot + sizeof t.route + sizeof t.lanes + sizeof t.lanes_left +
                                           sizeof t.open + sizeof t.take + sizeof t.best);
    if (!nav.hasLast || memcmp(&t.arrow, &nav.last.arrow, arrowBytes)) {
        nav.turnNumber++;
        if (!nav.turnNumber) nav.turnNumber = 1;
        nav.last = t;
        nav.hasLast = true;
    }
    t.turn = nav.turnNumber;
}
}
