// Unit tests for src/guidance.h: stream 130 "comm" framing, iAP2 tunnel handshake (with and without MFi),
// 0x5201/0x5202 decoding, Cyrillic UTF-8->UTF-16 conversion, distance formatting, maneuver mapping,
// transient routeState=0 hold window, turn numbering, and disabled toggle behavior.
#define TEST
#include <ihu/ihu.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using u8 = unsigned char;
void ihu_log(const wchar_t *, ...) {}

namespace pairing {
static unsigned certCalls, signCalls;
unsigned certificate(const u8 *&at) {
    static const u8 fakeCert[16] = {0x30, 0x0e, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
    certCalls++;
    at = fakeCert;
    return sizeof fakeCert;
}
unsigned sign(const u8 digest[20], u8 *to, unsigned room) {
    assert(digest && room >= 32);
    signCalls++;
    memset(to, 0xaa, 32);
    return 32;
}
}

#include "../src/guidance.h"

using Bytes = std::vector<u8>;

static u8 cksum(const u8 *p, size_t n) {
    u8 s = 0;
    while (n--) s = (u8)(s - *p++);
    return s;
}
static Bytes makeFrame(u8 control, u8 seq, u8 ack, u8 sess, const Bytes &payload) {
    size_t total = payload.empty() ? 9 : payload.size() + 10;
    Bytes b(9);
    b[0] = 0xff; b[1] = 0x5a;
    b[2] = (u8)(total >> 8); b[3] = (u8)total;
    b[4] = control; b[5] = seq; b[6] = ack; b[7] = sess;
    b[8] = cksum(b.data(), 8);
    if (!payload.empty()) {
        b.insert(b.end(), payload.begin(), payload.end());
        b.push_back(cksum(payload.data(), payload.size()));
    }
    return b;
}
static Bytes makeComm(const Bytes &payload, uint32_t kind = 0x636f6d6du) {
    size_t total = 32 + payload.size();
    Bytes b(32, 0);
    b[0] = (u8)(total >> 24); b[1] = (u8)(total >> 16); b[2] = (u8)(total >> 8); b[3] = (u8)total;
    b[16] = (u8)(kind >> 24); b[17] = (u8)(kind >> 16); b[18] = (u8)(kind >> 8); b[19] = (u8)kind;
    b.insert(b.end(), payload.begin(), payload.end());
    return b;
}
static void addParam(Bytes &body, uint16_t id, const Bytes &val) {
    uint16_t len = (uint16_t)(4 + val.size());
    body.push_back((u8)(len >> 8)); body.push_back((u8)len);
    body.push_back((u8)(id >> 8)); body.push_back((u8)id);
    body.insert(body.end(), val.begin(), val.end());
}
static void addU8(Bytes &b, uint16_t id, u8 v) { addParam(b, id, {v}); }
static void addU16(Bytes &b, uint16_t id, uint16_t v) { addParam(b, id, {(u8)(v >> 8), (u8)v}); }
static void addU32(Bytes &b, uint16_t id, uint32_t v) {
    addParam(b, id, {(u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v});
}
static void addStr(Bytes &b, uint16_t id, const char *s) {
    Bytes v(s, s + strlen(s) + 1);
    addParam(b, id, v);
}
static Bytes makeMsg(uint16_t id, const Bytes &body) {
    uint16_t total = (uint16_t)(6 + body.size());
    Bytes m = {0x40, 0x40, (u8)(total >> 8), (u8)total, (u8)(id >> 8), (u8)id};
    m.insert(m.end(), body.begin(), body.end());
    return m;
}
static std::vector<uint16_t> drainIds() {
    std::vector<uint16_t> ids;
    const u8 *p = 0; unsigned n = 0;
    while (guidance::popOut(p, n)) {
        if (n >= 16 && p[0] == 0xff && p[1] == 0x5a && p[7] == 10 && p[9] == 0x40 && p[10] == 0x40) {
            ids.push_back((uint16_t)(p[13] << 8 | p[14]));
        }
    }
    return ids;
}
// The messages that go out, whole: 40 40, length, id, then the fields
static std::vector<Bytes> drainMsgs() {
    std::vector<Bytes> all;
    const u8 *p = 0; unsigned n = 0;
    while (guidance::popOut(p, n)) {
        if (n >= 16 && p[0] == 0xff && p[1] == 0x5a && p[7] == 10 && p[9] == 0x40 && p[10] == 0x40) {
            const unsigned k = (unsigned)(p[11] << 8 | p[12]);
            assert(9 + k <= n);
            all.push_back(Bytes(p + 9, p + 9 + k));
        }
    }
    return all;
}
static bool hasField(const Bytes &m, unsigned id) {
    for (size_t i = 6; i + 4 <= m.size();) {
        const unsigned k = (unsigned)(m[i] << 8 | m[i + 1]);
        assert(k >= 4 && i + k <= m.size());
        if ((unsigned)(m[i + 2] << 8 | m[i + 3]) == id) return true;
        i += k;
    }
    return false;
}
static std::u16string toU16(const hud_char *s) {
    std::u16string out;
    while (*s) out.push_back((char16_t)*s++);
    return out;
}
static void feedPkg(const Bytes &pkg, unsigned nowMs) {
    u8 buf[16384];
    assert(pkg.size() <= sizeof buf);
    memcpy(buf, pkg.data(), pkg.size());
    unsigned pn = (unsigned)pkg.size();
    assert(guidance::feedComm(buf, pn, nowMs));
    assert(pn == 0);
}

static void testCommFraming() {
    static const u8 mac[6] = {2, 1, 2, 3, 4, 5};
    guidance::start(mac, 100);
    // Oversized package rejected
    u8 bad[32] = {};
    bad[0] = 0x00; bad[1] = 0x02; bad[2] = 0x00; bad[3] = 0x00;
    unsigned pn = 32;
    assert(!guidance::feedComm(bad, pn, 100));
    // Too small package rejected
    memset(bad, 0, sizeof bad); bad[3] = 16; pn = 32;
    assert(!guidance::feedComm(bad, pn, 100));
    // Non-"comm" package ignored cleanly
    feedPkg(makeComm({1, 2, 3, 4}, 0x61766363u), 100);
    // Chunked "comm" package carrying peer SYN + ACK
    Bytes peerSyn = makeFrame(0x80, 10, 99, 0, {1, 4, 0x08, 0x00, 0, 0, 0, 0, 0, 0, 10, 0, 2});
    Bytes peerAck = makeFrame(0x40, 10, 99, 0, {});
    Bytes stream;
    Bytes c1 = makeComm(peerSyn);
    Bytes c2 = makeComm(peerAck);
    stream.insert(stream.end(), c1.begin(), c1.end());
    stream.insert(stream.end(), c2.begin(), c2.end());
    u8 buf[4096];
    unsigned len = 0;
    size_t mid = c1.size() / 2;
    memcpy(buf, stream.data(), mid);
    len = (unsigned)mid;
    assert(guidance::feedComm(buf, len, 110));
    assert(len == mid);
    memcpy(buf + len, stream.data() + mid, stream.size() - mid);
    len += (unsigned)(stream.size() - mid);
    assert(guidance::feedComm(buf, len, 115));
    assert(len == 0);
    assert(guidance::link.up);
}

static void testHandshake(bool withMfi) {
    pairing::certCalls = pairing::signCalls = 0;
    static const u8 mac[6] = {2, 0xaa, 0xbb, 0xcc, 0xdd, 0xee};
    guidance::start(mac, 1000);
    const u8 *p = 0; unsigned n = 0;
    assert(guidance::popOut(p, n) && n == 6 && !memcmp(p, guidance::Marker, 6));
    assert(guidance::popOut(p, n) && n >= 9 && p[0] == 0xff && p[1] == 0x5a && (p[4] & 0x80));
    assert(!guidance::popOut(p, n));

    // Peer marker + SYN + ACK
    Bytes synPayload = {1, 4, 0x08, 0x00, 0, 0, 0, 0, 0, 0, 10, 0, 2};
    Bytes f = makeFrame(0x80, 50, 99, 0, synPayload);
    Bytes ack = makeFrame(0x40, 50, 99, 0, {});
    Bytes init(guidance::Marker, guidance::Marker + 6);
    init.insert(init.end(), f.begin(), f.end());
    init.insert(init.end(), ack.begin(), ack.end());
    feedPkg(makeComm(init), 1010);
    assert(guidance::link.up);
    assert(drainIds().empty());

    u8 seq = 51;
    // StartIdentification
    feedPkg(makeComm(makeFrame(0x40, seq++, 99, 10, makeMsg(0x1d00, {}))), 1020);
    auto ids = drainIds();
    assert(ids.size() == 1 && ids[0] == 0x1d01);

    if (withMfi) {
        // RequestCertificate
        feedPkg(makeComm(makeFrame(0x40, seq++, 100, 10, makeMsg(0xaa00, {}))), 1030);
        ids = drainIds();
        assert(ids.size() == 1 && ids[0] == 0xaa01 && pairing::certCalls == 1);
        // IdentificationAccepted before auth finishes: must NOT subscribe yet
        feedPkg(makeComm(makeFrame(0x40, seq++, 101, 10, makeMsg(0x1d02, {}))), 1040);
        ids = drainIds();
        assert(ids.empty());
        // RequestChallengeResponse (20-byte SHA-1 digest)
        Bytes ch;
        addParam(ch, 0, Bytes(20, 0x42));
        feedPkg(makeComm(makeFrame(0x40, seq++, 101, 10, makeMsg(0xaa02, ch))), 1050);
        ids = drainIds();
        assert(ids.size() == 1 && ids[0] == 0xaa03 && pairing::signCalls == 1);
        // AuthenticationSucceeded -> now subscribes to 0x5200
        feedPkg(makeComm(makeFrame(0x40, seq++, 102, 10, makeMsg(0xaa05, {}))), 1060);
        ids = drainIds();
        assert(ids.size() == 1 && ids[0] == 0x5200);
    } else {
        // No MFi requested -> subscribes immediately upon 0x1d02
        feedPkg(makeComm(makeFrame(0x40, seq++, 100, 10, makeMsg(0x1d02, {}))), 1030);
        ids = drainIds();
        assert(ids.size() == 1 && ids[0] == 0x5200);
        assert(pairing::certCalls == 0 && pairing::signCalls == 0);
    }
}

static void feedNavMsg(u8 &seq, uint16_t id, const Bytes &body, unsigned nowMs) {
    feedPkg(makeComm(makeFrame(0x40, seq++, 102, 10, makeMsg(id, body))), nowMs);
}

static void testGuidanceDecoding() {
    testHandshake(false);
    u8 seq = 53;
    hud_turn t;

    // Disabled toggle -> active = 0
    Bytes r1; addU8(r1, 1, 1); addU32(r1, 10, 45); addU16(r1, 13, 0); addStr(r1, 19, "Yandex");
    feedNavMsg(seq, 0x5201, r1, 2000);
    Bytes m0; addU16(m0, 1, 0); addU8(m0, 3, 1); addStr(m0, 4, "\xd0\xa2\xd0\xb2\xd0\xb5\xd1\x80\xd1\x81\xd0\xba\xd0\xb0\xd1\x8f"); // Тверская
    feedNavMsg(seq, 0x5202, m0, 2000);

    guidance::fillTurn(t, false, 2000);
    assert(t.active == 0);

    // Enabled -> left turn, 45 m, Cyrillic street name
    guidance::fillTurn(t, true, 2000);
    assert(t.active == 1 && t.arrow == 1 && t.symbol == 1 && t.direction == 6 && t.route == 12);
    unsigned turn1 = t.turn;
    assert(turn1 > 0);
    assert(toU16(t.far) == u"45 m");
    assert(toU16(t.road) == u"Тверская");
    assert(toU16(t.line) == u"45 m Тверская");

    // Distance update only -> turn number must NOT change
    Bytes r2; addU8(r2, 1, 1); addU32(r2, 10, 998); addU16(r2, 13, 0);
    feedNavMsg(seq, 0x5201, r2, 2100);
    guidance::fillTurn(t, true, 2100);
    assert(t.turn == turn1 && toU16(t.far) == u"1.0 km");

    // The phone's own words for the distance, with its unit: they are written as they are; without them the metres again
    Bytes rMi; addU8(rMi, 1, 1); addU32(rMi, 10, 483); addStr(rMi, 11, "0.3"); addU8(rMi, 12, 1); addU16(rMi, 13, 0);
    feedNavMsg(seq, 0x5201, rMi, 2150);
    guidance::fillTurn(t, true, 2150);
    assert(t.turn == turn1 && toU16(t.far) == u"0.3 mi" && toU16(t.line) == u"0.3 mi Тверская");
    Bytes rFt; addU8(rFt, 1, 1); addU32(rFt, 10, 61); addStr(rFt, 11, "200"); addU8(rFt, 12, 4); addU16(rFt, 13, 0);
    feedNavMsg(seq, 0x5201, rFt, 2160);
    guidance::fillTurn(t, true, 2160);
    assert(toU16(t.far) == u"200 ft");
    Bytes rOdd; addU8(rOdd, 1, 1); addU32(rOdd, 10, 61); addStr(rOdd, 11, "200"); addU8(rOdd, 12, 7); addU16(rOdd, 13, 0);   // a unit that is not known
    feedNavMsg(seq, 0x5201, rOdd, 2170);
    guidance::fillTurn(t, true, 2170);
    assert(toU16(t.far) == u"60 m");
    Bytes rNone; addU8(rNone, 1, 1); addU16(rNone, 13, 0);                                                                  // nothing about the distance: it stays
    feedNavMsg(seq, 0x5201, rOdd, 2175); feedNavMsg(seq, 0x5201, rFt, 2180); feedNavMsg(seq, 0x5201, rNone, 2185);
    guidance::fillTurn(t, true, 2185);
    assert(toU16(t.far) == u"200 ft");
    feedNavMsg(seq, 0x5201, r2, 2190);
    guidance::fillTurn(t, true, 2190);
    assert(t.turn == turn1 && toU16(t.far) == u"1.0 km");

    // Roundabout exit 2 with explicit angle -> turn number increments
    Bytes m1; addU16(m1, 1, 1); addU8(m1, 3, 29); addU8(m1, 8, 0); addU16(m1, 11, (uint16_t)(int16_t)-90);
    feedNavMsg(seq, 0x5202, m1, 2200);
    Bytes r3; addU8(r3, 1, 1); addU32(r3, 10, 2340); addU16(r3, 13, 1);
    feedNavMsg(seq, 0x5201, r3, 2200);
    guidance::fillTurn(t, true, 2200);
    assert(t.turn > turn1 && t.symbol == 16 && t.plot == 12 && t.direction == 6 && t.route == 9 && t.keep_left == 0);
    assert(toU16(t.label) == u"Roundabout, exit 2");
    assert(toU16(t.far) == u"2.3 km");
    assert(toU16(t.line) == u"Roundabout, exit 2 2.3 km");

    // Distance >= 10 km -> integer km
    Bytes r4; addU8(r4, 1, 1); addU32(r4, 10, 15400); addU16(r4, 13, 1);
    feedNavMsg(seq, 0x5201, r4, 2300);
    guidance::fillTurn(t, true, 2300);
    assert(toU16(t.far) == u"15 km");

    // Other maneuver mappings
    char label[64];
    assert(guidance::mapSign(t, 0, 0, 1000, label, sizeof label) && t.symbol == 1 && t.direction == 0 && t.route == 0);
    assert(guidance::mapSign(t, 2, 0, 1000, label, sizeof label) && t.symbol == 1 && t.direction == 2 && t.route == 4);
    assert(guidance::mapSign(t, 49, 0, 1000, label, sizeof label) && t.symbol == 1 && t.direction == 7 && t.route == 14);
    assert(guidance::mapSign(t, 48, 0, 1000, label, sizeof label) && t.symbol == 1 && t.direction == 3 && t.route == 6);
    assert(guidance::mapSign(t, 4, 0, 1000, label, sizeof label) && t.symbol == 2 && t.keep_left == 0);
    assert(guidance::mapSign(t, 4, 1, 1000, label, sizeof label) && t.symbol == 2 && t.keep_left == 1);
    assert(guidance::mapSign(t, 13, 0, 1000, label, sizeof label) && t.symbol == 4 && t.plot == 20 && t.direction == 7);
    assert(guidance::mapSign(t, 8, 0, 1000, label, sizeof label) && t.symbol == 4 && t.plot == 20 && t.direction == 1);
    assert(guidance::mapSign(t, 15, 0, 1000, label, sizeof label) && t.symbol == 256);
    assert(guidance::mapSign(t, 10, 0, 1000, label, sizeof label) && t.symbol == 64 && t.link == 1);
    assert(guidance::mapSign(t, 9, 0, 1000, label, sizeof label) && !strcmp(label, "Merge"));
    // Roundabout without exitAngle (LHD exit 1 -> left = 270 deg)
    assert(guidance::mapSign(t, 28, 1, 1000, label, sizeof label) && t.symbol == 16 && t.keep_left == 1 && t.direction == 6 && t.route == 9);

    // Transient routeState=0 hold: 4 s without CarPlay TBT, 90 s with CarPlay TBT
    Bytes rZero; addU8(rZero, 1, 0);
    guidance::setTurnByTurn(false);
    feedNavMsg(seq, 0x5201, rZero, 2400);
    guidance::fillTurn(t, true, 5000);
    assert(t.active == 1);
    guidance::fillTurn(t, true, 7000);
    assert(t.active == 0);

    // Re-activate with CarPlay TBT on
    guidance::setTurnByTurn(true);
    feedNavMsg(seq, 0x5201, r3, 8000);
    feedNavMsg(seq, 0x5201, rZero, 8100);
    guidance::fillTurn(t, true, 50000);
    assert(t.active == 1);
    guidance::fillTurn(t, true, 99000);
    assert(t.active == 0);

    // App switch clears old route
    feedNavMsg(seq, 0x5201, r1, 100000);
    Bytes otherApp; addU8(otherApp, 1, 0); addStr(otherApp, 19, "AppleMaps");
    feedNavMsg(seq, 0x5201, otherApp, 100100);
    guidance::fillTurn(t, true, 100200);
    assert(t.active == 0);
}

// Over Wi-Fi the identification has the wireless CarPlay component (field 24). A phone that refuses, naming that field, is told once
// more the other way, and not a third time; another refusal changes nothing.
static void linkUp(bool air) {
    static const u8 mac[6] = {2, 0xaa, 0xbb, 0xcc, 0xdd, 0xee};
    guidance::start(mac, 1000, air);
    const u8 *p = 0; unsigned n = 0;
    while (guidance::popOut(p, n)) {}
    Bytes synPayload = {1, 4, 0x08, 0x00, 0, 0, 0, 0, 0, 0, 10, 0, 2};
    Bytes init(guidance::Marker, guidance::Marker + 6), f = makeFrame(0x80, 50, 99, 0, synPayload), ack = makeFrame(0x40, 50, 99, 0, {});
    init.insert(init.end(), f.begin(), f.end()); init.insert(init.end(), ack.begin(), ack.end());
    feedPkg(makeComm(init), 1010);
    assert(guidance::link.up && drainIds().empty());
}
static void testWirelessIdentification() {
    u8 seq = 51;
    linkUp(false);
    feedPkg(makeComm(makeFrame(0x40, seq++, 99, 10, makeMsg(0x1d00, {}))), 1020);
    auto m = drainMsgs();
    assert(m.size() == 1 && m[0][4] == 0x1d && m[0][5] == 0x01 && hasField(m[0], 17) && hasField(m[0], 30) && !hasField(m[0], 24));
    // as the phone in the car answered: 1d03, one empty field with the number 24
    feedPkg(makeComm(makeFrame(0x40, seq++, 100, 10, makeMsg(0x1d03, {0, 4, 0, 24}))), 1030);
    m = drainMsgs();
    assert(m.size() == 1 && m[0][5] == 0x01 && hasField(m[0], 24) && hasField(m[0], 17) && hasField(m[0], 30));
    feedPkg(makeComm(makeFrame(0x40, seq++, 101, 10, makeMsg(0x1d03, {0, 4, 0, 24}))), 1040);
    assert(drainMsgs().empty());
    feedPkg(makeComm(makeFrame(0x40, seq++, 101, 10, makeMsg(0x1d02, {}))), 1050);
    assert(guidance::link.identified);

    seq = 51; linkUp(true);
    feedPkg(makeComm(makeFrame(0x40, seq++, 99, 10, makeMsg(0x1d00, {}))), 1020);
    m = drainMsgs();
    assert(m.size() == 1 && hasField(m[0], 24) && hasField(m[0], 17) && hasField(m[0], 30));
    feedPkg(makeComm(makeFrame(0x40, seq++, 100, 10, makeMsg(0x1d03, {0, 4, 0, 30}))), 1030);     // another field: nothing is guessed
    assert(drainMsgs().empty());
    seq = 51; linkUp(true);
    feedPkg(makeComm(makeFrame(0x40, seq++, 99, 10, makeMsg(0x1d00, {}))), 1020); drainMsgs();
    feedPkg(makeComm(makeFrame(0x40, seq++, 100, 10, makeMsg(0x1d03, {0, 4, 0, 24}))), 1030);
    m = drainMsgs();
    assert(m.size() == 1 && !hasField(m[0], 24));
}

// As in a car: the identification is accepted, and the proof of the chip is asked for only after that. The subscription that went out in
// between is sent once more when the proof is taken, and not a third time.
static void testSubscribeAfterProof() {
    u8 seq = 51;
    linkUp(true);
    feedPkg(makeComm(makeFrame(0x40, seq++, 99, 10, makeMsg(0x1d00, {}))), 1020); drainMsgs();
    feedPkg(makeComm(makeFrame(0x40, seq++, 100, 10, makeMsg(0x1d02, {}))), 1030);
    auto ids = drainIds();
    assert(ids.size() == 1 && ids[0] == 0x5200);
    feedPkg(makeComm(makeFrame(0x40, seq++, 101, 10, makeMsg(0xaa00, {}))), 1040);
    ids = drainIds();
    assert(ids.size() == 1 && ids[0] == 0xaa01 && !guidance::link.subscribed);
    Bytes q = {0, 24, 0, 0}; for (int i = 0; i < 20; i++) q.push_back((u8)i);
    feedPkg(makeComm(makeFrame(0x40, seq++, 102, 10, makeMsg(0xaa02, q))), 1050);
    ids = drainIds();
    assert(ids.size() == 1 && ids[0] == 0xaa03);
    feedPkg(makeComm(makeFrame(0x40, seq++, 103, 10, makeMsg(0xaa05, {}))), 1060);
    ids = drainIds();
    assert(ids.size() == 1 && ids[0] == 0x5200 && guidance::link.subscribed);
    feedPkg(makeComm(makeFrame(0x40, seq++, 104, 10, makeMsg(0x4e09, {}))), 1070);
    assert(drainIds().empty());
}

int main() {
    testCommFraming();
    testHandshake(true);
    testWirelessIdentification();
    testSubscribeAfterProof();
    testGuidanceDecoding();
    puts("OK");
    return 0;
}
