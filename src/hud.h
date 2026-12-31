#pragma once
// Loads SensusCarPlayHud.dll into the car's DIMManager.exe when the user enables Cluster & HUD guidance
// and active route guidance arrives, then feeds hud_turn updates over shared memory.
//
// Ported from SensusAndroidAutoPlus (src/hud.c) by aaayd (GPL-3.0).
// Unlike AA+, loading is NOT blocked when GetHeadUpDisplay() reports 0, so cars without a physical
// windshield HUD still receive the native bottom Turn-by-Turn bar on the driver display.
namespace hud {
static volatile int over, live, hold;
static const wchar_t *baseDir, *appDir;
static hud_share *share;
static hud_turn told;

static void markerPath(wchar_t *out) { wsprintfW(out, L"%sdata\\hud-try", baseDir); }
static void mark(bool on) {
    wchar_t w[320];
    markerPath(w);
    if (!on) { DeleteFileW(w); return; }
    boot::put(w, 1);
}
static void begin(const wchar_t *base, const wchar_t *app) {
    baseDir = base;
    appDir = app;
    over = live = hold = 0;
    share = 0;
    memset(&told, 0, sizeof told);
    wchar_t w[320];
    markerPath(w);
    if (boot::there(w)) {
        hold = 1;
        ihu_log(L"[hud] the last run ended badly with guidance: left off until toggled again");
    }
}
static void tell(const hud_turn &t) {
    if (!share) return;
    if (memcmp(&told, &t, sizeof told)) {
        const hud_u32 q = share->seq | 1u;
        __atomic_store_n(&share->seq, q, __ATOMIC_RELAXED);
        __atomic_thread_fence(__ATOMIC_SEQ_CST);
        memcpy(&share->turn, &t, sizeof t);
        __atomic_store_n(&share->seq, q + 1u, __ATOMIC_RELEASE);
        told = t;
    }
    __atomic_store_n(&share->app_beat, share->app_beat + 1u, __ATOMIC_RELEASE);
}

#ifndef TEST
static int fitted() {
    static unsigned room[64];
    static void *(*make)(void *);
    static unsigned char (*ask)(void *);
    static void (*drop)(void *);
    static bool looked;
    if (!looked) {
        looked = true;
        HANDLE as = LoadLibraryW(L"AppSettingLib.dll");
        if (as) {
            *(void **)&make = GetProcAddressW(as, L"??0APS_SystemSetting@@QAA@XZ");
            *(void **)&ask = GetProcAddressW(as, L"?GetHeadUpDisplay@APS_SharedMemoryCarConfigGetter@@QAAEXZ");
            *(void **)&drop = GetProcAddressW(as, L"??1APS_SystemSetting@@UAA@XZ");
        }
    }
    if (!make || !ask || !drop) return -1;
    make(room);
    const int k = ask(room) & 0xff;
    drop(room);
    return k;
}
static DWORD findDimManager() {
    HANDLE tool = LoadLibraryW(L"toolhelp.dll");
    if (!tool) return 0;
    auto snap = (HANDLE (*)(DWORD, DWORD))GetProcAddressW(tool, L"CreateToolhelp32Snapshot");
    auto done = (BOOL (*)(HANDLE))GetProcAddressW(tool, L"CloseToolhelp32Snapshot");
    auto first = (BOOL (*)(HANDLE, void *))GetProcAddressW(tool, L"Process32First");
    auto next = (BOOL (*)(HANDLE, void *))GetProcAddressW(tool, L"Process32Next");
    if (!snap || !done || !first || !next) return 0;
    static programs::Process p;
    DWORD id = 0;
    HANDLE h = snap(0x40000002, 0);
    if (!h || h == INVALID_HANDLE_VALUE) return 0;
    p.size = sizeof p;
    if (first(h, &p)) do {
        if (programs::same(p.exe, L"DIMManager.exe")) id = p.id;
        p.size = sizeof p;
    } while (!id && next(h, &p));
    done(h);
    return id;
}
static bool alive() {
    const hud_u32 b = share->beat;
    if (!b) return false;
    for (int i = 0; i < 10 && !over; i++) { Sleep(200); if (share->beat != b) return true; }
    return false;
}
static unsigned char *slurp(const wchar_t *path, DWORD &outLen) {
    outLen = 0;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) return 0;
    const DWORD n = GetFileSize(f, 0);
    if (!n || n > 262144) { CloseHandle(f); return 0; }
    unsigned char *buf = (unsigned char *)ihu_alloc(n);
    DWORD got = 0;
    const bool ok = buf && ReadFile(f, buf, n, &got, 0) && got == n;
    CloseHandle(f);
    if (!ok) { if (buf) ihu_free(buf); return 0; }
    outLen = n;
    return buf;
}
static bool loadIt() {
    static wchar_t from[320], to[64];
    HANDLE core = LoadLibraryW(L"coredll.dll");
    auto createMap = core ? (HANDLE (*)(HANDLE, void *, DWORD, DWORD, DWORD, const wchar_t *))GetProcAddressW(core, L"CreateFileMappingW") : 0;
    auto mapView = core ? (void *(*)(HANDLE, DWORD, DWORD, DWORD, DWORD))GetProcAddressW(core, L"MapViewOfFile") : 0;
    auto loadRemote = core ? (HANDLE (*)(HANDLE, const wchar_t *))GetProcAddressW(core, L"CeLoadLibraryInProcess") : 0;
    auto openProc = core ? (HANDLE (*)(DWORD, BOOL, DWORD))GetProcAddressW(core, L"OpenProcess") : 0;
    if (!createMap || !mapView || !loadRemote || !openProc) return false;
    HANDLE map = createMap(INVALID_HANDLE_VALUE, 0, 4, 0, HUD_SHARE_SIZE, HUD_SHARE);
    share = map ? (hud_share *)mapView(map, 6, 0, 0, 0) : 0;
    if (!share) { ihu_log(L"[hud] no shared memory, error %u", GetLastError()); return false; }
    if (share->magic == HUD_MAGIC && alive()) {
        if (share->helper != HUD_HELPER) {
            ihu_log(L"[hud] another helper version (%u) is loaded until restart", (unsigned)share->helper);
            return false;
        }
        ihu_log(L"[hud] helper already loaded, state %u", (unsigned)share->state);
        return true;
    }
    const DWORD pid = findDimManager();
    if (!pid) { ihu_log(L"[hud] DIMManager.exe not found"); return false; }
    wsprintfW(from, L"%sSensusCarPlayHud.dll", appDir);
    wsprintfW(to, L"\\Temp\\SensusCarPlayHud%d.dll", HUD_HELPER);
    DWORD na = 0, nb = 0, put = 0;
    unsigned char *a = slurp(from, na);
    unsigned char *b = slurp(to, nb);
    bool there = a && b && na == nb && !memcmp(a, b, na);
    if (a && !there) {
        HANDLE f = CreateFileW(to, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (f != INVALID_HANDLE_VALUE) { there = WriteFile(f, a, na, &put, 0) && put == na; CloseHandle(f); }
    }
    if (a) ihu_free(a);
    if (b) ihu_free(b);
    if (!there) { ihu_log(L"[hud] cannot stage helper in \\Temp, error %u", GetLastError()); return false; }
    memset(share, 0, sizeof *share);
    share->helper = HUD_HELPER;
    __atomic_store_n(&share->magic, HUD_MAGIC, __ATOMIC_RELEASE);
    HANDLE proc = openProc(0x1f0fff, 0, pid);
    if (!proc) { ihu_log(L"[hud] cannot open DIMManager, error %u", GetLastError()); return false; }
    ihu_log(L"[hud] asking DIMManager (%x) to load helper", (unsigned)pid);
    mark(true);
    HANDLE mod = loadRemote(proc, to);
    const DWORD e = GetLastError();
    CloseHandle(proc);
    if (!mod) { ihu_log(L"[hud] DIMManager did not load helper, error %u", e); mark(false); return false; }
    return true;
}
static void leave(bool badly) {
    static hud_turn none;
    memset(&none, 0, sizeof none);
    if (share) tell(none);
    mark(badly);
    if (badly) hold = 1;
}
static DWORD run(void *) {
    static const wchar_t *const whys[] = {
        L"?", L"unknown DIMManager version", L"DIMManager code mismatch",
        L"missing imports", L"cannot catch faults", L"objects not as expected", L"events lost"
    };
    static hud_turn t;
    bool loaded = false;
    int kindLogged = -2;
    unsigned before = 0, beat = 0, still = 0, since = 0, shown = 0, good = 0;
    for (unsigned i = 0; !over; i++, Sleep(200)) {
        const bool wanted = shared::area && shared::area->hudWanted != 0;
        if (!wanted) {
            if (loaded) {
                memset(&t, 0, sizeof t);
                tell(t);
            } else {
                hold = 0;
            }
            continue;
        }
        if (!loaded) {
            if (hold || !live || !guidance::active(GetTickCount()) || (i % 10)) continue;
            const int k = fitted();
            if (k != kindLogged) { kindLogged = k; ihu_log(L"[hud] head-up display setting: %d", k); }
            if (!loadIt()) { leave(false); return 0; }
            loaded = true;
            since = GetTickCount();
            beat = share->beat;
        }
        guidance::fillTurn(t, wanted && live && !over, GetTickCount());
        tell(t);
        const unsigned s = share->state, now = GetTickCount();
        if (s != before) {
            before = s;
            if (s == HUD_READY) ihu_log(L"[hud] helper ready on DIMManager thread");
        }
        if (s == HUD_REFUSED) {
            ihu_log(L"[hud] helper refused: %s", whys[share->why < 7 ? share->why : 0]);
            leave(false);
            return 0;
        }
        if (s == HUD_FAULT) {
            ihu_log(L"[hud] helper fault %x at %x", (unsigned)share->fault, (unsigned)share->fault_at);
            leave(true);
            return 0;
        }
        if (share->beat != beat) { beat = share->beat; still = 0; }
        else if (++still >= 50) {
            // What it has left behind tells where it stopped: step 0 its thread never ran or did not find our memory, 1 it could not stay loaded,
            // 2 no way to catch faults, 3 it stopped while it looked at DIMManager, 4 it came through and stopped later
            ihu_log(L"[hud] helper silent for 10 s: step %u, state %u, why %u, fault %x at %x, beat %u", (unsigned)share->step, s, (unsigned)share->why, (unsigned)share->fault, (unsigned)share->fault_at, (unsigned)share->beat);
            leave(true); return 0;
        }
        if (s < HUD_READY && now - since > 30000) { ihu_log(L"[hud] helper not ready within 30 s"); leave(false); return 0; }
        if (share->shown != shown) {
            shown = share->shown;
            ihu_log(L"[hud] shown %u (hud %u, dim %u, pictures %u)", shown, (unsigned)share->hud, (unsigned)share->dim, (unsigned)share->pictures);
        }
        if (shown && !good) good = now | 1u;
        if (good > 1 && now - good > 5000) { good = 1; mark(false); }
    }
    if (loaded && share && share->magic == HUD_MAGIC) {
        memset(&t, 0, sizeof t);
        tell(t);
        for (int i = 0; i < 6 && share->shown; i++) Sleep(100);
        if (share->state == HUD_READY) mark(false);
    }
    return 0;
}
#else
static DWORD run(void *) {
    while (!over) Sleep(50);
    return 0;
}
#endif
}
