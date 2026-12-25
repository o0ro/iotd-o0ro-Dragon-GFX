/* dragon_gfx.dll v2 - graphics mod for "The I of the Dragon" (D3D8)
 * Loaded by the patched EXE instead of d3d8.dll; loads the real d3d8.dll
 * (or dragon_gfx-mod\wrapper\d3d8.dll if present) and forwards Direct3DCreate8.
 * D3D hooks via vtable: IDirect3D8::CreateDevice(15), Device::Reset(14), Device::Present(15).
 * DInput hooks via vtable (A+W): Device::GetDeviceState(9), GetDeviceData(10) -> block the game mouse.
 * Overlay mouse: own DInput mouse device (non-exclusive), own cursor.
 * Overlay: 5x7 bitmap font drawn as rectangles (no textures -> safe across Reset).
 * Built without CRT: clang --target=i686-pc-windows-msvc, lld-link (see build.sh). */

typedef unsigned long DWORD; typedef int BOOL; typedef void *HANDLE, *HMODULE, *HWND;
typedef long HRESULT; typedef unsigned int UINT; typedef unsigned char BYTE; typedef unsigned short WORD;
typedef long long LONGLONG; typedef unsigned long long ULONGLONG; typedef long LONG; typedef unsigned long SIZE_T;   /* v0.68 */
typedef struct { DWORD a; WORD b, c; BYTE d[8]; } GUID;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)

IMP HMODULE WINAPI LoadLibraryA(const char*);
IMP DWORD   WINAPI GetTickCount(void);   /* v0.68 */
IMP HMODULE WINAPI GetModuleHandleA(const char*);
IMP void*   WINAPI GetProcAddress(HMODULE, const char*);
IMP UINT    WINAPI GetSystemDirectoryA(char*, UINT);
IMP DWORD   WINAPI GetModuleFileNameA(HMODULE, char*, DWORD);
IMP BOOL    WINAPI VirtualProtect(void*, DWORD, DWORD, DWORD*);
IMP BOOL    WINAPI QueryPerformanceCounter(LONGLONG*);
IMP BOOL    WINAPI QueryPerformanceFrequency(LONGLONG*);
IMP UINT    WINAPI GetPrivateProfileIntA(const char*, const char*, int, const char*);
IMP DWORD   WINAPI GetPrivateProfileStringA(const char*, const char*, const char*, char*, DWORD, const char*);
IMP BOOL    WINAPI WritePrivateProfileStringA(const char*, const char*, const char*, const char*);
IMP HANDLE  WINAPI CreateFileA(const char*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL    WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL    WINAPI CloseHandle(HANDLE);
IMP DWORD   WINAPI GetFileAttributesA(const char*);
IMP BOOL    WINAPI CreateDirectoryA(const char*, void*);   /* v0.81: screenshots */
IMP void    WINAPI GetLocalTime(WORD*);                   /* SYSTEMTIME as 8 WORDs */
IMP DWORD   WINAPI GetCurrentProcessId(void);
IMP void    WINAPI Sleep(DWORD);
IMP DWORD   WINAPI WaitForSingleObject(HANDLE, DWORD);
IMP short   WINAPI GetAsyncKeyState(int);
IMP HWND    WINAPI GetForegroundWindow(void);
IMP DWORD   WINAPI GetWindowThreadProcessId(HWND, DWORD*);
IMP int __cdecl wsprintfA(char*, const char*, ...);
IMP UINT    WINAPI timeBeginPeriod(UINT);
IMP void*   WINAPI VirtualAlloc(void*, DWORD, DWORD, DWORD);
IMP long    WINAPI GetWindowLongA(HWND, int);
IMP long    WINAPI SetWindowLongA(HWND, int, long);
IMP BOOL    WINAPI SetWindowPos(HWND, HWND, int, int, int, int, UINT);
IMP BOOL    WINAPI GetWindowRect(HWND, long*);
IMP HANDLE  WINAPI MonitorFromWindow(HWND, DWORD);
IMP BOOL    WINAPI GetMonitorInfoA(HANDLE, void*);
IMP int     WINAPI GetSystemMetrics(int);
IMP BOOL    WINAPI ClipCursor(const long*);
IMP BOOL    WINAPI GetClientRect(HWND, long*);
IMP BOOL    WINAPI ClientToScreen(HWND, long*);
IMP UINT    WINAPI MapVirtualKeyA(UINT, UINT);
IMP int     WINAPI GetKeyNameTextA(long, char*, int);
IMP long    WINAPI RegCreateKeyExA(HANDLE, const char*, DWORD, char*, DWORD, DWORD, void*, HANDLE*, DWORD*);
IMP long    WINAPI RegSetValueExA(HANDLE, const char*, DWORD, DWORD, const void*, DWORD);
IMP long    WINAPI RegCloseKey(HANDLE);
IMP long    WINAPI RegOpenKeyExA(HANDLE, const char*, DWORD, DWORD, HANDLE*);
IMP long    WINAPI RegQueryValueExA(HANDLE, const char*, DWORD*, DWORD*, BYTE*, DWORD*);
IMP HANDLE  WINAPI CreateThread(void*, DWORD, DWORD (WINAPI *)(void*), void*, DWORD, DWORD*);
IMP HANDLE  WINAPI OpenThread(DWORD, BOOL, DWORD);
IMP DWORD   WINAPI SuspendThread(HANDLE);
IMP DWORD   WINAPI ResumeThread(HANDLE);
IMP BOOL    WINAPI GetThreadContext(HANDLE, void*);
IMP DWORD   WINAPI GetCurrentThreadId(void);
IMP HANDLE  WINAPI CreateToolhelp32Snapshot(DWORD, DWORD);
IMP BOOL    WINAPI Thread32First(HANDLE, void*);
IMP BOOL    WINAPI Thread32Next(HANDLE, void*);
IMP DWORD   WINAPI VirtualQuery(const void*, void*, DWORD);
IMP BOOL    WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
IMP DWORD   WINAPI SetFilePointer(HANDLE, long, long*, DWORD);
IMP BOOL    WINAPI VirtualFree(void*, DWORD, DWORD);

/* x87 math without CRT */
static double xtan(double x) { double r; __asm__("fptan\n\tfstp %%st(0)" : "=t"(r) : "0"(x)); return r; }
static double xatan(double y) { double r, one = 1.0; __asm__("fpatan" : "=t"(r) : "0"(one), "u"(y) : "st(1)"); return r; }
#define DEG2RAD 0.017453292519943295

/* --- Minimal CRT ------------------------------------------------------- */
int _fltused = 0;
void *memset(void *d, int c, unsigned n) { BYTE *p = d; while (n--) *p++ = (BYTE)c; return d; }
void *memcpy(void *d, const void *s, unsigned n) { BYTE *p = d; const BYTE *q = s; while (n--) *p++ = *q++; return d; }
static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int seq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }   /* v0.74 */
static void scpy(char *d, const char *s) { while ((*d++ = *s++)); }
static void scat(char *d, const char *s) { scpy(d + slen(d), s); }

/* --- Paths, log, INI --------------------------------------------------- */
#define MODDIR "dragon_gfx-mod\\"   /* v45: mod folder in the game directory (formerly grafikmod) */
static int g_nosave;   /* v0.97: mod folder / INI not writable */
#define GFX_VNUM "1.35"   /* shown as v0.XX */
#define GFX_VER "v" GFX_VNUM
static HMODULE g_self;
static char g_dir[260], g_ini[300], g_log[300];
/* v0.47: debug switches ([Debug], default 0). Log off = only lines containing "FEHLER" (error). */
static int g_dbg_log, g_dbg_frame, g_dbg_prof, g_dbg_auto, g_dbg_start, g_dbg_tex, g_dmenu;
/* v0.48: frame time graph (ring buffer of frame times in ms) and HUD key */
#define FTG_N 240
static int g_fog_off, g_fog_sbrec, g_fog_dirty; static DWORD g_fog_req;   /* v0.60: fog off (D3DRS_FOGENABLE 28), g_fog_req = value requested by the game */
static int g_af, g_af_max, g_af_dirty; static DWORD g_af_req[8];   /* v1.27: anisotropic filtering: step 0..4 (off, 2x..16x), device maximum (0 = not supported), re-apply, MINFILTER requested by the game */
static int g_af_cur = -1;   /* v1.29: MAXANISOTROPY currently set on stage 0 (-1 = unknown) */
static int g_lb = 1;   /* v1.29: ground fans merged into triangle lists */
static int g_tq, g_tq_ok, g_tq_max;   /* v1.28: terrain texture detail 0 = game, 1..3 = tile radius 2..4; g_tq_ok = hooks active; g_tq_max = most terrain tiles in one frame */
static int g_ftg_on, g_ftg_i, g_hudoff, g_hudkey = 0x91, g_kdh; static float g_ftg[FTG_N]; static char g_hudkeyname[24];
/* v0.59: Free Cam (taken over from trainer v0.54) */
static int g_fc, g_fckey = 0x22, g_kdfc, g_fchelp = 1, g_tgtoff = 1, g_land_on = 1, g_stat_on, g_stat_x = -1, g_stat_y = -1, g_stat_box[4], g_sub;   /* v0.69: statistics position (-1 = top left), submenu */
static char g_fckeyname[24]; static void fc_set(int on); static int g_fcslot = 1; static int fc_slot_read(int slot, int v[5]); static void fc_slot_save(int slot); static void fc_slot_load(int slot);   /* v0.82 */
/* v0.79: photo mode (free cam frozen, clean image) and colour correction (slider index 0..10, 5 = neutral) */
static int g_photo, g_photokey = 0x24 /*Home*/, g_kdph, g_cc_on, g_cc_b = 5, g_cc_c = 5, g_cc_w = 5, g_cc_v; static char g_phkeyname[24];
static int g_guard = 1, g_netlock;   /* v1.26: [Network] Guard; network game: 1 host, 2 client = clock and game speed locked (net_tick) */
static int g_es_seen;   /* v1.03: EmberSight menu window drawn last frame (v1.04: EmberSight hides the HUD itself) */
static void (__stdcall *g_es_pass)(int); static void (__stdcall *g_es_keep)(void);   /* v1.05: EmberSight 0.05 - own displays never hidden, game HUD shown on the minimap tab */
static int g_es_hub;   /* v1.06: EmberSight hub open (Free Cam input rests) */
#define HUD_HIDDEN (g_hudoff || g_photo)
/* v0.81: screenshot (g_shot counts down the frames until the capture, label: 0 off, 1 small, 2 large) */
static int g_shot, g_shotkey = 0x78 /*F9*/, g_kdsh, g_shotlabel = 1; static char g_shkeyname[24];
static int g_shot_menu; static DWORD g_shot_mt;   /* v1.23: screenshot with menus and displays (debug button after 3 s / Shift + screenshot key) */
static int g_shot_tl;   /* v1.07: the running screenshot frame is a time-lapse frame */
static const char *g_fcmsg; static int g_fcmsgt, g_fx_fail;   /* v1.07: forward (Free Cam messages, effect not possible) */
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#endif
#ifndef GENERIC_WRITE
#define GENERIC_WRITE 0x40000000
#endif
#ifndef CREATE_ALWAYS
#define CREATE_ALWAYS 2
#endif
static int g_fx_mini = 4; static DWORD g_fx_markt;   /* v1.09: miniature look 0..10 (saturation, contrast, vignette with tilt-shift), focus band shown until */
static int g_ph_style, g_ph_glow, g_ph_ca, g_ph_grain, g_ph_bars, g_ph_tab;   /* v1.10: photo mode only: colour style, glow, colour fringe, film grain 0..10, frame format, panel tab */
static int g_cl_style, g_cl_glow, g_cl_ca, g_cl_grain, g_cl_bars;   /* v1.15: the same effects in normal play (COLOR tab, [Color], active with colour correction on) */
#define EF(v) (g_photo ? g_ph_##v : g_cc_on ? g_cl_##v : 0)   /* v1.15: effect value in use: photo set in photo mode, else game set */
static int g_fx_blur, g_fx_tilt, g_fx_tpos = 5, g_fx_tw = 3, g_fx_ts = 5;   /* v1.07: soft focus 0..10, tilt-shift on, focus 0..10 (top..bottom), sharp band 0..10, strength 0..10 */
static int g_shl_x = -1, g_shl_y = -1, g_shl_box[4];   /* v0.86: label position (-1 = bottom left), last drawn box */

static LONGLONG g_t0, g_tf;   /* time base for log timestamps */
static void logw(const char *msg)
{
    DWORD w; HANDLE h; char ts[24]; LONGLONG t;
    if (!g_dbg_log && !(msg[0] == 'F' && msg[1] == 'E' && msg[2] == 'H' && msg[3] == 'L')) return;
    if (!g_t0) { QueryPerformanceFrequency(&g_tf); QueryPerformanceCounter(&g_t0); }
    QueryPerformanceCounter(&t); wsprintfA(ts, "[%6d ms] ", (int)((double)(t - g_t0) * 1000.0 / (double)g_tf));
    h = CreateFileA(g_log, 4 /*FILE_APPEND_DATA*/, 1, 0, 4 /*OPEN_ALWAYS*/, 0x80, 0);
    if (h == (HANDLE)-1) return;
    WriteFile(h, ts, slen(ts), &w, 0); WriteFile(h, msg, slen(msg), &w, 0); WriteFile(h, "\r\n", 2, &w, 0); CloseHandle(h);
}

static const int fps_steps[] = { 25, 30, 45, 60, 75, 90, 120, 144, 165, 240, 0 /*OFF*/ };
#define NSTEPS ((int)(sizeof(fps_steps) / sizeof(fps_steps[0])))

static const int hud_steps[] = { 0, 100, 125, 150, 175, 200, 225, 250, 300, 350, 400 };   /* 0 = automatic (height/720); v0.70: 350/400 */
#define NHUD ((int)(sizeof(hud_steps) / sizeof(hud_steps[0])))
static const int fov_steps[] = { 70, 80, 90, 100, 110, 120, 130, 140 };
#define NFOV ((int)(sizeof(fov_steps) / sizeof(fov_steps[0])))
static const int ph_fovp[] = { 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 160 }, ph_zoom10[] = { 10, 15, 20, 30, 40, 60, 80 };   /* v1.17: photo mode FOV % and zoom x10 */
#define NPHFOV ((int)(sizeof(ph_fovp) / sizeof(ph_fovp[0])))
#define NPHZOOM ((int)(sizeof(ph_zoom10) / sizeof(ph_zoom10[0])))
static int g_ph_fov = 6, g_ph_zoom;   /* v1.17: slider steps (100 %, x1) */

static struct { int visible, key, mousekey, x, y, scale, step, mspeed;
                int res_on, res_w, res_h, borderless, horplus, fovstep, hudstep, capkey, uipct, menubars, info, mcatch, mode; } cfg;
static int g_scale_on;            /* virtual resolution active */
/* v0.70: resolution list (index 0 = AUTO/desktop) and window mode (0 fullscreen, 1 window, 2 borderless); selection takes effect after restart */
static const short res_list[][2] = /* v0.83: + 1440x1080, 1920x810, 1920x540 */ { {0, 0}, {1280, 720}, {1366, 768}, {1440, 1080}, {1600, 900}, {1920, 540}, {1920, 810}, {1920, 1080}, {1920, 1200}, {2560, 1080},
    {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 1600}, {3840, 2160}, {5120, 1440}, {5120, 2160} };
#define NRES ((int)(sizeof(res_list) / sizeof(res_list[0])))
static int g_res_sel, g_res_start, g_res_cw, g_res_ch, g_mode_sel, g_fs_rate = -1, g_fs_force_win, g_mode_start;   /* g_res_cw/ch: custom INI resolution (not in the list) */
static float g_sx = 1, g_sy = 1;  /* real / logical */
/* Menu stage: in menus the whole image (3D without Hor+, 2D, viewport) is squeezed horizontally into the
   centered 4:3 area -> 2D text/cursor and 3D menu line up. x_log' = x*g_st_c + g_st_o */
static float g_st_c = 1, g_st_o = 0; static int g_st_key;
static int g_auto; static void ft_first(void);   /* v1.31 */
/* v1.34: figure batching (fb_*), g_qs = vertex format/stream of the device must be asked again */
static int fb_on = 1, g_fb_test, fb_n, g_qs = 1; static void fb_flush(void *d); static void fb_sync(void *d); static void fb_lock(void *buf, DWORD fl);
static void fb_unknown(void); static int fb_add(void *d, DWORD pt, UINT mi, UINT nv, UINT si, UINT pc); static HRESULT WINAPI hk_VBLock(void *vb, UINT off, UINT len, BYTE **pp, DWORD fl);
static DWORD fb_rs[256]; static BYTE fb_rsk[256]; static void *fb_tex[8]; static BYTE fb_texk[8]; static int fb_ibk;
static int fb_rs_same(DWORD st, DWORD v); static int fb_tex_same(DWORD st, void *t);
static DWORD g_st_draw, g_st_prim, g_st_lock, g_st_lockb, g_st_copyb, g_st_tex;   /* frame statistics */
static DWORD g_st_bbl, g_st_sl_n, g_st_sl_us, g_st_sl_ra, g_st_sl_max, g_st_w_n, g_st_w_us, g_st_w_ra, g_st_w_max;

static int g_gw, g_gh;            /* logical (game) size */
/* v29 minimap: frame + move (INI [Minimap]) */
static int g_mm_frame, g_mm_corner, g_mm_x = -1, g_mm_y = -1, g_mm_mx, g_mm_my, g_mm_th; static DWORD g_mm_col;
static int g_mm_act, g_mm_seen; static float g_mm_box[4], g_mm_dx, g_mm_dy, g_mm_sc = 1;   /* v37: g_mm_sc = minimap size (factor around the top-left of the box) */
#define MMX(x) ((g_mm_box[0] + ((x) - g_mm_box[0]) * g_mm_sc + g_mm_dx))
#define MMY(y) ((g_mm_box[1] + ((y) - g_mm_box[1]) * g_mm_sc + g_mm_dy))
static int g_mm_sync;   /* v0.93: 1 = old minimap helper buffer */
static int g_mmt_on = 1;   /* v0.96: minimap texture copy ring on */
enum { SHC_DRAGON, SHC_CREATURE, SHC_LAIR, SHC_CIV, SHC_HUMAN, NSHC };   /* v0.94: shadow categories */
static int g_shc[NSHC];                         /* 0 = standard (by distance), -1 = simplified, otherwise max. resolution */
static int g_shc_cnt[NSHC + 1], g_shc_seen[NSHC + 1];   /* casters per category: counting / last frame (shown in the menu) */
static int g_mm_bg, g_mm_bgon = 1, g_mm_q, g_mm_dumped;   /* v30: background opacity %, quad counter, texture dump done (bits) */
/* v31: outline = flight boundary (boundary from .are, stored in the area object [[app+0x1C]+0x38]: +0x8C count, +0x98 points x,y float) */
static int g_mm_on = 1, g_mm_koord = 1, g_mm_ksz, g_lang, g_mm_szstep = 5; static const int mmsz_steps[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150, 175, 200 };   /* v37: language 0 DE / 1 EN, minimap size % */
#define NMMSZ 11
#define TR(de, en) (g_lang ? (en) : (de))
static int g_mmenu, g_mm_kplus, g_mm_kstep, g_mm_kdreh; static const int kplus_steps[] = { 0, 25, 50, 75, 100, 150, 200, 300, 400, 500 };
#define NKPLUS 10
static float g_bdr[512];   /* v35: raw boundary points (g_bd = offset outwards by g_mm_kplus) */
static int g_mm_kontur, g_bdn, g_mm_welt, g_mm_maske, g_bd_tri[768], g_bd_ntri = -1; static DWORD g_mm_kcol; static float g_bd[512], g_bdw, g_mm_uv[4] = { 0, 0, 1, 1 }; static void *g_bd_area;

/* Set the game's registry values before it reads them (ints as REG_SZ, bools as DWORD) */
static void set_game_registry(void)
{
    HANDLE k; char v[16]; DWORD win = cfg.mode >= 1, disp;
    if (RegCreateKeyExA((HANDLE)0x80000001 /*HKCU*/, "Software\\Primal\\Dragon\\Graphics", 0, 0, 0,
                        0x20006 /*KEY_WRITE*/, 0, &k, &disp) != 0) { logw("FEHLER: Registry"); return; }
    wsprintfA(v, "%d", g_gw); RegSetValueExA(k, "ScreenWidth", 0, 1 /*REG_SZ*/, v, slen(v) + 1);
    wsprintfA(v, "%d", g_gh); RegSetValueExA(k, "ScreenHeight", 0, 1, v, slen(v) + 1);
    RegSetValueExA(k, "Windowed", 0, 4 /*REG_DWORD*/, &win, 4);   /* v0.70: 0 = fullscreen, otherwise window */
    RegCloseKey(k);
}

/* v0.71: INI sections/keys were renamed to English. Old German entries are taken over once at startup and removed. */
static const char *const ini_ren[][4] = {
    { "Overlay", "StartSichtbar", "Overlay", "ShowAtStart" },
    { "Overlay", "Infoleiste", "Overlay", "InfoBar" },
    { "Overlay", "HudTaste", "Overlay", "HudKey" },
    { "Overlay", "Sprache", "Overlay", "Language" },
    { "Overlay", "FreeCamTaste", "Overlay", "FreeCamKey" },
    { "Overlay", "FreeCamHilfe", "Overlay", "FreeCamHint" },
    { "Overlay", "Statistik", "Overlay", "Statistics" },
    { "Overlay", "StatistikX", "Overlay", "StatisticsX" },
    { "Overlay", "StatistikY", "Overlay", "StatisticsY" },
    { "Aufloesung", "Aktiv", "Display", "Enabled" },
    { "Aufloesung", "Breite", "Display", "Width" },
    { "Aufloesung", "Hoehe", "Display", "Height" },
    { "Aufloesung", "Modus", "Display", "WindowMode" },
    { "Aufloesung", "Randlos", "Display", "Borderless" },
    { "Grafik", "FpsLimit", "Graphics", "FpsLimit" },
    { "Grafik", "NebelAus", "Graphics", "FogOff" },
    { "Grafik", "GelaendeVoll", "Graphics", "FullTerrain" },
    { "Grafik", "D3DXFix", "Graphics", "D3DXFix" },
    { "Grafik", "SchattenBudgetMs", "Graphics", "ShadowBudgetMs" },
    { "Grafik", "SchattenMinMs", "Graphics", "ShadowMinMs" },
    { "Grafik", "SchattenZielFps", "Graphics", "ShadowTargetFps" },
    { "Grafik", "HorPlus", "Graphics", "HorPlus" },
    { "Grafik", "FovProzent", "Graphics", "FovPercent" },
    { "Grafik", "MausFangen", "Graphics", "CaptureMouse" },
    { "HUD", "Skalierung", "HUD", "Scale" },
    { "HUD", "MenueBalken", "HUD", "MenuBars" },
    { "Minimap", "Anzeigen", "Minimap", "Show" },
    { "Minimap", "Koordinaten", "Minimap", "Coordinates" },
    { "Minimap", "KoordGroesse", "Minimap", "CoordSize" },
    { "Minimap", "RahmenFarbe", "Minimap", "FrameColor" },
    { "Minimap", "RahmenDicke", "Minimap", "FrameThickness" },
    { "Minimap", "Ecke", "Minimap", "Corner" },
    { "Minimap", "AbstandX", "Minimap", "MarginX" },
    { "Minimap", "AbstandY", "Minimap", "MarginY" },
    { "Minimap", "Hintergrund", "Minimap", "Background" },
    { "Minimap", "VerdeckteKarte", "Minimap", "UnexploredMap" },
    { "Minimap", "Kontur", "Minimap", "Outline" },
    { "Minimap", "KonturFarbe", "Minimap", "OutlineColor" },
    { "Minimap", "Weltgroesse", "Minimap", "WorldSize" },
    { "Minimap", "NurGebiet", "Minimap", "AreaOnly" },
    { "Minimap", "KonturPlus", "Minimap", "OutlineExpand" },
    { "Minimap", "KonturDrehung", "Minimap", "OutlineRotation" },
    { "Minimap", "Groesse", "Minimap", "Size" },
    { "Debug", "FrameAufnahme", "Debug", "FrameCapture" },
    { "Debug", "ProfilAufnahme", "Debug", "ProfileCapture" },
    { "Debug", "AutoProfil", "Debug", "AutoProfile" },
    { "Debug", "StartProfil", "Debug", "StartupProfile" },
    { "Debug", "TexturDump", "Debug", "TextureDump" },
    { "Analyse", "ProfilTaste", "Analysis", "ProfileKey" },
};
static void ini_migrate(void)
{
    int i, n = 0; char v[64];
    for (i = 0; i < (int)(sizeof(ini_ren) / sizeof(ini_ren[0])); i++) {
        if (!GetPrivateProfileStringA(ini_ren[i][0], ini_ren[i][1], "", v, sizeof(v), g_ini)) continue;   /* old key missing */
        if (!GetPrivateProfileStringA(ini_ren[i][2], ini_ren[i][3], "", v + 32, 32, g_ini))               /* new key missing -> copy */
            WritePrivateProfileStringA(ini_ren[i][2], ini_ren[i][3], v, g_ini);
        WritePrivateProfileStringA(ini_ren[i][0], ini_ren[i][1], 0, g_ini);                                /* delete old key */
        n++;
    }
    if (GetPrivateProfileStringA("HUD", "ZielkreisAus", "", v, sizeof(v), g_ini)) WritePrivateProfileStringA("HUD", "ZielkreisAus", 0, g_ini);   /* obsolete since v0.68 */
    if (n) { WritePrivateProfileStringA("Aufloesung", 0, 0, g_ini); WritePrivateProfileStringA("Grafik", 0, 0, g_ini); WritePrivateProfileStringA("Analyse", 0, 0, g_ini);
             wsprintfA(v, "INI: %d alte Eintraege auf englische Namen umgestellt", n); logw(v); }
}

/* v0.88: HUD percent for a real resolution, limited so the game resolution stays at least 640x360
   (smaller game resolutions crash the game, e.g. 1920x1080 at 350 % = 548x308). 0 = AUTO (height / 720). */
static int hud_pct(int step_pct, int w, int h)
{
    int p = step_pct ? step_pct : h * 100 / 720, mw = w * 100 / 640, mh = h * 100 / 360;
    if (p > mw) p = mw; if (p > mh) p = mh;
    return p < 100 ? 100 : p;
}

static void init_paths(void)
{
    int i, lim;
    GetModuleFileNameA(g_self, g_dir, 260);
    for (i = slen(g_dir); i > 0 && g_dir[i - 1] != '\\'; i--) ;
    g_dir[i] = 0;                                   /* "...\InstallDir\" */
    scpy(g_ini, g_dir); scat(g_ini, MODDIR "dragon_gfx.ini");
    scpy(g_log, g_dir); scat(g_log, MODDIR "dragon_gfx.log");
    {   /* v0.97: create the mod folder (if only the DLL was copied, the INI could not be written -> settings lost on restart) */
        char d[300]; scpy(d, g_dir); scat(d, "dragon_gfx-mod"); CreateDirectoryA(d, 0); }
    { HANDLE h = CreateFileA(g_log, 0x40000000, 1, 0, 2 /*CREATE_ALWAYS*/, 0x80, 0); if (h != (HANDLE)-1) CloseHandle(h); else g_nosave = 1; }
    ini_migrate();   /* v0.71 */
    /* v0.47: debug options, default off */
    g_dbg_log   = GetPrivateProfileIntA("Debug", "Log", 0, g_ini);
    g_dbg_frame = GetPrivateProfileIntA("Debug", "FrameCapture", 0, g_ini);
    g_dbg_prof  = GetPrivateProfileIntA("Debug", "ProfileCapture", 0, g_ini);
    g_dbg_auto  = GetPrivateProfileIntA("Debug", "AutoProfile", 0, g_ini);
    g_dbg_start = GetPrivateProfileIntA("Debug", "StartupProfile", 0, g_ini);
    g_dbg_tex   = GetPrivateProfileIntA("Debug", "TextureDump", 0, g_ini);
    g_ftg_on    = GetPrivateProfileIntA("Overlay", "FrametimeGraph", 0, g_ini);
    g_hudkey    = GetPrivateProfileIntA("Overlay", "HudKey", 0x91 /*Scroll Lock*/, g_ini);
    g_fckey     = GetPrivateProfileIntA("Overlay", "FreeCamKey", 0x22 /*Page Down*/, g_ini);   /* v0.59 */
    g_photokey  = GetPrivateProfileIntA("Overlay", "PhotoKey", 0x77 /*F8*/, g_ini);   /* v0.79, v0.80: default F8 */
    g_shotkey   = GetPrivateProfileIntA("Overlay", "ShotKey", 0x78 /*F9*/, g_ini);    /* v0.81 */
    g_guard     = GetPrivateProfileIntA("Network", "Guard", 1, g_ini) ? 1 : 0;   /* v1.26 */
    g_shotlabel = GetPrivateProfileIntA("Overlay", "ShotLabel", 1, g_ini); if (g_shotlabel < 0 || g_shotlabel > 2) g_shotlabel = 1;
    g_shl_x = (int)GetPrivateProfileIntA("Overlay", "ShotLabelX", -1, g_ini); g_shl_y = (int)GetPrivateProfileIntA("Overlay", "ShotLabelY", -1, g_ini);   /* v0.86 */
    {   int v; g_cc_on = GetPrivateProfileIntA("Color", "Enabled", 0, g_ini) ? 1 : 0;
        v = (int)GetPrivateProfileIntA("Color", "Brightness", 0, g_ini); g_cc_b = (v + 50) / 10;    /* -50..50 % */
        v = (int)GetPrivateProfileIntA("Color", "Contrast", 100, g_ini); g_cc_c = (v - 50) / 10;    /* 50..150 % */
        v = (int)GetPrivateProfileIntA("Color", "Warmth", 0, g_ini);     g_cc_w = v + 5;            /* -5..5 */
        v = (int)GetPrivateProfileIntA("Color", "Vignette", 0, g_ini);   g_cc_v = v / 10;           /* 0..100 % */
        if (g_cc_b < 0 || g_cc_b > 10) g_cc_b = 5; if (g_cc_c < 0 || g_cc_c > 10) g_cc_c = 5;
        if (g_cc_w < 0 || g_cc_w > 10) g_cc_w = 5; if (g_cc_v < 0 || g_cc_v > 10) g_cc_v = 0;
        g_fx_blur = GetPrivateProfileIntA("Color", "Blur", 0, g_ini); g_fx_tilt = GetPrivateProfileIntA("Color", "TiltShift", 0, g_ini) ? 1 : 0;   /* v1.07 */
        g_fx_tpos = GetPrivateProfileIntA("Color", "TiltFocus", 5, g_ini); g_fx_tw = GetPrivateProfileIntA("Color", "TiltWidth", 3, g_ini); g_fx_ts = GetPrivateProfileIntA("Color", "TiltStrength", 5, g_ini);
        g_fx_mini = GetPrivateProfileIntA("Color", "Miniature", 4, g_ini); if (g_fx_mini < 0 || g_fx_mini > 10) g_fx_mini = 4;   /* v1.09 */
        g_ph_style = GetPrivateProfileIntA("Photo", "Style", 0, g_ini); g_ph_glow = GetPrivateProfileIntA("Photo", "Glow", 0, g_ini); g_ph_ca = GetPrivateProfileIntA("Photo", "Fringe", 0, g_ini);   /* v1.10 */
        g_ph_grain = GetPrivateProfileIntA("Photo", "Grain", 0, g_ini); g_ph_bars = GetPrivateProfileIntA("Photo", "Format", 0, g_ini);
        {   int v = GetPrivateProfileIntA("Photo", "Fov", 100, g_ini), z = GetPrivateProfileIntA("Photo", "Zoom", 10, g_ini), q;   /* v1.17 */
            for (q = 0; q < NPHFOV; q++) if (ph_fovp[q] == v) g_ph_fov = q;
            for (q = 0; q < NPHZOOM; q++) if (ph_zoom10[q] == z) g_ph_zoom = q; }
        if (g_ph_style < 0 || g_ph_style > 6) g_ph_style = 0; if (g_ph_glow < 0 || g_ph_glow > 10) g_ph_glow = 0; if (g_ph_ca < 0 || g_ph_ca > 10) g_ph_ca = 0;
        if (g_ph_grain < 0 || g_ph_grain > 10) g_ph_grain = 0; if (g_ph_bars < 0 || g_ph_bars > 7) g_ph_bars = 0;
        g_cl_style = GetPrivateProfileIntA("Color", "Style", 0, g_ini); g_cl_glow = GetPrivateProfileIntA("Color", "Glow", 0, g_ini); g_cl_ca = GetPrivateProfileIntA("Color", "Fringe", 0, g_ini);   /* v1.15 */        g_cl_grain = GetPrivateProfileIntA("Color", "Grain", 0, g_ini); g_cl_bars = GetPrivateProfileIntA("Color", "Format", 0, g_ini);        if (g_cl_style < 0 || g_cl_style > 6) g_cl_style = 0; if (g_cl_glow < 0 || g_cl_glow > 10) g_cl_glow = 0; if (g_cl_ca < 0 || g_cl_ca > 10) g_cl_ca = 0;        if (g_cl_grain < 0 || g_cl_grain > 10) g_cl_grain = 0; if (g_cl_bars < 0 || g_cl_bars > 7) g_cl_bars = 0;
        if (g_fx_blur < 0 || g_fx_blur > 10) g_fx_blur = 0; if (g_fx_tpos < 0 || g_fx_tpos > 10) g_fx_tpos = 5; if (g_fx_tw < 0 || g_fx_tw > 10) g_fx_tw = 3; if (g_fx_ts < 0 || g_fx_ts > 10) g_fx_ts = 5; }
    g_stat_on   = GetPrivateProfileIntA("Overlay", "Statistics", 0, g_ini) ? 1 : 0;   /* v0.68 (target circle switch removed, always hidden while HUD is off) */
    g_stat_x    = (int)GetPrivateProfileIntA("Overlay", "StatisticsX", -1, g_ini); g_stat_y = (int)GetPrivateProfileIntA("Overlay", "StatisticsY", -1, g_ini);   /* v0.69 */
    g_land_on   = GetPrivateProfileIntA("Graphics", "FullTerrain", 1, g_ini) ? 1 : 0;   /* v0.64 */
    g_fchelp    = GetPrivateProfileIntA("Overlay", "FreeCamHint", 1, g_ini) ? 1 : 0;   /* v0.62 */
    g_fog_off   = GetPrivateProfileIntA("Graphics", "FogOff", 0, g_ini) ? 1 : 0;   /* v0.60 */
    { int v = GetPrivateProfileIntA("Graphics", "Anisotropy", 0, g_ini); for (g_af = 0; g_af < 4 && (2 << g_af) <= v; g_af++) ; }   /* v1.27: 0/2/4/8/16 */
    fb_on = GetPrivateProfileIntA("Graphics", "FigureBatch", 1, g_ini) != 0; g_fb_test = GetPrivateProfileIntA("Debug", "FigureTest", 0, g_ini) != 0;   /* v1.34 */
    g_lb = GetPrivateProfileIntA("Graphics", "TerrainBatch", 1, g_ini) != 0;   /* v1.29 */
    g_tq = GetPrivateProfileIntA("Graphics", "TerrainDetail", 0, g_ini); if (g_tq < 0 || g_tq > 3) g_tq = 0;   /* v1.28 */
    cfg.visible  = GetPrivateProfileIntA("Overlay", "ShowAtStart", 0, g_ini);   /* overlay hidden at startup */
    cfg.info     = GetPrivateProfileIntA("Overlay", "InfoBar", 1, g_ini);
    cfg.mcatch   = GetPrivateProfileIntA("Graphics", "CaptureMouse", 1, g_ini);
    cfg.key      = GetPrivateProfileIntA("Overlay", "ToggleKey", 0x2D /*Insert*/, g_ini);
    cfg.mousekey = GetPrivateProfileIntA("Overlay", "MouseKey", 0x24 /*Home*/, g_ini);
    cfg.x        = GetPrivateProfileIntA("Overlay", "X", -1, g_ini);   /* -1 = right */
    cfg.y        = GetPrivateProfileIntA("Overlay", "Y", -1, g_ini);   /* -1 = 20 % from the top */
    cfg.capkey   = GetPrivateProfileIntA("Overlay", "CaptureKey", 0x23 /*End*/, g_ini);
    {   /* v0.80: photo key must not collide with another key of this mod -> F8, otherwise P */
        int k = g_photokey, i;
        for (i = 0; i < 3 && (k == cfg.key || k == g_hudkey || k == g_fckey || k == cfg.capkey || !k); i++) k = i == 0 ? 0x77 : 0x50;
        if (k != g_photokey) { char b[80]; wsprintfA(b, "Fotomodus-Taste VK 0x%02X kollidiert -> VK 0x%02X", g_photokey, k); logw(b); g_photokey = k; }
        k = g_shotkey;   /* v0.81: same for the screenshot key -> F9, otherwise F11 */
        for (i = 0; i < 3 && (k == cfg.key || k == g_hudkey || k == g_fckey || k == cfg.capkey || k == g_photokey || !k); i++) k = i == 0 ? 0x78 : 0x7A;
        if (k != g_shotkey) { char b[80]; wsprintfA(b, "Screenshot-Taste VK 0x%02X kollidiert -> VK 0x%02X", g_shotkey, k); logw(b); g_shotkey = k; }
    }
    cfg.scale    = GetPrivateProfileIntA("Overlay", "Scale", 2, g_ini);
    cfg.mspeed   = GetPrivateProfileIntA("Overlay", "MouseSpeed", 100, g_ini);
    lim          = GetPrivateProfileIntA("Graphics", "FpsLimit", 0, g_ini);
    if (cfg.scale > 8) cfg.scale = 8;
    cfg.step = NSTEPS - 1;
    for (i = 0; i < NSTEPS; i++) if (fps_steps[i] == lim) cfg.step = i;
    cfg.res_on     = GetPrivateProfileIntA("Display", "Enabled", 1, g_ini);
    cfg.res_w      = GetPrivateProfileIntA("Display", "Width", 0, g_ini);
    cfg.res_h      = GetPrivateProfileIntA("Display", "Height", 0, g_ini);
    cfg.borderless = GetPrivateProfileIntA("Display", "Borderless", 1, g_ini);
    cfg.mode       = (int)GetPrivateProfileIntA("Display", "WindowMode", -1, g_ini);   /* v0.70: 0 fullscreen, 1 window, 2 borderless; missing -> derived from Borderless */
    if (cfg.mode < 0 || cfg.mode > 2) cfg.mode = cfg.borderless ? 2 : 0;
    cfg.borderless = cfg.mode == 2; g_mode_sel = g_mode_start = cfg.mode;
    g_res_cw = cfg.res_w > 0 && cfg.res_h > 0 ? cfg.res_w : 0; g_res_ch = g_res_cw ? cfg.res_h : 0;
    for (i = 1; i < NRES; i++) if (res_list[i][0] == cfg.res_w && res_list[i][1] == cfg.res_h) { g_res_sel = i; g_res_cw = g_res_ch = 0; }
    if (g_res_cw) g_res_sel = NRES;   /* custom resolution from the INI = last list slot */
    g_res_start = g_res_sel;
    cfg.horplus   = GetPrivateProfileIntA("Graphics", "HorPlus", 1, g_ini);
    lim            = GetPrivateProfileIntA("Graphics", "FovPercent", 100, g_ini);
    cfg.fovstep = 3;
    cfg.menubars = GetPrivateProfileIntA("HUD", "MenuBars", 1, g_ini);
    { int hp = GetPrivateProfileIntA("HUD", "Scale", 0, g_ini); cfg.hudstep = 0;
      for (i = 0; i < NHUD; i++) if (hud_steps[i] == hp) cfg.hudstep = i; }
    for (i = 0; i < NFOV; i++) if (fov_steps[i] == lim) cfg.fovstep = i;
    if (cfg.res_w <= 0 || cfg.res_h <= 0) { cfg.res_w = GetSystemMetrics(0); cfg.res_h = GetSystemMetrics(1); }
    cfg.uipct = hud_pct(hud_steps[cfg.hudstep], cfg.res_w, cfg.res_h);   /* v0.88: limited */
    if (cfg.uipct < 100) cfg.uipct = 100;
    g_gw = cfg.res_w * 100 / cfg.uipct; g_gh = cfg.res_h * 100 / cfg.uipct;
    g_scale_on = cfg.res_on && cfg.uipct > 100;   /* v0.70: in all window modes (fullscreen via the reported virtual mode) */
    if (cfg.res_on && cfg.horplus && cfg.menubars) g_scale_on = 1;   /* v0.87: HUD 100 % too (factor 1), the 4:3 menu stage needs this pipeline */
    if (!g_scale_on) { g_gw = cfg.res_w; g_gh = cfg.res_h; }
    g_sx = (float)cfg.res_w / g_gw; g_sy = (float)cfg.res_h / g_gh;
    {   /* v29 Minimap */
        char s[32]; DWORD c = 0; int k;
        g_mm_frame  = 0;   /* v35: frame option removed */
        g_mm_kplus  = GetPrivateProfileIntA("Minimap", "OutlineExpand", 0, g_ini);
        g_mm_kdreh  = GetPrivateProfileIntA("Minimap", "OutlineRotation", 1, g_ini) & 7;   /* 1 = 90 degrees fits (game test v36) */
        { int p = GetPrivateProfileIntA("Minimap", "Size", 100, g_ini); for (g_mm_szstep = NMMSZ - 1; g_mm_szstep > 0 && mmsz_steps[g_mm_szstep] > p; g_mm_szstep--) {} g_mm_sc = mmsz_steps[g_mm_szstep] / 100.0f; }
        g_lang      = GetPrivateProfileIntA("Overlay", "Language", 0, g_ini) ? 1 : 0;
        g_mm_on     = GetPrivateProfileIntA("Minimap", "Show", 1, g_ini) ? 1 : 0;   /* v38: minimap on/off */
        g_mm_sync   = GetPrivateProfileIntA("Minimap", "SyncLock", 0, g_ini) ? 1 : 0;   /* v0.93: 1 = old helper buffer (CPU waits for the GPU) */
        { static const char *k[NSHC] = { "Dragon", "Creatures", "Lairs", "Civilians", "Humans" }; int j;   /* v0.94: shadow resolution per type */
          for (j = 0; j < NSHC; j++) g_shc[j] = (int)GetPrivateProfileIntA("Shadows", k[j], 0, g_ini); }
        g_mmt_on    = GetPrivateProfileIntA("Minimap", "TexCopy", 1, g_ini) ? 1 : 0;   /* v0.96: minimap texture copy ring */
        g_mm_koord  = GetPrivateProfileIntA("Minimap", "Coordinates", 1, g_ini) ? 1 : 0;   /* v39: coordinates below the minimap */
        g_mm_ksz    = GetPrivateProfileIntA("Minimap", "CoordSize", 0, g_ini); if (g_mm_ksz < 0 || g_mm_ksz > 8) g_mm_ksz = 0;   /* v40: 0 = same as menu */
        for (g_mm_kstep = NKPLUS - 1; g_mm_kstep > 0 && kplus_steps[g_mm_kstep] > g_mm_kplus; g_mm_kstep--) ;
        g_mm_th     = GetPrivateProfileIntA("Minimap", "FrameThickness", 2, g_ini);
        g_mm_corner = GetPrivateProfileIntA("Minimap", "Corner", 0, g_ini);
        g_mm_x      = GetPrivateProfileIntA("Minimap", "X", -1, g_ini);
        g_mm_y      = GetPrivateProfileIntA("Minimap", "Y", -1, g_ini);
        g_mm_mx     = GetPrivateProfileIntA("Minimap", "MarginX", 10, g_ini);
        g_mm_my     = GetPrivateProfileIntA("Minimap", "MarginY", 10, g_ini);
        GetPrivateProfileStringA("Minimap", "FrameColor", "C8A040", s, sizeof(s), g_ini);
        for (k = 0; s[k]; k++) { char ch = s[k]; int v = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1;
            if (v >= 0) c = c << 4 | v; }
        g_mm_col = 0xFF000000 | (c & 0xFFFFFF);
        if (g_mm_th < 1) g_mm_th = 1; if (g_mm_th > 10) g_mm_th = 10;
        g_mm_bg     = GetPrivateProfileIntA("Minimap", "Background", 35, g_ini);
        if (g_mm_bg < 0) g_mm_bg = 0; if (g_mm_bg > 100) g_mm_bg = 100;
        if (!g_dbg_tex) g_mm_dumped = 3;   /* v0.47: [Debug] TextureDump */
        g_mm_kontur = GetPrivateProfileIntA("Minimap", "Outline", 1, g_ini);
        g_mm_maske  = GetPrivateProfileIntA("Minimap", "AreaOnly", 1, g_ini);   /* v32: map only inside the flight boundary */
        g_mm_bgon   = GetPrivateProfileIntA("Minimap", "UnexploredMap", 1, g_ini);   /* v34: background (unexplored map) on/off */
        g_mm_welt   = GetPrivateProfileIntA("Minimap", "WorldSize", 0, g_ini);   /* 0 = automatic (3072/6144) */
        GetPrivateProfileStringA("Minimap", "OutlineColor", "FFE080", s, sizeof(s), g_ini);
        for (c = 0, k = 0; s[k]; k++) { char ch = s[k]; int v = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : -1;
            if (v >= 0) c = c << 4 | v; }
        g_mm_kcol = 0xFF000000 | (c & 0xFFFFFF);
    }
    timeBeginPeriod(1);
    logw("dragon_gfx.dll " GFX_VER " geladen");
    if (cfg.res_on) {
        char b[160]; set_game_registry();
        wsprintfA(b, "Aufloesung: real %dx%d, Spiel %dx%d (UI %d%%), Modus %d (0 Vollbild, 1 Fenster, 2 randlos)", cfg.res_w, cfg.res_h, g_gw, g_gh, cfg.uipct, cfg.mode); logw(b);
    }
}

/* --- VTable hooks ------------------------------------------------------ */
#define VT(o) (*(void ***)(o))
static void *hook_slot(void **vt, int idx, void *fn)
{
    void **slot = &vt[idx], *old = *slot; DWORD op;
    if (old == fn) return 0;
    VirtualProtect(slot, 4, 0x04 /*PAGE_READWRITE*/, &op); *slot = fn; VirtualProtect(slot, 4, op, &op);
    return old;
}

typedef HRESULT (WINAPI *PFN_CreateDevice)(void*, UINT, DWORD, HWND, DWORD, void*, void**);
typedef HRESULT (WINAPI *PFN_Present)(void*, const void*, const void*, HWND, const void*);
typedef HRESULT (WINAPI *PFN_Reset)(void*, void*);
typedef HRESULT (WINAPI *PFN_v)(void*);
typedef HRESULT (WINAPI *PFN_u)(void*, DWORD);
typedef HRESULT (WINAPI *PFN_uu)(void*, DWORD, DWORD);
typedef HRESULT (WINAPI *PFN_up)(void*, DWORD, DWORD*);
typedef HRESULT (WINAPI *PFN_uup)(void*, DWORD, DWORD, DWORD*);
typedef HRESULT (WINAPI *PFN_uuu)(void*, DWORD, DWORD, DWORD);
typedef HRESULT (WINAPI *PFN_p)(void*, DWORD*);
typedef HRESULT (WINAPI *PFN_upp)(void*, DWORD, void**);
typedef HRESULT (WINAPI *PFN_upv)(void*, DWORD, void*);
typedef HRESULT (WINAPI *PFN_vp)(void*, void*);
typedef HRESULT (WINAPI *PFN_DrawUP)(void*, DWORD, UINT, const void*, UINT);

/* ======================================================================= */
/* Hor+ : inline hook on Renderer::SetProjection(hFOV, vFOV, near, far) */
/* VA 0x4B3F80, thiscall, degrees. vFOV<=0 => the game derives vFOV from hFOV */
/* and W/H (Vert-). We convert hFOV so that vFOV matches the 4:3 value.*/
/* Explicit pairs (vFOV>0: portraits/menu viewports) stay unchanged. */
/* ======================================================================= */
#define SETPROJ_VA 0x4B3F80
static const BYTE setproj_orig[6] = { 0x8B, 0x44, 0x24, 0x10, 0x56, 0x57 };
typedef void (__thiscall *PFN_SetProj)(void*, float, float, float, float);
static PFN_SetProj o_SetProj;
static void *g_rend;                          /* renderer object (this) */
static struct { float in, out; int kind; float menu; } g_fovmap[32];   /* kind 1 = main camera (vFOV auto), 2 = fixed pair */
static int g_fovmap_n;
static float g_last_h = 70.0f, g_last_n, g_last_f; static int g_have_last;

static float g_menu_a;    /* >0: menu stage active, aspect ratio of the content (e.g. 1.333) */
static int fov_lookup(float out, float *in, float *menu)
{
    int i; for (i = 0; i < g_fovmap_n; i++) if (g_fovmap[i].out == out) { *in = g_fovmap[i].in; *menu = g_fovmap[i].menu; return g_fovmap[i].kind; }
    return 0;
}
static void fov_store(float in, float out, int kind, float menu)
{
    static int ring; int i, j;
    for (i = 0; i < g_fovmap_n; i++) if (g_fovmap[i].in == in && g_fovmap[i].out == out && g_fovmap[i].kind == kind) { if (menu > 0) g_fovmap[i].menu = menu; return; }
    j = g_fovmap_n < 32 ? g_fovmap_n++ : (ring++ & 31);
    g_fovmap[j].in = in; g_fovmap[j].out = out; g_fovmap[j].kind = kind; g_fovmap[j].menu = menu;
}
/* call sites of the menu cameras (return addresses after call 0x4B3F80) */
static int is_menu_caller(DWORD ra)
{ return ra == 0x4DA151 || ra == 0x4DA560 || ra == 0x4DB672 || ra == 0x4DF6C8 || ra == 0x4E22AA; }
/* scale tan(h/2) by factor k */
static float fov_scale(float h, double k)
{
    double r = 2.0 * xatan(xtan(h * 0.5 * DEG2RAD) * k) / DEG2RAD;
    return (float)(r > 170.0 ? 170.0 : r);
}

/* Idempotence by marker: corrected values carry the signature 0x2A5 in the lowest 10 mantissa bits
   (deviation < 0.01 %). If the game passes back a stored value (save/restore, [+0x1290]),
   it is forwarded unchanged -> no build-up, no matter how many different values the camera uses. */
#define FOV_MASK 0x3FF
#define FOV_SIG  0x2A5
static int fov_marked(float f) { union { float f; DWORD u; } x; x.f = f; return (x.u & FOV_MASK) == FOV_SIG; }
static float fov_mark(float f) { union { float f; DWORD u; } x; x.f = f; x.u = (x.u & ~FOV_MASK) | FOV_SIG; return x.f; }

/* Uncorrected FOV value of the current main camera projection. The camera initialisation (0x4398EF)
   reads it here instead of from Renderer+0x1290 (which holds the corrected value for culling/effects). */
static float g_cam_base = 70.0f;
/* v0.64: terrain range. 0x5731E0 builds the view frustum for the terrain (Landscape 0x58A250) with
   range min(FarPlane, Zoom[camera+0x70C] * ObjectsFarPlane). Patch 0x573215 fmul [ebx+0x12A0] -> fmul [g_land_k];
   g_land_k = 1e6 (range = FarPlane) or ObjectsFarPlane (original), set in land_update(). */
static float g_land_k = 1e6f; static int g_land_ok, g_land_reread;   /* v0.74: 1 = read the registry in the next frame */
static void install_land_patch(void)
{
    static const BYTE orig[6] = { 0xD8, 0x8B, 0xA0, 0x12, 0x00, 0x00 };   /* fmul dword ptr [ebx+0x12A0] */
    BYTE *p = (BYTE *)0x573215; DWORD op; int i;
    for (i = 0; i < 6; i++) if (p[i] != orig[i]) { logw("FEHLER: Gelaende-Bytes unerwartet, Patch 0x573215 aus"); return; }
    VirtualProtect(p, 6, 0x40, &op);
    p[0] = 0xD8; p[1] = 0x0D; *(DWORD *)(p + 2) = (DWORD)&g_land_k;      /* fmul dword ptr [g_land_k] */
    VirtualProtect(p, 6, op, &op);
    g_land_ok = 1; logw("Gelaende-Patch aktiv (0x573215)");
}
/* v1.28: terrain texture detail. The ground texture is a pyramid of tiles (object 0x954A10, 32 levels of 0x434 bytes from +0x14; tile of
   level n = 2^n cells, always 256x256 texels). Around the camera only +-radius tiles of each level are used (radius 1, levels 5/6: 2), so
   on current screens a texel covers 3-4 pixels. 0x5391E0(obj, camera position) works out these areas once per frame (call 0x559A82):
   hk_tq_area raises the radius (level +8) and the height limit (level +0x10, for the real instead of the logical resolution) only during
   this call. 0x5385B0 allocates the tile list of a level when an area is loaded (calls 0x53AC3D/0x53AE30): hk_tq_alloc makes it big enough
   (level +0x18), otherwise tiles would be rebuilt every frame. Limit: the game's table of visible tiles 0x953980 has 512 entries. A radius
   of 4 gives at most 81 + 6 * 65 + 21 = 492 tiles; the camera zoom widens the area too, so the radius is lowered until radius + zoom <= 4. */
#define TQ_OBJ ((BYTE *)0x954A10)
static void __fastcall hk_tq_alloc(BYTE *t, void *edx, void *hdr)
{
    int lv = *(int *)(t + 0x1C), top = *(int *)(TQ_OBJ + 0x8698), d = top - lv, want = 9 * 9 * 2; (void)edx;
    if (lv >= 0 && lv < 32 && t == TQ_OBJ + 0x14 + lv * 0x434 && d > 0 && d < 16 && *(int *)(t + 4) && !*(int *)(t + 0x14)) {
        if (d < 5 && want > 1 << (2 * d)) want = 1 << (2 * d);   /* not more than the whole area has */
        if (*(int *)(t + 0x18) < want) *(int *)(t + 0x18) = want;
    }
    ((void (__thiscall *)(void*, void*))0x5385B0)(t, hdr);
}
static void __fastcall hk_tq_area(BYTE *o, void *edx, float *cam)
{
    int r0[32], lv, n = *(int *)0x752098, top = *(int *)(o + 0x8698), on = g_tq > 0; float h0[32], zoom, fov, z = 1, hk = g_scale_on ? cfg.uipct / 100.0f : 1; (void)edx;
    if (n > g_tq_max && n < 4096) { char b[80]; if (n / 100 > g_tq_max / 100) { wsprintfA(b, "Gelaende-Kacheln: %d in einem Bild (Grenze 512, Stufe %d)", n, g_tq); logw(b); } g_tq_max = n; }
    if (n > 500 && g_tq > 1) { g_tq--; logw("Gelaende-Texturen: Grenze fast erreicht -> eine Stufe weniger"); }
    if (on) {   /* same zoom factor as in 0x5391E0: tan(fov/2) / tan(fov/2/zoom) */
        BYTE *app = *(BYTE **)0x65AF70, *rn = app ? *(BYTE **)(app + 8) : 0;
        zoom = ((float (__cdecl *)(void))0x4B12C0)(); fov = rn ? *(float *)(rn + 0x1290) * 0.008726646f : 0;
        if (zoom > 0.01f && fov > 0.01f && fov < 1.5f && fov / zoom < 1.5f) z = (float)(xtan(fov) / xtan(fov / zoom)); else on = 0;
        if (!(z > 0.01f && z < 100)) on = 0;
    }
    if (on) for (lv = 0; lv < 32; lv++) {
        BYTE *t = o + 0x14 + lv * 0x434; int r, w, cnt, d = top - lv;
        r = r0[lv] = *(int *)(t + 8); h0[lv] = *(float *)(t + 0x10);
        if (lv >= top || !*(int *)(t + 4) || r < 1 || r > 8) continue;
        for (r = g_tq + 1; r > r0[lv]; r--) {
            w = (int)((r + 0.5f) * z + 0.01f); if (w > 4) continue;
            cnt = (2 * w + 1) * (2 * w + 1); if (d < 5 && cnt > 1 << (2 * d)) cnt = 1 << (2 * d);
            if (*(int *)(t + 0x14) || *(int *)(t + 0x18) >= cnt) break;   /* all tiles loaded, or the list is big enough */
        }
        if (r > r0[lv]) *(int *)(t + 8) = r;
        *(float *)(t + 0x10) = h0[lv] * hk;
    }
    ((void (__thiscall *)(void*, float*))0x5391E0)(o, cam);
    if (on) for (lv = 0; lv < 32; lv++) { BYTE *t = o + 0x14 + lv * 0x434; *(int *)(t + 8) = r0[lv]; *(float *)(t + 0x10) = h0[lv]; }
}
static void install_tq_hooks(void)
{
    static const struct { DWORD at, to; void *fn; } c[3] = { { 0x53AC3D, 0x5385B0, (void *)hk_tq_alloc }, { 0x53AE30, 0x5385B0, (void *)hk_tq_alloc }, { 0x559A82, 0x5391E0, (void *)hk_tq_area } };
    DWORD op; int i;
    for (i = 0; i < 3; i++) { BYTE *p = (BYTE *)c[i].at; if (p[0] != 0xE8 || *(DWORD *)(p + 1) != c[i].to - (c[i].at + 5)) { logw("FEHLER: Bytes unerwartet, Gelaende-Texturen aus (0x53AC3D/0x53AE30/0x559A82)"); return; } }
    for (i = 0; i < 3; i++) { BYTE *p = (BYTE *)c[i].at; VirtualProtect(p, 5, 0x40, &op); *(DWORD *)(p + 1) = (DWORD)c[i].fn - (c[i].at + 5); VirtualProtect(p, 5, op, &op); }
    g_tq_ok = 1; logw("Gelaende-Textur-Hooks aktiv (0x53AC3D/0x53AE30/0x559A82)");
}
/* v1.29: ground in few draw calls. 0x54EA40(land) fills the dynamic index buffer [land+0x60] (0x5FFFA bytes, 16 bit) with triangle fans, fan i =
   indices 0x711C40[i] .. 0x711C40[i+1], count 0x7520A0. The game draws every fan with its own call (about 2900 per frame) although the texture
   changes only about 40 times. hk_lb_build lets the game write into normal memory (stand-in index buffer, only Lock/Unlock are used there),
   then copies the fans to the real buffer and appends the same triangles as lists. The two draw loops (0x53E7C0 ground tiles, 0x53EA70 light
   maps) are replaced by one call for all fans of a texture. Same triangles, same order. If the lists do not fit, the fans are drawn as before. */
#define LB_BYTES 0x5FFFA
#define LB_FANS 0x10000
static WORD g_lb_ix[LB_BYTES / 2 + 1]; static DWORD g_lb_st[LB_FANS + 1], g_lb_n, g_lb_calls, g_lb_log;
static HRESULT WINAPI lb_lock(void *o, UINT off, UINT size, BYTE **out, DWORD fl) { *out = (BYTE *)g_lb_ix; return 0; }
static HRESULT WINAPI lb_unlock(void *o) { return 0; }
static void *g_lb_vt[16] = { [11] = (void *)lb_lock, [12] = (void *)lb_unlock };
static struct { void **vt; } g_lb_fake = { g_lb_vt };
static void __fastcall hk_lb_build(BYTE *land)
{
    void (__fastcall *org)(BYTE *) = (void (__fastcall *)(BYTE *))0x54EA40;
    const DWORD *fs = (const DWORD *)0x711C40; void *ib = *(void **)(land + 0x60); BYTE *dst = 0; WORD *w; DWORD n, tot, i, k, e, o, lst;
    if (g_lb_n && g_lb_n > g_lb_log + g_lb_log / 2) { char b[80]; g_lb_log = g_lb_n; wsprintfA(b, "Gelaende-Zeichnen: %u Faecher in %u Aufrufen", g_lb_n, g_lb_calls); logw(b); }
    g_lb_n = g_lb_calls = 0;
    if (!g_lb || !ib) { org(land); return; }
    *(void **)(land + 0x60) = &g_lb_fake; org(land); *(void **)(land + 0x60) = ib;
    n = *(DWORD *)0x7520A0; tot = *(DWORD *)0x7520A4;
    if (tot > LB_BYTES / 2) tot = LB_BYTES / 2;
    if (((HRESULT (WINAPI *)(void*, UINT, UINT, BYTE**, DWORD))VT(ib)[11])(ib, 0, LB_BYTES, &dst, 0x2000) < 0 || !dst) {   /* v1.35: must not happen; from the next frame on like the game */
        g_lb = 0; logw("FEHLER: Boden-Indexpuffer nicht beschreibbar, Gelaende-Zusammenfassung aus"); return; }
    memcpy(dst, g_lb_ix, tot * 2);
    w = (WORD *)dst; o = tot;
    if (n && n <= LB_FANS) {
        for (i = 0; i < n; i++) {
            g_lb_st[i] = o; k = fs[i]; e = fs[i + 1];
            if (e > tot || k > e) break;
            if (e - k < 3) continue;
            lst = (e - k - 2) * 3; if (o + lst > LB_BYTES / 2) break;
            { WORD c = g_lb_ix[k]; for (k++; k + 1 < e; k++) { w[o++] = g_lb_ix[k]; w[o++] = g_lb_ix[k + 1]; w[o++] = c; } }
        }
        if (i == n) { g_lb_st[n] = o; g_lb_n = n; }
    }
    ((PFN_v)VT(ib)[12])(ib);
}
static void lb_draw(void *d, DWORD a, DWORD b)   /* fans a .. b-1 */
{
    typedef HRESULT (WINAPI *DIP)(void*, DWORD, UINT, UINT, UINT, UINT);
    const DWORD *fs = (const DWORD *)0x711C40; DWORD nv = *(DWORD *)0x7520B0;
    if (b <= g_lb_n) { DWORD pc = (g_lb_st[b] - g_lb_st[a]) / 3; g_lb_calls++; if (pc) ((DIP)VT(d)[71])(d, 4, 0, nv, g_lb_st[a], pc); return; }
    for (; a < b; a++) ((DIP)VT(d)[71])(d, 6, 0, nv, fs[a], fs[a + 1] - fs[a] - 2);
}
static void af_land(void *d);
static void __cdecl lb_tile(void *d, DWORD a, DWORD b) { af_land(d); lb_draw(d, a, b); }
static void __cdecl lb_light(void *d, DWORD a, DWORD b) { lb_draw(d, a, b); }
static int lb_diff(const void *a, const void *b, int n) { const BYTE *p = a, *q = b; while (n--) if (*p++ != *q++) return 1; return 0; }
static void install_lb_hooks(void)
{
    /* 0x53E7C0: esi = device, ebx = first fan, edi = end; 0x53EA70: esi = device, edi = first fan, ebp = end */
    static const BYTE o1[7] = { 0x8B, 0x04, 0x9D, 0x40, 0x1C, 0x71, 0x00 }, o2[7] = { 0x8B, 0x04, 0xBD, 0x40, 0x1C, 0x71, 0x00 };
    static const BYTE call[6] = { 0xFF, 0x92, 0x1C, 0x01, 0x00, 0x00 };
    BYTE *p0 = (BYTE *)0x53EB07, *p1 = (BYTE *)0x53E7C0, *p2 = (BYTE *)0x53EA70, c[15]; DWORD op;
    if (p0[0] != 0xE8 || *(DWORD *)(p0 + 1) != 0x54EA40 - 0x53EB0C || lb_diff(p1, o1, 7) || lb_diff(p2, o2, 7) || lb_diff((void *)0x53E7E2, call, 6) || lb_diff((void *)0x53EA92, call, 6)) {
        logw("FEHLER: Bytes unerwartet, Gelaende-Zusammenfassung aus (0x53EB07/0x53E7C0/0x53EA70)"); return; }
    c[0] = 0x57; c[1] = 0x53; c[2] = 0x56; c[3] = 0xE8; *(DWORD *)(c + 4) = (DWORD)lb_tile - (0x53E7C0 + 8);   /* push edi, ebx, esi; call */
    c[8] = 0x83; c[9] = 0xC4; c[10] = 0x0C; c[11] = 0x8B; c[12] = 0xDF; c[13] = 0xEB; c[14] = 0x53E7ED - (0x53E7C0 + 15);   /* add esp,12; mov ebx,edi; jmp */
    VirtualProtect(p1, 15, 0x40, &op); memcpy(p1, c, 15); VirtualProtect(p1, 15, op, &op);
    c[0] = 0x55; c[1] = 0x57; *(DWORD *)(c + 4) = (DWORD)lb_light - (0x53EA70 + 8);   /* push ebp, edi, esi; call */
    c[11] = 0xEB; c[12] = 0x53EA9D - (0x53EA70 + 13);   /* add esp,12; jmp */
    VirtualProtect(p2, 13, 0x40, &op); memcpy(p2, c, 13); VirtualProtect(p2, 13, op, &op);
    VirtualProtect(p0, 5, 0x40, &op); *(DWORD *)(p0 + 1) = (DWORD)hk_lb_build - 0x53EB0C; VirtualProtect(p0, 5, op, &op);
    logw(g_lb ? "Gelaende-Zusammenfassung aktiv (0x53EB07/0x53E7C0/0x53EA70)" : "Gelaende-Zusammenfassung per INI aus");
}
/* v0.94: shadow resolution per type. 0x473800(shadowObj) computes the shadow level floor(dist * LODs / FastShadowDistance)
   and stores it at 0x47387E in [obj+0xB8] (level n = TextureSize >> n, >= LODs = simplified shadow). The patch calls
   dg_sh_level first: level mapped back to the 3-step distance grid (so more LODs only add smaller sizes), then raised
   to the minimum level of the owner's category. shadowObj+0x9C = owner E (vtable 0x61D140, type +0xB8, side +0x120:
   1 player, 2 civilian, 3 monster, 4 human); lair if [desc+0x80] != 0, desc = [[[App+0x4C]+0xC] + type*4]. */
static int shc_cat(const BYTE *E)
{
    const BYTE *app = *(const BYTE **)0x65AF70, *tm, *desc = 0; int side, type, n;
    if (!E || *(const DWORD *)E != 0x61D140) return NSHC;
    side = *(const int *)(E + 0x120); type = *(const int *)(E + 0xB8);
    if (app && (tm = *(const BYTE **)(app + 0x4C)) && (n = *(const int *)tm) > 0 && type >= 0 && type < n && *(BYTE *const *)(tm + 0xC))
        desc = (*(const BYTE *const *const *)(tm + 0xC))[type];
    if (desc && *(void *const *)(desc + 0x80)) return SHC_LAIR;
    return side == 1 ? SHC_DRAGON : side == 2 ? SHC_CIV : side == 3 ? SHC_CREATURE : side == 4 ? SHC_HUMAN : NSHC;
}
int dg_sh_level(int lvl, BYTE *obj) __asm__("_dg_sh_level");
int dg_sh_level(int lvl, BYTE *obj)
{
    const BYTE *app = *(const BYTE **)0x65AF70, *mr; int lods, ts, eff, c, m, r;
    if (!app || !(mr = *(const BYTE **)(app + 0x48))) return lvl;
    lods = *(const int *)(mr + 0x2B0); ts = *(const int *)(mr + 0x2B8);
    if (lods <= 0) return lvl;
    eff = lvl >= lods ? lods : lods > 3 ? lvl * 3 / lods : lvl;   /* same distance steps as with 3 LODs */
    c = shc_cat(*(BYTE **)(obj + 0x9C)); g_shc_cnt[c]++;
    if (c >= NSHC || !(r = g_shc[c]) || eff >= lods) return eff;
    if (r < 0) return lods;                                      /* simplified shadow */
    for (m = 0; m < lods - 1 && (ts >> m) > r; m++) {}           /* minimum level = largest size <= r (or the smallest one) */
    return eff > m ? eff : m;
}
void dg_sh_stub(void) __asm__("_dg_sh_stub");
__asm__(".text\n.globl _dg_sh_stub\n_dg_sh_stub:\n"
        "  pushl %ecx\n  pushl %edx\n  pushl %edi\n  pushl %eax\n  call _dg_sh_level\n  addl $8, %esp\n"
        "  popl %edx\n  popl %ecx\n  movl %eax, 0xB8(%edi)\n  ret\n");
static void install_shc_patch(void)
{
    static const BYTE orig[6] = { 0x89, 0x87, 0xB8, 0x00, 0x00, 0x00 };   /* mov [edi+0xB8], eax */
    BYTE *p = (BYTE *)0x47387E; DWORD op; int i;
    for (i = 0; i < 6; i++) if (p[i] != orig[i]) { logw("FEHLER: Bytes bei 0x47387E unerwartet, Schatten je Typ aus"); return; }
    VirtualProtect(p, 6, 0x40, &op);
    p[0] = 0xE8; *(DWORD *)(p + 1) = (DWORD)dg_sh_stub - (DWORD)(p + 5); p[5] = 0x90;
    VirtualProtect(p, 6, op, &op);
    logw("Schatten-je-Typ-Patch aktiv (0x47387E)");
}
/* v0.96: minimap texture copy ring. The HUD update calls 0x4EFD00 every frame (call at 0x4F6FEC); it rewrites the two
   minimap textures (MANAGED, entry = [hud+0x54A8] + [hud+0x54B4]*0x54, textures +0x1C / +0x38) with LockRect. Drawing a
   changed MANAGED texture makes the runtime upload it, and the CPU waits for the GPU (minimap off = +25 FPS).
   Now: after the update the content is read (LockRect READONLY on the system copy, no wait), copied into a SYSTEMMEM
   stage and sent with UpdateTexture into the next of 3 DEFAULT textures (last used 3 frames ago -> no wait).
   hk_STex binds that copy instead of the original, so the original is never uploaded. [Minimap] TexCopy (1 = on). */
static void *g_dev3d;
typedef struct { void *src, *stage, *ring[3]; UINT w, h, fmt, lv; int cur, bad, valid; } MMT;   /* v1.00: valid = at least one copy done */
static MMT g_mmt[2]; static int g_mmt_ok;
typedef HRESULT (WINAPI *PFN_CTEX)(void*, UINT, UINT, UINT, DWORD, DWORD, DWORD, void**);
typedef HRESULT (WINAPI *PFN_LRECT)(void*, UINT, int*, const void*, DWORD);
static void mmt_free(MMT *m)
{
    int i; if (m->stage) ((PFN_v)VT(m->stage)[2])(m->stage);
    for (i = 0; i < 3; i++) if (m->ring[i]) ((PFN_v)VT(m->ring[i])[2])(m->ring[i]);
    memset(m, 0, sizeof(*m));
}
static void mmt_release_all(void) { mmt_free(&g_mmt[0]); mmt_free(&g_mmt[1]); }
static void mmt_fail(MMT *m, const char *what, HRESULT hr)   /* v1.00: fall back to the original texture, note why */
{ char b[96]; m->bad = 1; m->valid = 0; wsprintfA(b, "Minimap-Kopie: %s fehlgeschlagen hr=0x%08X -> Original", what, hr); logw(b); }
static void *mmt_cur(void *t)   /* copy to bind instead of t (or t itself) */
{
    int i; if (!t || !g_mmt_on) return t;
    for (i = 0; i < 2; i++) if (g_mmt[i].src == t && !g_mmt[i].bad && g_mmt[i].valid && g_mmt[i].ring[g_mmt[i].cur]) return g_mmt[i].ring[g_mmt[i].cur];   /* v1.00: only after a successful copy */
    return t;
}
static void mmt_update(MMT *m, void *src)
{
    DWORD sd[8]; UINT L, y, bpp, rows, rb; int i, ls[2], ld[2], nx; HRESULT hr;
    if (!src || !g_dev3d) return;
    if (src != m->src) { mmt_free(m); m->src = src; }
    if (m->bad) return;
    if (!m->stage) {
        if (((HRESULT (WINAPI *)(void*, UINT, DWORD*))VT(src)[14])(src, 0, sd) < 0 || sd[3] != 1 /*MANAGED*/) { m->bad = 1; return; }
        m->fmt = sd[0]; m->w = sd[6]; m->h = sd[7]; m->lv = ((DWORD (WINAPI *)(void*))VT(src)[13])(src);
        bpp = m->fmt == 21 || m->fmt == 22 ? 4 : m->fmt == 23 || m->fmt == 24 || m->fmt == 25 || m->fmt == 26 ? 2 : 0;
        if (!bpp || !m->lv || m->lv > 12) { m->bad = 1; logw("Minimap-Kopie: Texturformat nicht unterstuetzt -> Original"); return; }
        if (((PFN_CTEX)VT(g_dev3d)[20])(g_dev3d, m->w, m->h, m->lv, 0, m->fmt, 2 /*SYSTEMMEM*/, &m->stage) < 0) { m->stage = 0; m->bad = 1; return; }
        for (i = 0; i < 3; i++) if (((PFN_CTEX)VT(g_dev3d)[20])(g_dev3d, m->w, m->h, m->lv, 0, m->fmt, 0 /*DEFAULT*/, &m->ring[i]) < 0) {
            m->ring[i] = 0; m->bad = 1; logw("Minimap-Kopie: Textur nicht anlegbar -> Original"); return; }
        { char b[96]; wsprintfA(b, "Minimap-Kopie aktiv: %ux%u Format %u, %u Stufen", m->w, m->h, m->fmt, m->lv); logw(b); }
    }
    bpp = m->fmt == 21 || m->fmt == 22 ? 4 : 2;
    for (L = 0; L < m->lv; L++) {
        rows = m->h >> L; rb = (m->w >> L) * bpp; if (!rows) rows = 1; if (!rb) rb = bpp;
        if ((hr = ((PFN_LRECT)VT(src)[16])(src, L, ls, 0, 0x10 /*READONLY*/)) < 0 || !ls[1]) { mmt_fail(m, "LockRect Original", hr); return; }
        if ((hr = ((PFN_LRECT)VT(m->stage)[16])(m->stage, L, ld, 0, 0)) < 0 || !ld[1]) {
            ((HRESULT (WINAPI *)(void*, UINT))VT(src)[17])(src, L); mmt_fail(m, "LockRect Kopie", hr); return; }
        for (y = 0; y < rows; y++) memcpy((BYTE *)ld[1] + y * ld[0], (const BYTE *)ls[1] + y * ls[0], rb);
        ((HRESULT (WINAPI *)(void*, UINT))VT(m->stage)[17])(m->stage, L); ((HRESULT (WINAPI *)(void*, UINT))VT(src)[17])(src, L);
    }
    nx = (m->cur + 1) % 3;
    if ((hr = ((HRESULT (WINAPI *)(void*, void*, void*))VT(g_dev3d)[29])(g_dev3d, m->stage, m->ring[nx])) >= 0) { m->cur = nx; m->valid = 1; }
    else mmt_fail(m, "UpdateTexture", hr);   /* v1.00: never bind an empty copy */
}
static void __thiscall dg_mm_upd(void *self)
{
    BYTE *e; int idx;
    ((void (__thiscall *)(void *))0x4EFD00)(self);   /* original update (every frame) */
    if (!g_mmt_on || !self || !*(BYTE **)((BYTE *)self + 0x54A8) || (idx = *(int *)((BYTE *)self + 0x54B4)) < 0) return;
    e = *(BYTE **)((BYTE *)self + 0x54A8) + idx * 0x54;
    mmt_update(&g_mmt[0], *(void **)(e + 0x1C));
    mmt_update(&g_mmt[1], *(void **)(e + 0x38));
}
static void install_mmupd_patch(void)
{
    static const BYTE orig[5] = { 0xE8, 0x0F, 0x8D, 0xFF, 0xFF };   /* call 0x4EFD00 */
    BYTE *p = (BYTE *)0x4F6FEC; DWORD op; int i;
    for (i = 0; i < 5; i++) if (p[i] != orig[i]) { logw("FEHLER: Bytes bei 0x4F6FEC unerwartet, Minimap-Kopie aus"); return; }
    VirtualProtect(p, 5, 0x40, &op);
    *(DWORD *)(p + 1) = (DWORD)dg_mm_upd - (DWORD)(p + 5);
    VirtualProtect(p, 5, op, &op);
    g_mmt_ok = 1; logw("Minimap-Kopie-Hook aktiv (0x4F6FEC)");
}
/* v0.65: the renderer's FarPlane(+0x129C)/ObjectsFarPlane(+0x12A0) were 1000/900 in game despite registry 6000
   (SetProjection writes its far argument to +0x129C, loading 0x4B4780 sets both). With FullTerrain the
   registry values are enforced every frame.
   v0.75: enforced exactly (also lower) - a savegame (0x4B4780) brings its own values (e.g. 9000).
   The fog (0x4B32D0, thiscall renderer, normally called from SetProjection) uses FOGSTART = [+0x5F8] * FarPlane,
   FOGEND = FarPlane -> after changing FarPlane it is called again so the fog ends at the new view distance. */
static int reg_get_int(const char *name, int def);
static int land_reproj(float far);
static void land_fog(BYTE *r)
{
    static const BYTE orig[4] = { 0x51, 0x56, 0x8B, 0xF1 };   /* push ecx; push esi; mov esi, ecx */
    static int ok = -1; BYTE *p = (BYTE *)0x4B32D0; int i;
    if (ok < 0) { ok = 1; for (i = 0; i < 4; i++) if (p[i] != orig[i]) ok = 0; if (!ok) logw("FEHLER: Nebel-Funktion 0x4B32D0 unerwartet, Nebel nicht angepasst"); }
    if (ok && *(void **)(r + 8)) ((void (__thiscall *)(void *))p)(r);
}
static void land_update(void)   /* per frame */
{
    BYTE *app = *(BYTE **)0x65AF70, *r, *cam; static int logged, rf, ro, tick;
    if (!g_land_ok || !app || !(r = *(BYTE **)(app + 8))) return;
    if ((tick++ & 127) == 0 || g_land_reread) { g_land_reread = 0; rf = reg_get_int("FarPlane", 0); ro = reg_get_int("ObjectsFarPlane", 0); }
    if (g_land_on) {
        int f = (int)*(float *)(r + 0x129C), o = (int)*(float *)(r + 0x12A0), fch = 0;
        if (rf > 0 && rf <= 20000 && rf != f) { *(float *)(r + 0x129C) = (float)rf; fch = 1; }
        if (ro > 0 && ro <= 20000 && ro != o) *(float *)(r + 0x12A0) = (float)ro;
        if (fch || (ro > 0 && ro <= 20000 && ro != o)) { static int n; char b[120];
            if (n < 20) { n++; wsprintfA(b, "Gelaende: Renderer Far %d / ObjFar %d -> Registry %d / %d", f, o, rf, ro); logw(b); } }
        /* v0.77: rebuild the projection (far clip) + fog via SetProjection; menu stage: the game's next SetProjection fixes it */
        if (fch && g_menu_a <= 0.5f && !land_reproj((float)rf)) land_fog(r);
    }
    g_land_k = g_land_on ? 1e6f : *(float *)(r + 0x12A0);
    if (!logged && (cam = *(BYTE **)(app + 0x34))) { char b[120]; logged = 1;
        wsprintfA(b, "Gelaende: FarPlane %d, ObjectsFarPlane %d, Kamera-Zoom %d/1000 -> Original-Reichweite %d", (int)*(float *)(r + 0x129C), (int)*(float *)(r + 0x12A0),
                  (int)(*(float *)(cam + 0x70C) * 1000), (int)(*(float *)(cam + 0x70C) * *(float *)(r + 0x12A0))); logw(b); }
}

#define CAMINIT_VA 0x4398EF
static void install_caminit_patch(void)
{
    static const BYTE orig[6] = { 0xD9, 0x81, 0x90, 0x12, 0x00, 0x00 };   /* fld dword ptr [ecx+0x1290] */
    BYTE *p = (BYTE *)CAMINIT_VA; DWORD op; int i;
    for (i = 0; i < 6; i++) if (p[i] != orig[i]) { logw("FEHLER: Kamera-Init-Bytes unerwartet, Patch 0x4398EF aus"); return; }
    VirtualProtect(p, 6, 0x40, &op);
    p[0] = 0xD9; p[1] = 0x05; *(DWORD *)(p + 2) = (DWORD)&g_cam_base;    /* fld dword ptr [g_cam_base] */
    VirtualProtect(p, 6, op, &op);
    logw("Kamera-Init-Patch aktiv (0x4398EF)");
}

/* v23: static D3DX (0x5D7480 CPU detection, on every D3DX object 0x5D3F70) loads advapi32 every time via
   LoadLibraryA (0x5D68AE) and frees it via FreeLibrary (0x5D68D1) -> file search in the middle of the game.
   advapi32 is already loaded: get the handle via GetModuleHandleA, skip the free. INI [Graphics] D3DXFix=0 = off. */
static HMODULE WINAPI d3dx_loadlib(const char *n) { HMODULE h = GetModuleHandleA(n); return h ? h : LoadLibraryA(n); }
static BOOL WINAPI d3dx_free(HMODULE h) { (void)h; return 1; }
static void *g_d3dx_ll = (void *)d3dx_loadlib, *g_d3dx_fl = (void *)d3dx_free;
static void install_d3dx_fix(void)
{   /* v26: user32 as well (0x5D680C/0x5D6831, func. 0x5D67A0) - cause of the hitches after terrain spells */
    static const DWORD site[4] = { 0x5D68AE, 0x5D68D1, 0x5D680C, 0x5D6831 }, imp[4] = { 0x61B0F8, 0x61B0F4, 0x61B0F8, 0x61B0F4 };
    int i, ok = 0; DWORD op; char l[160];
    if (!GetPrivateProfileIntA("Graphics", "D3DXFix", 1, g_ini)) return;
    for (i = 0; i < 4; i += 2) {
        BYTE *a = (BYTE *)site[i], *b = (BYTE *)site[i + 1];
        if (a[0] != 0xFF || a[1] != 0x15 || *(DWORD *)(a + 2) != imp[i] || b[0] != 0xFF || b[1] != 0x15 || *(DWORD *)(b + 2) != imp[i + 1])
            { wsprintfA(l, "FEHLER: D3DX-Bytes bei %08X unerwartet, Teil uebersprungen", site[i]); logw(l); continue; }
        VirtualProtect(a, 6, 0x40, &op); *(DWORD *)(a + 2) = (DWORD)&g_d3dx_ll; VirtualProtect(a, 6, op, &op);
        VirtualProtect(b, 6, 0x40, &op); *(DWORD *)(b + 2) = (DWORD)&g_d3dx_fl; VirtualProtect(b, 6, op, &op);
        ok++;
    }
    wsprintfA(l, "D3DX-Fix aktiv (%d/2: advapi32 0x5D68AE/0x5D68D1, user32 0x5D680C/0x5D6831 -> GetModuleHandle, FreeLibrary aus)", ok); logw(l);
}

/* v27: func. 0x56DFE0 (recalculation after terrain changes, called at 0x46ED71) works until the game time since
   frame start (0x467FD0) > 0.03 s (constant 0x6292D0) -> frames are constantly 30 ms. Own budget from the call:
   now + ShadowBudgetMs. INI [Graphics] ShadowBudgetMs (default 8, 0 = original). */
static double g_shbudget = 0.03, g_shms, g_shtgt, g_shmin = 0.002; static volatile double g_ftbase = 0.008; static volatile int g_sh_act;   /* frame time without recalculation (s) */
/* v45: target FPS adjustable in the overlay (0 = fixed ShadowBudgetMs); g_sh_on = hook installed */
static const int shfps_steps[] = { 0, 30, 45, 60, 75, 90, 100, 120, 144, 165, 200, 240 };
#define NSHFPS ((int)(sizeof(shfps_steps) / sizeof(shfps_steps[0])))
static int g_shstep = 7, g_sh_on;
static void sh_set_step(int st) { g_shstep = st; g_shtgt = shfps_steps[st] > 0 ? 1.0 / shfps_steps[st] : 0; }
typedef int (__thiscall *shfn_t)(void *);
typedef double (__thiscall *gtfn_t)(void *);
static int __fastcall hk_shadow(void *self, void *edx)
{   /* v28: target FPS: fill the frame up to the target time since frame start, at least g_shmin; otherwise fixed budget */
    static int n, idle; static double s_in, s_work, mx_in;
    void *gt = *(void **)0x65AF70; double now = ((gtfn_t)0x467FD0)(gt), end, w; int r;
    (void)edx;
    if (g_shtgt > 0) { double b = g_shtgt - g_ftbase; if (b < g_shmin) b = g_shmin; end = now + b; } else end = now + g_shms;
    g_shbudget = end;
    r = ((shfn_t)0x56DFE0)(self);
    w = ((gtfn_t)0x467FD0)(gt) - now;
    if (w > 0.0005) { g_sh_act = 1; n++; idle = 0; s_in += now; s_work += w; if (now > mx_in) mx_in = now; }
    else if (n && ++idle >= 30) { char l[160];
        wsprintfA(l, "Neuberechnung: %d Bilder, Einstieg avg %d.%d ms (max %d), Arbeit avg %d.%d ms, gesamt %d ms, Basis-Bild %d.%d ms", n,
            (int)(s_in / n * 1000), (int)(s_in / n * 10000) % 10, (int)(mx_in * 1000), (int)(s_work / n * 1000), (int)(s_work / n * 10000) % 10, (int)(s_work * 1000), (int)(g_ftbase * 1000), (int)(g_ftbase * 10000) % 10);
        logw(l); n = 0; s_in = s_work = mx_in = 0; }
    return r;
}
/* v43: game resolution change (App 0x468850 -> call 0x46886A -> Renderer 0x4B6070(w,h,bpp)).
   When started via Steam the game set the real resolution (e.g. 3440x1440) instead of the virtual one -> menu twice as large. */
typedef char (__thiscall *PFN_MODE)(void *, int, int, int);
static char __thiscall hk_mode(void *r, int w, int h, int bpp)
{
    DWORD ca = *(DWORD *)((BYTE *)__builtin_frame_address(0) + 48); int ow = w, oh = h; char ok; static int nlog;
    if (g_scale_on && w > 0 && h > 0 && (w > g_gw || h > g_gh)) { w = g_gw; h = g_gh; }
    ok = ((PFN_MODE)0x4B6070)(r, w, h, bpp);
    if (nlog < 20) { char l[120]; nlog++; wsprintfA(l, "Aufloesungswechsel Spiel %dx%dx%d -> %dx%d (Aufrufer %08X) ok=%d", ow, oh, bpp, w, h, ca, ok); logw(l); }
    return ok;
}
static void install_mode_hook(void)
{
    BYTE *c = (BYTE *)0x46886A; DWORD op;
    if (c[0] != 0xE8 || *(DWORD *)(c + 1) != 0x4B6070 - 0x46886F) { logw("FEHLER: Bytes bei 0x46886A unerwartet, Aufloesungs-Hook aus"); return; }
    VirtualProtect(c, 5, 0x40, &op); *(DWORD *)(c + 1) = (DWORD)hk_mode - 0x46886F; VirtualProtect(c, 5, op, &op);
    logw("Aufloesungs-Hook aktiv (0x46886A)");
}
static void install_shadow_budget(void)
{
    static const DWORD fc[4] = { 0x56E624, 0x56E687, 0x56E6D2, 0x56E791 };
    BYTE *c = (BYTE *)0x46ED71; int i, ms = GetPrivateProfileIntA("Graphics", "ShadowBudgetMs", 8, g_ini), fps = GetPrivateProfileIntA("Graphics", "ShadowTargetFps", 60, g_ini), mn = GetPrivateProfileIntA("Graphics", "ShadowMinMs", 2, g_ini); DWORD op; char l[200];
    if (ms <= 0) return;
    if (ms > 30) ms = 30;
    if (c[0] != 0xE8 || *(DWORD *)(c + 1) != 0x56DFE0 - 0x46ED76) { logw("FEHLER: Bytes bei 0x46ED71 unerwartet, Schatten-Budget aus"); return; }
    for (i = 0; i < 4; i++) { BYTE *p = (BYTE *)fc[i];
        if (p[0] != 0xDC || (p[1] != 0x15 && p[1] != 0x1D) || *(DWORD *)(p + 2) != 0x6292D0) { logw("FEHLER: fcom-Bytes unerwartet, Schatten-Budget aus"); return; } }
    g_shms = ms / 1000.0; if (fps > 0) { if (fps < 20) fps = 20; g_shtgt = 1.0 / fps; } if (mn < 0) mn = 0; if (mn > 30) mn = 30; g_shmin = mn / 1000.0;
    { int k, b = 0; for (k = 1; k < NSHFPS; k++) { int d = shfps_steps[k] - fps, db = shfps_steps[b] - fps; if ((d < 0 ? -d : d) < (db < 0 ? -db : db)) b = k; }
      if (fps <= 0) b = 0; g_shstep = b; g_sh_on = 1; }   /* v45: slider step (nearest); g_shtgt stays exactly as in the INI */
    for (i = 0; i < 4; i++) { BYTE *p = (BYTE *)fc[i]; VirtualProtect(p, 6, 0x40, &op); *(DWORD *)(p + 2) = (DWORD)&g_shbudget; VirtualProtect(p, 6, op, &op); }
    VirtualProtect(c, 5, 0x40, &op); *(DWORD *)(c + 1) = (DWORD)hk_shadow - 0x46ED76; VirtualProtect(c, 5, op, &op);
    if (g_shtgt > 0) wsprintfA(l, "Schatten-Budget aktiv: Ziel %d FPS (Arbeit = %d.%d ms minus normale Bildzeit, min %d ms; Original 30 ms ab Bildbeginn)", fps, (int)(g_shtgt * 1000), (int)(g_shtgt * 10000) % 10, mn);
    else wsprintfA(l, "Schatten-Budget aktiv: fest %d ms ab Aufruf (Original 30 ms ab Bildbeginn)", ms);
    logw(l);
}

/* v1.17: FOV factor of the main camera: FOV slider, in photo mode the photo FOV divided by the zoom */
static double fov_mul(void) { return g_photo ? ph_fovp[g_ph_fov] / 100.0 * 10.0 / ph_zoom10[g_ph_zoom] : fov_steps[cfg.fovstep] / 100.0; }
static int g_capturing; static void capw(const char *s); static void stage_update(void);
static void cap_proj(float h0, float v, float h, DWORD ra, float menu)
{ char b[120]; if (!g_capturing) return;
  wsprintfA(b, "PROJ h=%d v=%d -> h=%d  ra=%08X menu_a=%d (x1000)", (int)(h0 * 10), (int)(v * 10), (int)(h * 10), ra, (int)(menu * 1000)); capw(b); }
static void __thiscall hk_SetProj(void *self, float h, float v, float n, float f)
{
    int w = ((int *)self)[0x514 / 4], hh = ((int *)self)[0x518 / 4]; float base, menu = 0;
    DWORD ra = (DWORD)__builtin_return_address(0);
    double k = (w > 0 && hh > 0) ? 0.75 * w / hh : 1.0;      /* widescreen factor relative to 4:3 */
    g_rend = self;
    if (!cfg.horplus || h <= 0.0f || h >= 179.0f) { o_SetProj(self, h, v, n, f); return; }
    if (fov_marked(h)) {                                      /* already corrected (passed back) */
        int kd = fov_lookup(h, &base, &menu); float h0 = h;
        if (kd == 1 || (kd == 2 && menu > 0)) g_menu_a = menu; /* v42: fixed non-menu pairs leave the stage alone (otherwise it flickers) */
        if (kd == 2 && menu <= 0 && g_menu_a > 0.5f) {        /* v42: inside the stage without Hor+ (it gets squeezed anyway) */
            float o2 = fov_mark(base); fov_store(base, o2, 2, 0); h = o2;
        } else if (kd == 2 && menu <= 0 && h != fov_mark(fov_scale(base, k))) {   /* outside with Hor+ again */
            float o2 = fov_mark(fov_scale(base, k)); fov_store(base, o2, 2, 0); h = o2;
        }
        if (kd == 1) g_cam_base = base;
        if (!kd && v <= 0.0f)                                 /* foreign marked value (e.g. from a savegame) -> recalculate */
        { h = fov_mark(fov_scale(g_cam_base, k * fov_mul())); fov_store(g_cam_base, h, 1, 0); g_menu_a = 0; }
        cap_proj(h0, v, h, ra, g_menu_a);
        o_SetProj(self, h, v, n, f); stage_update(); return;
    }
    base = h;
    if (v <= 0.0f) {                                          /* main camera: Hor+ and FOV slider */
        if (base > 90.0f) {                                   /* inflated by older DLL versions (savegame) */
            static int logged; if (!logged++) { char b[80]; wsprintfA(b, "Hauptkamera-FOV %d -> 70 zurueckgesetzt (alter Spielstand)", (int)base); logw(b); }
            base = 70.0f;
        }
        g_cam_base = base;
        g_last_h = base; g_last_n = n; g_last_f = f; g_have_last = 1;
        h = fov_mark(fov_scale(base, k * fov_mul()));
        fov_store(base, h, 1, 0);
        g_menu_a = 0;
    } else {                                                  /* fixed pair (menu/portraits): only undistort */
        if (is_menu_caller(ra)) menu = (float)(xtan(base * 0.5 * DEG2RAD) / xtan(v * 0.5 * DEG2RAD));
        if (menu > 0) g_menu_a = menu;
        h = fov_mark(menu > 0 || g_menu_a > 0.5f ? base : fov_scale(base, k));   /* menu/stage active: original FOV, image is squeezed into the stage */
        fov_store(base, h, 2, menu);
    }
    cap_proj(base, v, h, ra, g_menu_a);
    o_SetProj(self, h, v, n, f); stage_update();
}

static void reapply_projection(void)   /* after a FOV change in the overlay */
{
    if (g_rend && g_have_last && o_SetProj) hk_SetProj(g_rend, g_last_h, -1.0f, g_last_n, g_last_f);
}
/* v0.77: new view distance -> SetProjection again with the last main camera values. Note: the game's
   3rd argument is FAR (-> +0x129C), the 4th NEAR (-> +0x1298); g_last_n/g_last_f hold them in that order. */
static int land_reproj(float far)
{
    if (!g_rend || !g_have_last || !o_SetProj) return 0;
    g_last_n = far;
    hk_SetProj(g_rend, g_last_h, -1.0f, g_last_n, g_last_f);
    return 1;
}

static void install_setproj_hook(void)
{
    BYTE *p = (BYTE *)SETPROJ_VA, *t; DWORD op; int i;
    for (i = 0; i < 6; i++) if (p[i] != setproj_orig[i]) { logw("FEHLER: SetProjection-Bytes unerwartet, Hor+ aus"); return; }
    t = VirtualAlloc(0, 32, 0x3000 /*COMMIT|RESERVE*/, 0x40 /*PAGE_EXECUTE_READWRITE*/);
    if (!t) return;
    memcpy(t, p, 6); t[6] = 0xE9; *(DWORD *)(t + 7) = (DWORD)(p + 6) - (DWORD)(t + 11);
    o_SetProj = (PFN_SetProj)t;
    VirtualProtect(p, 6, 0x40, &op);
    p[0] = 0xE9; *(DWORD *)(p + 1) = (DWORD)hk_SetProj - (DWORD)(p + 5); p[5] = 0x90;
    VirtualProtect(p, 6, op, &op);
    logw("SetProjection-Hook aktiv (Hor+)");
}

/* ======================================================================= */
/* Borderless window */
/* ======================================================================= */
static HWND g_hwnd;
static void make_borderless(void)
{
    struct { DWORD cb; long mon[4], work[4]; DWORD fl; } mi; long r[4], st;
    if (!cfg.res_on || !cfg.borderless || !g_hwnd) return;
    mi.cb = sizeof(mi);
    if (!GetMonitorInfoA(MonitorFromWindow(g_hwnd, 2 /*NEAREST*/), &mi)) return;
    st = GetWindowLongA(g_hwnd, -16 /*GWL_STYLE*/);
    GetWindowRect(g_hwnd, r);
    if (!(st & 0x00CF0000) && r[0] == mi.mon[0] && r[1] == mi.mon[1] && r[2] == mi.mon[2] && r[3] == mi.mon[3]) return;
    SetWindowLongA(g_hwnd, -16, (st & ~0x00CF0000) | 0x80000000 /*WS_POPUP*/ | 0x10000000 /*WS_VISIBLE*/);
    SetWindowLongA(g_hwnd, -20, GetWindowLongA(g_hwnd, -20) & ~0x00020301);  /* remove frame ex-styles */
    SetWindowPos(g_hwnd, 0, mi.mon[0], mi.mon[1], mi.mon[2] - mi.mon[0], mi.mon[3] - mi.mon[1],
                 0x0004 /*NOZORDER*/ | 0x0020 /*FRAMECHANGED*/ | 0x0040 /*SHOWWINDOW*/);
}
/* v0.70: normal window with title bar, client area = selected resolution, centred in the work area */
static void make_windowed(void)
{
    struct { DWORD cb; long mon[4], work[4]; DWORD fl; } mi; long r[4], c[4], st, want = 0x00CA0000 /*CAPTION|SYSMENU|MINIMIZEBOX*/;
    int fw, fh, x, y;
    if (!cfg.res_on || cfg.mode != 1 || !g_hwnd) return;
    st = GetWindowLongA(g_hwnd, -16);
    GetClientRect(g_hwnd, c);
    if ((st & want) == want && !(st & 0x80000000) && c[2] == cfg.res_w && c[3] == cfg.res_h) return;
    if ((st & want) != want || (st & 0x80000000)) {
        SetWindowLongA(g_hwnd, -16, (st & ~0x80000000 & ~0x00050000 /*THICKFRAME|MAXIMIZEBOX*/) | want | 0x10000000);
        SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, 0x0001 | 0x0002 | 0x0004 | 0x0020 /*NOSIZE|NOMOVE|NOZORDER|FRAMECHANGED*/);
    }
    GetWindowRect(g_hwnd, r); GetClientRect(g_hwnd, c);
    fw = cfg.res_w + (r[2] - r[0]) - c[2]; fh = cfg.res_h + (r[3] - r[1]) - c[3];
    mi.cb = sizeof(mi);
    if (GetMonitorInfoA(MonitorFromWindow(g_hwnd, 2), &mi)) {
        x = mi.work[0] + (mi.work[2] - mi.work[0] - fw) / 2; y = mi.work[1] + (mi.work[3] - mi.work[1] - fh) / 2;
        if (x < mi.work[0]) x = mi.work[0]; if (y < mi.work[1]) y = mi.work[1];
    } else { x = r[0]; y = r[1]; }
    SetWindowPos(g_hwnd, 0, x, y, fw, fh, 0x0004 | 0x0040);
}
static void window_fix(void) { if (cfg.mode == 2) make_borderless(); else if (cfg.mode == 1) make_windowed(); }

static PFN_CreateDevice o_CreateDevice;
static PFN_Present o_Present;
static PFN_Reset o_Reset;
static int g_bbw = 640, g_bbh = 480;

/* IDirect3DDevice8 indices */
enum { D_Release = 2, D_BeginScene = 34, D_EndScene = 35, D_SetRenderState = 50, D_GetRenderState = 51,
       D_GetTexture = 60, D_SetTexture = 61, D_GetTSS = 62, D_SetTSS = 63, D_DrawPrimitiveUP = 72,
       D_SetVertexShader = 76, D_GetVertexShader = 77, D_SetPixelShader = 88, D_GetPixelShader = 89 };

/* ======================================================================= */
/* DirectInput: block the game mouse + own overlay mouse */
/* ======================================================================= */
static const GUID IID_DI8A = {0xBF798030,0x483A,0x4DA2,{0xAA,0x99,0x5D,0x64,0xED,0x36,0x97,0x00}};
static const GUID IID_DI8W = {0xBF798031,0x483A,0x4DA2,{0xAA,0x99,0x5D,0x64,0xED,0x36,0x97,0x00}};
static const GUID GUID_SysMouse = {0x6F1D2B60,0xD5A0,0x11CF,{0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00}};
static const GUID GUID_SysKeyboard = {0x6F1D2B61,0xD5A0,0x11CF,{0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00}};
static const GUID GUID_XAxis = {0xA36D02E0,0xC9F3,0x11CF,{0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00}};
static const GUID GUID_YAxis = {0xA36D02E1,0xC9F3,0x11CF,{0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00}};
static const GUID GUID_ZAxis = {0xA36D02E2,0xC9F3,0x11CF,{0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00}};

typedef struct { const GUID *g; DWORD ofs, type, flags; } DIOBJFMT;
typedef struct { DWORD size, objsize, flags, datasize, nobjs; const DIOBJFMT *objs; } DIDATAFMT;
#define ANYINST 0x00FFFF00
#define OPT     0x80000000
static const DIOBJFMT mouse_objs[] = {
    { &GUID_XAxis, 0, 0x03 | ANYINST, 0 }, { &GUID_YAxis, 4, 0x03 | ANYINST, 0 },
    { &GUID_ZAxis, 8, 0x03 | ANYINST | OPT, 0 },
    { 0, 12, 0x0C | ANYINST, 0 }, { 0, 13, 0x0C | ANYINST, 0 },
    { 0, 14, 0x0C | ANYINST | OPT, 0 }, { 0, 15, 0x0C | ANYINST | OPT, 0 } };
static const DIDATAFMT mouse_fmt = { 24, 16, 2 /*DIDF_RELAXIS*/, 16, 7, mouse_objs };
typedef struct { long x, y, z; BYTE b[4]; } DIMOUSE;

typedef HRESULT (WINAPI *PFN_DI8Create)(HMODULE, DWORD, const GUID*, void**, void*);
typedef HRESULT (WINAPI *PFN_DICreateDev)(void*, const GUID*, void**, void*);
typedef HRESULT (WINAPI *PFN_GetState)(void*, DWORD, void*);
typedef HRESULT (WINAPI *PFN_GetData)(void*, DWORD, void*, DWORD*, DWORD);

/* two vtables (A/W) -> separate originals for each */
static struct { void **vt; PFN_GetState st; PFN_GetData dt; PFN_vp caps; } g_divt[4];   /* v0.62: 4 (mouse + keyboard, A/W) */
static int g_ndivt;
static void *g_mouse;                 /* own mouse device (free cam, photo mode) */
static int g_mousemode;               /* 1 = EmberSight overlay mouse active (game mouse blocked) */
static void *g_esmouse; static int g_es_over;   /* v1.02: EmberSight's mouse device (never block it), cursor over a panel */
static int g_es_inpan, g_es_inpan_n, g_es_us = 1; static float g_es_k = 1;   /* v1.13: cursor over an own panel (last frame), EmberSight unit and zoom */
static struct { void *dev; int mouse; } g_devs[16]; static int g_ndevs;

static int vt_idx(void *dev) { int i; for (i = 0; i < g_ndivt; i++) if (g_divt[i].vt == VT(dev)) return i; return -1; }

static int dev_type(void *dev, int vi)   /* v0.59: DI8 device type (0x12 mouse, 0x13 keyboard), stored in g_devs[].mouse */
{
    int i; DWORD caps[11];
    for (i = 0; i < g_ndevs; i++) if (g_devs[i].dev == dev) return g_devs[i].mouse;
    memset(caps, 0, sizeof(caps)); caps[0] = 44;                 /* DIDEVCAPS: dwSize, dwFlags, dwDevType ... */
    g_divt[vi].caps(dev, caps);
    i = caps[2] & 0xFF;
    if (g_ndevs < 16) { g_devs[g_ndevs].dev = dev; g_devs[g_ndevs].mouse = i; g_ndevs++; }
    return i;
}
#define IS_MOUSE(d, vi) (dev_type(d, vi) == 0x12)
#define IS_KBD(d, vi)   (dev_type(d, vi) == 0x13)

static HRESULT WINAPI hk_GetState(void *dev, DWORD cb, void *data)
{
    int vi = vt_idx(dev); HRESULT hr;
    if (vi < 0) return -1;
    hr = g_divt[vi].st(dev, cb, data);
    if (hr >= 0 && (g_mousemode || g_fc) && dev != g_mouse && dev != g_esmouse && IS_MOUSE(dev, vi)) memset(data, 0, cb);
    if (hr >= 0 && g_fc && IS_KBD(dev, vi)) memset(data, 0, cb);   /* v0.59: Free Cam -> game keyboard blocked */
    return hr;
}

static HRESULT WINAPI hk_GetData(void *dev, DWORD cbo, void *rg, DWORD *inout, DWORD fl)
{
    int vi = vt_idx(dev); HRESULT hr;
    if (vi < 0) return -1;
    hr = g_divt[vi].dt(dev, cbo, rg, inout, fl);
    if (hr >= 0 && (g_mousemode || g_fc) && rg && inout && dev != g_mouse && dev != g_esmouse && IS_MOUSE(dev, vi)) *inout = 0;
    if (hr >= 0 && g_fc && inout && IS_KBD(dev, vi)) *inout = 0;
    return hr;
}

/* v0.61: Free Cam - outer hook. The trainer key mapper hooks outside of hk_GetData and re-inserts remapped
   keys afterwards; so when Free Cam is switched on a second hook is installed on the very outside (calls the trainer). */
static PFN_GetState o2_st[4]; static PFN_GetData o2_dt[4];
static HRESULT WINAPI hk_GetState2(void *dev, DWORD cb, void *data)
{
    int vi = vt_idx(dev); HRESULT hr;
    if (vi < 0 || !o2_st[vi]) return -1;
    hr = o2_st[vi](dev, cb, data);
    if (hr >= 0 && g_fc && data && IS_KBD(dev, vi)) memset(data, 0, cb);
    return hr;
}
static HRESULT WINAPI hk_GetData2(void *dev, DWORD cbo, void *rg, DWORD *inout, DWORD fl)
{
    int vi = vt_idx(dev); HRESULT hr;
    if (vi < 0 || !o2_dt[vi]) return -1;
    hr = o2_dt[vi](dev, cbo, rg, inout, fl);
    if (hr >= 0 && g_fc && inout && IS_KBD(dev, vi)) *inout = 0;
    return hr;
}
static void di_outer(void)   /* only if someone hooked after us; once per vtable */
{
    int i; void *o;
    for (i = 0; i < g_ndivt; i++) {
        void **vt = g_divt[i].vt;
        if (!o2_st[i] && vt[9] != (void *)hk_GetState && (o = hook_slot(vt, 9, (void *)hk_GetState2))) { o2_st[i] = (PFN_GetState)o; logw("Free Cam: GetDeviceState-Hook aussen"); }
        if (!o2_dt[i] && vt[10] != (void *)hk_GetData && (o = hook_slot(vt, 10, (void *)hk_GetData2))) { o2_dt[i] = (PFN_GetData)o; logw("Free Cam: GetDeviceData-Hook aussen"); }
    }
}

static void hook_divt(void *dev)
{
    void **vt = VT(dev); int i;
    for (i = 0; i < g_ndivt; i++) if (g_divt[i].vt == vt) return;
    if (g_ndivt >= 4) return;
    g_divt[g_ndivt].vt = vt;
    g_divt[g_ndivt].caps = (PFN_vp)vt[3];
    g_divt[g_ndivt].st = (PFN_GetState)hook_slot(vt, 9, (void *)hk_GetState);
    g_divt[g_ndivt].dt = (PFN_GetData)hook_slot(vt, 10, (void *)hk_GetData);
    g_ndivt++;
}

static void init_input(HWND wnd)
{
    HMODULE m = LoadLibraryA("dinput8.dll"); PFN_DI8Create create; void *di; int k; char buf[96];
    if (!m || !(create = (PFN_DI8Create)GetProcAddress(m, "DirectInput8Create"))) { logw("FEHLER: dinput8"); return; }
    for (k = 0; k < 2; k++) {
        void *dev = 0;
        if (create(g_self, 0x0800, k ? &IID_DI8W : &IID_DI8A, &di, 0) < 0) continue;
        /* v0.62: the keyboard has its own vtable (the Free Cam block never took effect before) -> create device, hook, release */
        if (((PFN_DICreateDev)VT(di)[3])(di, &GUID_SysKeyboard, &dev, 0) >= 0 && dev) { hook_divt(dev); ((PFN_v)VT(dev)[2])(dev); }
        dev = 0;
        if (((PFN_DICreateDev)VT(di)[3])(di, &GUID_SysMouse, &dev, 0) >= 0 && dev) {
            hook_divt(dev);
            if (!k) {               /* keep the A device as overlay mouse */
                HRESULT h1 = ((PFN_vp)VT(dev)[11])(dev, (void *)&mouse_fmt);              /* SetDataFormat */
                HRESULT h2 = ((PFN_upv)VT(dev)[13])(dev, (DWORD)wnd, (void *)(0x2 | 0x8)); /* NONEXCLUSIVE|BACKGROUND */
                (void)h2;
                wsprintfA(buf, "Overlay-Maus: SetDataFormat=0x%08X Coop=0x%08X", h1, h2); logw(buf);
                if (h1 >= 0) { g_mouse = dev; continue; }
            }
            ((PFN_v)VT(dev)[2])(dev);  /* Release (vtable stays hooked) */
        }
    }
    wsprintfA(buf, "DInput-Hooks: %d VTable(s)", g_ndivt); logw(buf);
}

static int g_cx, g_cy, g_btn;         /* overlay cursor (v1.02: from EmberSight, es_poll) */

/* ======================================================================= */
/* Virtual resolution (UI scaling) + frame capture */
/* The game renders logically at gameW x gameH (registry), backbuffer is real. */
/* Scaled are: viewports (only on the backbuffer), XYZRHW vertices */
/* (VB shadow buffer on Lock/Unlock, UP draws), Clear rectangles. */
/* ======================================================================= */

typedef HRESULT (WINAPI *PFN_DP)(void*, DWORD, UINT, UINT);
typedef HRESULT (WINAPI *PFN_DIP)(void*, DWORD, UINT, UINT, UINT, UINT);
typedef HRESULT (WINAPI *PFN_DPUP)(void*, DWORD, UINT, const void*, UINT);
typedef HRESULT (WINAPI *PFN_DIPUP)(void*, DWORD, UINT, UINT, UINT, const void*, DWORD, const void*, UINT);
typedef HRESULT (WINAPI *PFN_SVS)(void*, DWORD);
typedef HRESULT (WINAPI *PFN_STex)(void*, DWORD, void*);
typedef HRESULT (WINAPI *PFN_SVP)(void*, const DWORD*);
typedef HRESULT (WINAPI *PFN_GVP)(void*, DWORD*);
typedef HRESULT (WINAPI *PFN_SRT)(void*, void*, void*);
typedef HRESULT (WINAPI *PFN_Clear)(void*, DWORD, const long*, DWORD, DWORD, float, DWORD);
typedef HRESULT (WINAPI *PFN_CVB)(void*, UINT, DWORD, DWORD, DWORD, void**);
typedef HRESULT (WINAPI *PFN_GBB)(void*, UINT, DWORD, void**);
typedef HRESULT (WINAPI *PFN_VBLock)(void*, UINT, UINT, BYTE**, DWORD);
static PFN_DP o_DP; static PFN_DIP o_DIP; static PFN_DPUP o_DPUP; static PFN_DIPUP o_DIPUP;
static PFN_SVS o_SVS; static PFN_STex o_STex; static PFN_SVP o_SVP; static PFN_GVP o_GVP; static PFN_SRT o_SRT;
static PFN_Clear o_Clear; static PFN_CVB o_CVB; static PFN_VBLock o_VBLock; static PFN_v o_VBUnlock;
typedef HRESULT (WINAPI *PFN_SSS)(void*, UINT, void*, UINT);
static PFN_SSS o_SSS; static void *g_ss_vb; static UINT g_ss_stride;
static DWORD g_fvf; static void *g_tex0; static int g_in_overlay;
static void *g_bbsurf; static int g_rt_bb = 1;
static DWORD g_vp[6]; static int g_vp_valid;   /* logical viewport (as set by the game) */

/* --- Capture ------------------------------------------------------------ */
static char g_cap[4194304];   /* v0.57: 4 MB (caller info makes lines longer) */ static int g_caplen, g_capturing, g_capreq, g_capn;
static void capw(const char *s)
{
    int n = slen(s);
    if (g_caplen + n + 2 >= (int)sizeof(g_cap)) return;
    memcpy(g_cap + g_caplen, s, n); g_caplen += n; g_cap[g_caplen++] = '\r'; g_cap[g_caplen++] = '\n';
}
static void cap_flush(void)
{
    char path[300]; HANDLE h; DWORD w;
    wsprintfA(path, "%s" MODDIR "frame_%02d.txt", g_dir, g_capn++);
    h = CreateFileA(path, 0x40000000, 1, 0, 2, 0x80, 0);
    if (h != (HANDLE)-1) { WriteFile(h, g_cap, g_caplen, &w, 0); CloseHandle(h); }
    g_caplen = 0;
    logw(path);
}
static UINT nverts(DWORD pt, UINT pc)
{
    switch (pt) { case 1: return pc; case 2: return pc * 2; case 3: return pc + 1;
                  case 4: return pc * 3; default: return pc + 2; }
}
#define FVF_RHW(f) (((f) & 0x00E) == 0x004 && (f) < 0x10000)
#define IS_RHW() FVF_RHW(g_fvf)
/* v0.62: only RHW draws with UI code in the call chain (0x4E5000-0x4F7FFF, frame capture) -> spell effects stay */
#define HUD_SKIP() (HUD_HIDDEN && !g_in_overlay && g_rt_bb && g_menu_a < 0.5f && IS_RHW() && !hud_keep((DWORD)__builtin_return_address(0)) && hud_ui())
static int hud_keep(DWORD ra) { return ra >= 0x470000 && ra < 0x480000; }   /* v0.58: RHW layer of the animals (DIP 0x476FEF) and other unit code 0x47xxxx */
static int is_retaddr(DWORD v);
static __attribute__((noinline)) int hud_ui(void)
{
    volatile DWORD mark = 0; DWORD *sp = (DWORD *)&mark, *end = sp + 1024; int k = 0;
    for (; sp < end && k < 6; sp++) if (is_retaddr(*sp)) { if (*sp >= 0x4E5000 && *sp < 0x4F8000) return 1; k++; }
    return 0;
}
static void cap_draw(const char *kind, DWORD pt, UINT n, const BYTE *v, UINT first, UINT stride)
{
    char l[200];
    if (v && IS_RHW()) {
        UINT i; float b[4] = { 1e9f, 1e9f, -1e9f, -1e9f };
        for (i = first; i < first + n; i++) { const float *p = (const float *)(v + i * stride);
            if (p[0] < b[0]) b[0] = p[0]; if (p[0] > b[2]) b[2] = p[0]; if (p[1] < b[1]) b[1] = p[1]; if (p[1] > b[3]) b[3] = p[1]; }
        wsprintfA(l, "%s pt=%u v=%u fvf=0x%X tex=%08X RHW box=%d,%d-%d,%d", kind, pt, n, g_fvf, (DWORD)g_tex0,
                  (int)b[0], (int)b[1], (int)b[2], (int)b[3]);
    } else wsprintfA(l, "%s pt=%u v=%u fvf=0x%X tex=%08X%s", kind, pt, n, g_fvf, (DWORD)g_tex0, IS_RHW() ? " RHW(VB)" : "");
    {   /* v0.54/v0.56 (all draws): EXE caller (stack scan) to map draw call -> game function */
        DWORD *sp = (DWORD *)l, *end = sp + 768; int k = 0; char t[16];
        for (; sp < end && k < 4; sp++) if (is_retaddr(*sp)) { wsprintfA(t, k ? ",%08X" : " ra=%08X", *sp); scat(l, t); k++; }
    }
    capw(l);
}

/* --- Vertex scaling ------------------------------------------------------ */
static void scale_verts(BYTE *v, UINT first, UINT n, UINT stride)
{
    UINT i;
    for (i = first; i < first + n; i++) { float *p = (float *)(v + i * stride); p[0] = (p[0] * g_st_c + g_st_o) * g_sx; p[1] *= g_sy; }
}
static BYTE g_vbuf[1 << 20];
static const void *up_xform(const void *data, UINT first, UINT n, UINT stride)
{
    UINT total = first + n;
    if (!g_scale_on || g_in_overlay || !g_rt_bb || !IS_RHW() || !data || stride < 8) return data;
    if (total * stride > sizeof(g_vbuf)) return data;
    memcpy(g_vbuf, data, total * stride);
    scale_verts(g_vbuf, first, n, stride);
    return g_vbuf;
}

/* --- VB shadow buffer for XYZRHW vertex buffers ------------------------- */
static UINT fvf_stride(DWORD f)
{
    UINT s = 16;                                 /* XYZRHW */
    if (f & 0x10) s += 12; if (f & 0x40) s += 4; if (f & 0x80) s += 4;
    s += ((f >> 8) & 0xF) * 8;
    return s;
}
/* Every XYZRHW VB gets a twin: original = unscaled (for offscreen targets such as the
   shadow texture, filter passes at 0x47F155), twin = scaled (only when drawing to the backbuffer). */
typedef struct { void *vb, *twin; BYTE *sh; UINT cap, size, stride; DWORD fvf; UINT off, len; DWORD fl; int pend, stg; } VBS;
#define MAXVBS 512
static VBS g_vbs[MAXVBS]; static int g_nvbs, g_vbs_full;
typedef unsigned long (WINAPI *PFN_Rel)(void*);
static PFN_Rel o_VBRelease;
static void *g_dev3d;                           /* IDirect3DDevice8 */
/* v0.68: resource statistics: live textures/VB/IB (count, estimated bytes). Table ptr -> size/kind.
   k: 0 free, -1 deleted, 1 texture, 2 VB, 3 IB */
#define RT_N 32768
typedef struct { void *p; DWORD sz; int k; } RTE;
static RTE g_rt[RT_N], g_rt2[RT_N]; static int g_rt_cnt[4], g_rt_used; static ULONGLONG g_rt_b[4]; static volatile LONG g_rt_lock;
static DWORD rt_h(void *p) { return (((DWORD)p >> 4) * 2654435761u) >> 17; }
static void rt_put(void *p, DWORD sz, int k)   /* without lock */
{
    DWORD i = rt_h(p), n; int t = -1;
    for (n = 0; n < RT_N; n++, i = (i + 1) & (RT_N - 1)) {
        if (g_rt[i].k == 0) break;
        if (g_rt[i].k < 0) { if (t < 0) t = (int)i; continue; }
        if (g_rt[i].p == p) { g_rt_cnt[g_rt[i].k]--; g_rt_b[g_rt[i].k] -= g_rt[i].sz; t = (int)i; goto set; }
    }
    if (t < 0) { if (n >= RT_N) return; t = (int)i; g_rt_used++; }
set:
    g_rt[t].p = p; g_rt[t].sz = sz; g_rt[t].k = k; g_rt_cnt[k]++; g_rt_b[k] += sz;
}
static void rt_add(void *p, DWORD sz, int k)
{
    if (!p) return;
    while (__sync_lock_test_and_set(&g_rt_lock, 1)) ;
    if (g_rt_used > RT_N * 3 / 4) {   /* too many deleted entries -> rebuild */
        int i; memcpy(g_rt2, g_rt, sizeof(g_rt)); memset(g_rt, 0, sizeof(g_rt)); g_rt_used = 0;
        for (i = 0; i < 4; i++) { g_rt_cnt[i] = 0; g_rt_b[i] = 0; }
        for (i = 0; i < RT_N; i++) if (g_rt2[i].k > 0) rt_put(g_rt2[i].p, g_rt2[i].sz, g_rt2[i].k);
    }
    rt_put(p, sz, k);
    __sync_lock_release(&g_rt_lock);
}
static void rt_del(void *p)
{
    DWORD i = rt_h(p), n;
    while (__sync_lock_test_and_set(&g_rt_lock, 1)) ;
    for (n = 0; n < RT_N; n++, i = (i + 1) & (RT_N - 1)) {
        if (g_rt[i].k == 0) break;
        if (g_rt[i].k > 0 && g_rt[i].p == p) { g_rt_cnt[g_rt[i].k]--; g_rt_b[g_rt[i].k] -= g_rt[i].sz; g_rt[i].k = -1; break; }
    }
    __sync_lock_release(&g_rt_lock);
}
static DWORD fmt_bits(DWORD f)
{
    switch (f) {
    case 20: return 24;                                                   /* R8G8B8 */
    case 23: case 24: case 25: case 26: case 29: case 30: case 51: case 60: case 61: case 80: case 101: return 16;
    case 27: case 28: case 40: case 41: case 50: case 52: return 8;      /* R3G3B2, A8, A8P8?, P8, L8, A4L4 */
    case 0x31545844: return 4;                                            /* DXT1 */
    case 0x32545844: case 0x33545844: case 0x34545844: case 0x35545844: return 8;
    default: return 32;
    }
}
static DWORD tex_bytes(DWORD w, DWORD h, DWORD d, DWORD lv, DWORD f)
{
    DWORD b = w * h / 8 * fmt_bits(f) * (d ? d : 1);
    if (w * h < 8) b = 4;
    return lv == 1 ? b : b + b / 3;   /* mipmap chain approx. +1/3 */
}
static PFN_Rel o_TexRelease, o_CubeRelease, o_VolRelease, o_IBRelease;
static unsigned long WINAPI hk_TexRelease(void *t)  { unsigned long rc = o_TexRelease(t);  if (!rc) rt_del(t); return rc; }
static unsigned long WINAPI hk_CubeRelease(void *t) { unsigned long rc = o_CubeRelease(t); if (!rc) rt_del(t); return rc; }
static unsigned long WINAPI hk_VolRelease(void *t)  { unsigned long rc = o_VolRelease(t);  if (!rc) rt_del(t); return rc; }
static unsigned long WINAPI hk_IBRelease(void *t)   { unsigned long rc = o_IBRelease(t);   if (!rc) { rt_del(t); fb_lock(t, 0); } return rc; }
static unsigned long WINAPI hk_VBRelease(void *vb);
static void rt_hook_rel(void *obj, PFN_Rel *orig, void *fn)   /* hook the class's Release slot once (same vtable not twice) */
{
    void *cur, *o;
    if (*orig || !obj) return;
    cur = VT(obj)[2];
    if (cur == (void *)hk_TexRelease || cur == (void *)hk_CubeRelease || cur == (void *)hk_VolRelease || cur == (void *)hk_IBRelease || cur == (void *)hk_VBRelease) {
        *orig = (PFN_Rel)1; return; }   /* already hooked by us */
    if ((o = hook_slot(VT(obj), 2, fn))) *orig = (PFN_Rel)o;
}
typedef HRESULT (WINAPI *PFN_CTex)(void*, UINT, UINT, UINT, DWORD, DWORD, DWORD, void**);
typedef HRESULT (WINAPI *PFN_CVol)(void*, UINT, UINT, UINT, UINT, DWORD, DWORD, DWORD, void**);
typedef HRESULT (WINAPI *PFN_CCube)(void*, UINT, UINT, DWORD, DWORD, DWORD, void**);
typedef HRESULT (WINAPI *PFN_CIB)(void*, UINT, DWORD, DWORD, DWORD, void**);
static PFN_CTex o_CTex; static PFN_CVol o_CVol; static PFN_CCube o_CCube; static PFN_CIB o_CIB;
static HRESULT WINAPI hk_CTex(void *d, UINT w, UINT h, UINT lv, DWORD us, DWORD f, DWORD pool, void **out)
{
    HRESULT hr = o_CTex(d, w, h, lv, us, f, pool, out);
    if (hr >= 0 && out && *out) { rt_hook_rel(*out, &o_TexRelease, (void *)hk_TexRelease); rt_add(*out, tex_bytes(w, h, 1, lv, f), 1); }
    return hr;
}
static HRESULT WINAPI hk_CVol(void *d, UINT w, UINT h, UINT dp, UINT lv, DWORD us, DWORD f, DWORD pool, void **out)
{
    HRESULT hr = o_CVol(d, w, h, dp, lv, us, f, pool, out);
    if (hr >= 0 && out && *out) { rt_hook_rel(*out, &o_VolRelease, (void *)hk_VolRelease); rt_add(*out, tex_bytes(w, h, dp, lv, f), 1); }
    return hr;
}
static HRESULT WINAPI hk_CCube(void *d, UINT e, UINT lv, DWORD us, DWORD f, DWORD pool, void **out)
{
    HRESULT hr = o_CCube(d, e, lv, us, f, pool, out);
    if (hr >= 0 && out && *out) { rt_hook_rel(*out, &o_CubeRelease, (void *)hk_CubeRelease); rt_add(*out, tex_bytes(e, e, 6, lv, f), 1); }
    return hr;
}
/* v1.35: Direct3D 8 has two classes of vertex and of index buffers (default pool / managed or software processing), each with its own Lock.
   The Lock of the other class returns S_OK with a null pointer, so the original functions are kept per vtable. */
static struct { void **vt; PFN_VBLock lock; PFN_Rel rel; } bk_t[8]; static int bk_n;
static int bk_find(void **vt) { int i; for (i = 0; i < bk_n; i++) if (bk_t[i].vt == vt) return i; return -1; }
static HRESULT WINAPI hk_BKLock(void *b, UINT off, UINT len, BYTE **pp, DWORD fl);
static unsigned long WINAPI hk_BKRelease(void *b);
static void bk_hook(void *b)   /* every index buffer class, vertex buffer classes without hk_VBLock */
{
    void **vt = VT(b), *rel = vt[2];
    if (vt[11] == (void *)hk_VBLock || bk_find(vt) >= 0 || bk_n >= 8) return;
    bk_t[bk_n].vt = vt; bk_t[bk_n].lock = (PFN_VBLock)vt[11]; bk_t[bk_n].rel = (PFN_Rel)rel; bk_n++;
    hook_slot(vt, 11, (void *)hk_BKLock);
    if (rel != (void *)hk_IBRelease && rel != (void *)hk_VBRelease) hook_slot(vt, 2, (void *)hk_BKRelease);
}
static HRESULT WINAPI hk_CIB(void *d, UINT len, DWORD us, DWORD f, DWORD pool, void **out)
{
    HRESULT hr = o_CIB(d, len, us, f, pool, out);
    if (hr >= 0 && out && *out) { rt_hook_rel(*out, &o_IBRelease, (void *)hk_IBRelease); rt_add(*out, len, 3); bk_hook(*out); }   /* v1.35 */
    return hr;
}
static void twin_release(VBS *e) { if (e->twin) { void *t = e->twin; e->twin = 0; ((PFN_v)VT(t)[2])(t); } }
static VBS *vbs_get(void *vb, int create)
{
    int i; DWORD d[6]; VBS *e = 0;
    for (i = 0; i < g_nvbs; i++) if (g_vbs[i].vb == vb) { e = &g_vbs[i]; break; }
    if (!create) return e;
    if (((PFN_vp)VT(vb)[13])(vb, d) < 0 || !FVF_RHW(d[5])) { if (e) { twin_release(e); e->vb = 0; } return 0; }  /* GetDesc */
    if (!e) { for (i = 0; i < g_nvbs; i++) if (!g_vbs[i].vb) { e = &g_vbs[i]; break; }
              if (!e) { if (g_nvbs >= MAXVBS) { if (!g_vbs_full++) logw("WARNUNG: VB-Tabelle voll"); return 0; }
                        e = &g_vbs[g_nvbs++]; e->sh = 0; e->cap = 0; e->twin = 0; e->size = 0; } }
    if (e->twin && (e->size != d[4] || e->fvf != d[5])) twin_release(e);
    if (!e->sh || e->cap < d[4]) { e->sh = VirtualAlloc(0, d[4], 0x3000, 0x04); e->cap = d[4]; if (e->sh) memset(e->sh, 0, d[4]); }
    if (!e->twin && g_scale_on && g_dev3d && o_CVB) { HRESULT h   /* v0.85: no twin without HUD scaling (shadow only) */ = o_CVB(g_dev3d, d[4], d[2], d[5], d[3], &e->twin);
        if (h < 0) { char b[96]; e->twin = 0; wsprintfA(b, "FEHLER: Zwilling-VB hr=0x%08X size=%u fvf=0x%X pool=%u", h, d[4], d[5], d[3]); logw(b); } }
    e->vb = vb; e->size = d[4]; e->fvf = d[5]; e->stride = fvf_stride(d[5]); e->pend = 0;
    return e;
}
static void twins_release_all(void)   /* before Reset: DEFAULT pool resources must be released */
{
    int i; for (i = 0; i < g_nvbs; i++) { twin_release(&g_vbs[i]); g_vbs[i].pend = 0; }
}
/* the game frees a VB -> free entry + twin (otherwise the table fills up on level changes) */
static unsigned long WINAPI hk_VBRelease(void *vb)
{
    unsigned long rc = o_VBRelease(vb); int i;
    if (rc == 0) { rt_del(vb); fb_lock(vb, 0); }   /* v0.68, v1.34 */
    if (rc == 0) for (i = 0; i < g_nvbs; i++) if (g_vbs[i].vb == vb) { g_vbs[i].vb = 0; g_vbs[i].pend = 0; twin_release(&g_vbs[i]); break; }
    return rc;
}
static void twin_rebuild(VBS *e)      /* create the twin again and fill it completely from the shadow buffer */
{
    DWORD d[6]; BYTE *rp;
    if (!g_dev3d || !o_CVB || !e->sh || ((PFN_vp)VT(e->vb)[13])(e->vb, d) < 0 || !FVF_RHW(d[5]) || d[4] != e->size) { e->vb = 0; return; }
    if (o_CVB(g_dev3d, d[4], d[2], d[5], d[3], &e->twin) < 0) { e->twin = 0; return; }
    if (o_VBLock(e->twin, 0, e->size, &rp, 0) >= 0) {
        memcpy(rp, e->sh, e->size); scale_verts(rp, 0, e->size / e->stride, e->stride); o_VBUnlock(e->twin);
    }
    e->stg = g_st_key;
}
static void twin_refill(VBS *e)       /* rescale the twin completely from the shadow buffer (stage change) */
{
    BYTE *rp;
    if (e->twin && e->sh && o_VBLock(e->twin, 0, e->size, &rp, 0) >= 0) {
        memcpy(rp, e->sh, e->size); scale_verts(rp, 0, e->size / e->stride, e->stride); o_VBUnlock(e->twin);
    }
    e->stg = g_st_key;
}
/* v0.85: the minimap code reads HUD vertices from the shadow buffer. Without HUD scaling (HUD 100 %, e.g. heights below
   720) there is no twin, so the shadow buffer is then kept only while a minimap option needs it. */
#define MM_WANT() (!g_mm_on || g_mm_frame || g_mm_kontur || g_mm_maske || g_mm_corner || g_mm_x >= 0 || g_mm_bg || g_mm_dumped != 3)
static HRESULT WINAPI hk_VBLock(void *vb, UINT off, UINT len, BYTE **pp, DWORD fl)
{
    VBS *e;
    g_st_lock++; g_st_lockb += len; fb_lock(vb, fl);
    if (!(g_scale_on || MM_WANT()) || !(e = vbs_get(vb, 1)) || !e->sh || (g_scale_on && !e->twin)) return o_VBLock(vb, off, len, pp, fl);
    if (!len || off + len > e->size) len = e->size - off;
    e->off = off; e->len = len; e->fl = fl; e->pend = 1;
    *pp = e->sh + off;
    return 0;
}
static HRESULT WINAPI hk_VBUnlock(void *vb)
{
    VBS *e = vbs_get(vb, 0); BYTE *rp; UINT first, last;
    if (!e || !e->pend) return o_VBUnlock(vb);
    e->pend = 0;
    if (e->fl & 0x10 /*READONLY*/) return 0;
    g_st_copyb += e->len * 2;
    if (o_VBLock(vb, e->off, e->len, &rp, e->fl) >= 0) { memcpy(rp, e->sh + e->off, e->len); o_VBUnlock(vb); }     /* original: unscaled */
    if (e->twin && o_VBLock(e->twin, e->off, e->len, &rp, e->fl) >= 0) {                                          /* twin: scaled */
        memcpy(rp, e->sh + e->off, e->len);
        first = (e->off + e->stride - 1) / e->stride; last = (e->off + e->len) / e->stride;
        if (last > first) scale_verts(rp - e->off, first, last - first, e->stride);
        o_VBUnlock(e->twin);
        if (e->stg != g_st_key) twin_refill(e);   /* rest of the twin is stale */
    }
    return 0;
}

/* --- Device hooks -------------------------------------------------------- */
static HRESULT WINAPI hk_SVS(void *d, DWORD h) { if (h != g_fvf) fb_flush(d); g_fvf = h; return o_SVS(d, h); }
static void af_tex(void *d, void *t);   /* v1.29 */
static HRESULT WINAPI hk_STex(void *d, DWORD st, void *t) { g_st_tex++; t = mmt_cur(t); if (!fb_tex_same(st, t)) fb_flush(d); if (!st) { g_tex0 = t; if (g_af && t) af_tex(d, t); } return o_STex(d, st, t); }   /* v0.96: minimap copy */
static void mod_name(DWORD a, char *out, int max);
static HRESULT WINAPI hk_SVP(void *d, const DWORD *vp)
{
    fb_flush(d);
    DWORD v[6], ra = (DWORD)__builtin_return_address(0);
    /* v44: pass SetViewport from foreign modules (e.g. Steam overlay, works in real resolution) through unchanged
       and do NOT store it as the game viewport -> otherwise menu/image enlarged 2x */
    if (!(ra >= 0x401000 && ra < 0x61A000) && !(ra >= (DWORD)g_self && ra < (DWORD)g_self + 0x80000)
        && !(vp && g_vp_valid && vp[0] == g_vp[0] && vp[1] == g_vp[1] && vp[2] == g_vp[2] && vp[3] == g_vp[3])) {   /* reset to the game viewport (as returned by GetViewport) -> normal */
        static DWORD seen[8]; static int ns; int i;
        for (i = 0; i < ns && seen[i] != ra; i++) {}
        if (i == ns && ns < 8) { char m[96], l[200]; seen[ns++] = ra; mod_name(ra, m, sizeof(m));
            wsprintfA(l, "Fremder SetViewport %d,%d %dx%d von %08X %s -> unveraendert", vp ? (int)vp[0] : 0, vp ? (int)vp[1] : 0, vp ? (int)vp[2] : 0, vp ? (int)vp[3] : 0, ra, m); logw(l); }
        return o_SVP(d, vp);
    }
    if (g_capturing && vp) { char l[96]; wsprintfA(l, "VIEWPORT %d,%d %dx%d", vp[0], vp[1], vp[2], vp[3]); capw(l); }
    if (!g_scale_on || !g_rt_bb || !vp) return o_SVP(d, vp);
    memcpy(g_vp, vp, 24); g_vp_valid = 1;
    v[0] = (DWORD)((vp[0] * g_st_c + g_st_o) * g_sx + 0.5f); v[1] = (DWORD)(vp[1] * g_sy + 0.5f);
    v[2] = (DWORD)(((vp[0] + vp[2]) * g_st_c + g_st_o) * g_sx + 0.5f) - v[0]; v[3] = (DWORD)((vp[1] + vp[3]) * g_sy + 0.5f) - v[1];
    if (v[0] + v[2] > (DWORD)g_bbw) v[2] = g_bbw - v[0]; if (v[1] + v[3] > (DWORD)g_bbh) v[3] = g_bbh - v[1];
    v[4] = vp[4]; v[5] = vp[5];
    return o_SVP(d, v);
}
static HRESULT WINAPI hk_GVP(void *d, DWORD *vp)
{
    HRESULT hr = o_GVP(d, vp);
    if (hr >= 0 && vp && g_scale_on && g_rt_bb && g_vp_valid) memcpy(vp, g_vp, 24);
    return hr;
}
static void stage_update(void)   /* after every projection: update stage mapping + viewport */
{
    float c = 1, o = 0; int key = 0;
    if (cfg.horplus && g_scale_on && g_menu_a > 0.5f && g_gh * g_menu_a < g_gw - 2) {
        c = g_gh * g_menu_a / g_gw; o = (g_gw - g_gh * g_menu_a) * 0.5f; key = (int)(g_menu_a * 1000);
    }
    if (key == g_st_key) return;
    g_st_c = c; g_st_o = o; g_st_key = key;
    if (g_dev3d && o_SVP && g_rt_bb && g_vp_valid) { DWORD v[6]; memcpy(v, g_vp, 24); hk_SVP(g_dev3d, v); }
}
static void vp_reset_full(void) { g_vp[0] = g_vp[1] = 0; g_vp[2] = g_gw; g_vp[3] = g_gh; ((float *)g_vp)[4] = 0; ((float *)g_vp)[5] = 1; g_vp_valid = 1; }
static HRESULT WINAPI hk_SRT(void *d, void *rt, void *z)
{
    HRESULT hr; fb_sync(d); hr = o_SRT(d, rt, z);
    if (hr >= 0 && rt) {
        DWORD sd[8]; int full = 0;
        if (rt != g_bbsurf && ((PFN_vp)VT(rt)[8])(rt, sd) >= 0)                 /* Surface::GetDesc: W=sd[6], H=sd[7] */
            full = (int)sd[6] == g_bbw && (int)sd[7] == g_bbh;
        g_rt_bb = (rt == g_bbsurf) || full;
        if (g_rt_bb) vp_reset_full(); else g_vp_valid = 0;
        if (full) { static int once; if (!once++) { char b[96]; wsprintfA(b, "Hinweis: Render-Target %08X (nicht Backbuffer %08X) hat Bildschirmgroesse -> als Bildschirm behandelt", (DWORD)rt, (DWORD)g_bbsurf); logw(b); } }
    }
    if (g_capturing) { char b[96]; wsprintfA(b, "RENDERTARGET %08X %s", (DWORD)rt, !rt ? "(null)" : rt == g_bbsurf ? "Backbuffer" : g_rt_bb ? "Bildschirmgross" : "Textur"); capw(b); }
    return hr;
}
static HRESULT WINAPI hk_Clear(void *d, DWORD n, const long *r, DWORD fl, DWORD c, float z, DWORD st)
{
    static long rr[4 * 64]; DWORD i;
    fb_flush(d);
    if (!g_scale_on || !g_rt_bb || !n || !r || n > 64) return o_Clear(d, n, r, fl, c, z, st);
    for (i = 0; i < n * 4; i += 2) { rr[i] = (long)((r[i] * g_st_c + g_st_o) * g_sx + 0.5f); rr[i + 1] = (long)(r[i + 1] * g_sy + 0.5f); }
    return o_Clear(d, n, rr, fl, c, z, st);
}
static HRESULT WINAPI hk_CVB(void *d, UINT len, DWORD usage, DWORD fvf, DWORD pool, void **out)
{
    HRESULT hr = o_CVB(d, len, usage, fvf, pool, out);
    if (hr >= 0 && out && *out) rt_add(*out, len, 2);   /* v0.68 */
    if (hr >= 0 && out && *out && !o_VBLock) {
        void *o;
        if ((o = hook_slot(VT(*out), 11, (void *)hk_VBLock))) o_VBLock = (PFN_VBLock)o;
        if ((o = hook_slot(VT(*out), 12, (void *)hk_VBUnlock))) o_VBUnlock = (PFN_v)o;
        if ((o = hook_slot(VT(*out), 2, (void *)hk_VBRelease))) o_VBRelease = (PFN_Rel)o;
        logw("VertexBuffer-Hooks aktiv");
    }
    if (hr >= 0 && out && *out && o_VBLock) bk_hook(*out);   /* v1.35 */
    return hr;
}
static HRESULT WINAPI hk_SSS(void *d, UINT n, void *vb, UINT stride)
{
    if (n || vb != g_ss_vb || stride != g_ss_stride) fb_flush(d);
    if (n == 0) { g_ss_vb = vb; g_ss_stride = stride; }
    return o_SSS(d, n, vb, stride);
}
/* Query the current state directly: the game sets FVF/stream partly via state block (ApplyStateBlock),
   which bypasses the SetVertexShader/SetStreamSource hooks (tutorial: everything detected as 0x11A). */
typedef HRESULT (WINAPI *PFN_GSS)(void*, UINT, void**, UINT*);
static void query_state(void *d)
{
    DWORD f = 0; void *vb = 0; UINT st = 0;
    if (!g_qs) return;   /* v1.34: the hooks know the state, ask only after state blocks etc. (was: every draw call) */
    g_qs--;
    if (((PFN_p)VT(d)[77])(d, &f) >= 0) g_fvf = f;                              /* GetVertexShader */
    if (((PFN_GSS)VT(d)[84])(d, 0, &vb, &st) >= 0) {                            /* GetStreamSource (AddRef) */
        g_ss_vb = vb; g_ss_stride = st;
        if (vb) ((PFN_v)VT(vb)[2])(vb);
    }
}
static void *draw_twin(void)   /* scaled twin only when drawing to the backbuffer */
{
    VBS *e;
    if (!g_scale_on || !g_rt_bb || g_in_overlay || !IS_RHW() || !g_ss_vb) return 0;
    e = vbs_get(g_ss_vb, 0);
    if (e && e->twin && e->stg != g_st_key) twin_refill(e);     /* stage changed -> rescale */
    if (e && !e->twin) twin_rebuild(e);
    return e ? e->twin : 0;
}
/* v0.55: target circle/ground marker: the game draws it in func. 0x458DF0 (loop 0x45ACD2) via DIP call 0x459302 -> return 0x459308. */
#define TGT_SKIP() (HUD_HIDDEN && g_tgtoff && g_menu_a < 0.5f && (DWORD)__builtin_return_address(0) == 0x459308 && tgt_is_circle())   /* v0.67: target circle only (effect object +0xE2 != 0), spell ground effects stay */
static int tgt_is_circle(void) { const BYTE *o = *(const BYTE **)0x65AF34; return o && o[0xE2]; }
static HRESULT WINAPI hk_DP(void *d, DWORD pt, UINT sv, UINT pc)
{
    if (!g_st_draw && g_auto) ft_first();
    fb_sync(d);
    g_st_draw++; g_st_prim += pc;
    void *t; HRESULT hr;
    query_state(d); if (HUD_SKIP() || TGT_SKIP()) { if (g_capturing && !g_in_overlay) cap_draw("SKIP-DP", pt, nverts(pt, pc), 0, 0, 0); return 0; } t = draw_twin();
    if (g_capturing && !g_in_overlay) cap_draw(t ? "DP*" : "DP", pt, nverts(pt, pc), 0, 0, 0);
    if (!t) return o_DP(d, pt, sv, pc);
    o_SSS(d, 0, t, g_ss_stride); hr = o_DP(d, pt, sv, pc); o_SSS(d, 0, g_ss_vb, g_ss_stride);
    return hr;
}
/* v29 minimap: first square RHW quad (150-400 px, right half) = map; following draws with their centre
   inside the map box (+24) = markers. Moving: copy vertices into a helper VB of the same layout, offset, scale. */
static void rect(float x, float y, float w, float h, DWORD c);
/* v0.93: the helper VB was locked with flags 0 right after the previous minimap quad was drawn from it -> the CPU waited
   for the GPU to finish the whole frame so far (shadows etc.) on every minimap draw, CPU and GPU ran one after the other.
   Now DYNAMIC|WRITEONLY in the DEFAULT pool and locked with DISCARD (fresh memory per lock, no wait).
   g_mm_sync = 1: old behaviour (for comparison in game, INI [Minimap] SyncLock). */
typedef struct { void *src, *scr; UINT size; int dyn, isdyn; UINT end; } MMS;   /* dyn = mode it was made for, isdyn = really dynamic */
static MMS g_mms[8];
static void *mm_scratch(VBS *e)
{
    int i, dyn = !g_mm_sync; DWORD d[6];
    for (i = 0; i < 8; i++) if (g_mms[i].src == e->vb && g_mms[i].scr && g_mms[i].size == e->size && g_mms[i].dyn == dyn) return g_mms[i].scr;
    for (i = 0; i < 8; i++) if (!g_mms[i].src || g_mms[i].src == e->vb) break;
    if (i == 8) { i = 0; }
    if (g_mms[i].scr) { void *t = g_mms[i].scr; g_mms[i].scr = 0; ((PFN_v)VT(t)[2])(t); }
    if (((PFN_vp)VT(e->vb)[13])(e->vb, d) < 0) { g_mms[i].src = 0; return 0; }
    if (dyn && o_CVB(g_dev3d, d[4], (d[2] & ~0x200u) | 0x208 /*DYNAMIC|WRITEONLY*/, d[5], 0 /*DEFAULT*/, &g_mms[i].scr) < 0) {
        static int ln; if (!ln++) logw("Minimap: dynamischer Hilfspuffer nicht moeglich -> alter Puffer");
        dyn = 0; }
    if (!dyn && o_CVB(g_dev3d, d[4], d[2], d[5], d[3], &g_mms[i].scr) < 0) { g_mms[i].scr = 0; g_mms[i].src = 0; return 0; }
    g_mms[i].src = e->vb; g_mms[i].size = e->size; g_mms[i].dyn = !g_mm_sync; g_mms[i].isdyn = dyn; g_mms[i].end = 0;   /* fallback keeps the mode tag so it is not recreated every frame */
    return g_mms[i].scr;
}
/* v1.30: DISCARD on every lock meant a new ~114 KB buffer per map marker (100 enemies = 100 per frame), the driver stalled (16 % of the
   samples in slow frames). The game fills its own buffer front to back, so everything behind the last written byte (end) is unused
   since the last DISCARD: lock that with NOOVERWRITE, DISCARD only when the game starts again at the front. */
static DWORD mm_lockfl(VBS *e, UINT a, UINT n)
{
    int i; DWORD fl; for (i = 0; i < 8; i++) if (g_mms[i].src == e->vb && g_mms[i].scr) break;
    if (i == 8 || !g_mms[i].isdyn) return 0;
    fl = g_mms[i].end && a >= g_mms[i].end ? 0x1000 /*NOOVERWRITE*/ : 0x2000 /*DISCARD*/;
    g_mms[i].end = a + n;
    return fl;
}
static void mm_release_all(void) { int i; for (i = 0; i < 8; i++) if (g_mms[i].scr) { void *t = g_mms[i].scr; g_mms[i].scr = 0; g_mms[i].src = 0; ((PFN_v)VT(t)[2])(t); } }
/* v30: minimap texture (stage 0) saved once as TGA to grafikmod\minimap_tex<n>.tga + state to the log */
static BYTE g_mm_row[4096];
static void mm_dump(void *d, int n)
{
    void *tx = 0; DWORD ds[8], co = 0, ao = 0, a1 = 0, ab = 0, wr; struct { int pitch; BYTE *bits; } lr; char b[200]; HANDLE h; UINT x, y, W, H, f; BYTE hd[18];
    ((HRESULT (WINAPI *)(void*, DWORD, DWORD, DWORD*))VT(d)[62])(d, 0, 1, &co);
    ((HRESULT (WINAPI *)(void*, DWORD, DWORD, DWORD*))VT(d)[62])(d, 0, 4, &ao);
    ((HRESULT (WINAPI *)(void*, DWORD, DWORD, DWORD*))VT(d)[62])(d, 0, 5, &a1);
    ((HRESULT (WINAPI *)(void*, DWORD, DWORD*))VT(d)[51])(d, 27, &ab);
    if (((HRESULT (WINAPI *)(void*, DWORD, void**))VT(d)[60])(d, 0, &tx) < 0 || !tx) { logw("Minimap-Dump: keine Textur"); return; }
    if (((HRESULT (WINAPI *)(void*, UINT, DWORD*))VT(tx)[14])(tx, 0, ds) < 0) { logw("Minimap-Dump: GetLevelDesc fehlgeschlagen"); goto out; }
    W = ds[6]; H = ds[7]; f = ds[0];
    wsprintfA(b, "Minimap-Textur %d: %ux%u Format %u Pool %u Usage %X | ColorOp %u AlphaOp %u AlphaArg1 %u Blend %u", n, W, H, f, ds[3], ds[2], co, ao, a1, ab); logw(b);
    if (W > 1024 || H > 2048 || (f != 21 && f != 22 && f != 23 && f != 24 && f != 25 && f != 26 && f != 28)) { logw("  Format nicht unterstuetzt"); goto out; }
    if (((HRESULT (WINAPI *)(void*, UINT, void*, void*, DWORD))VT(tx)[16])(tx, 0, &lr, 0, 0x10) < 0) { logw("  LockRect fehlgeschlagen"); goto out; }
    wsprintfA(b, "%s" MODDIR "minimap_tex%d.tga", g_dir, n);
    h = CreateFileA(b, 0x40000000, 1, 0, 2, 0x80, 0);
    if (h != (HANDLE)-1) {
        memset(hd, 0, 18); hd[2] = 2; hd[12] = (BYTE)W; hd[13] = (BYTE)(W >> 8); hd[14] = (BYTE)H; hd[15] = (BYTE)(H >> 8); hd[16] = 32; hd[17] = 0x28;
        WriteFile(h, hd, 18, &wr, 0);
        for (y = 0; y < H; y++) { const BYTE *s = lr.bits + y * lr.pitch; BYTE *o = g_mm_row;
            for (x = 0; x < W; x++, o += 4) {
                DWORD v; UINT r, g, bl, a;
                if (f == 21 || f == 22) { v = ((const DWORD *)s)[x]; a = f == 22 ? 255 : v >> 24; r = v >> 16 & 255; g = v >> 8 & 255; bl = v & 255; }
                else if (f == 28) { a = s[x]; r = g = bl = 255; }
                else { v = ((const WORD *)s)[x];
                    if (f == 23) { a = 255; r = (v >> 11) * 255 / 31; g = (v >> 5 & 63) * 255 / 63; bl = (v & 31) * 255 / 31; }
                    else if (f == 26) { a = (v >> 12) * 17; r = (v >> 8 & 15) * 17; g = (v >> 4 & 15) * 17; bl = (v & 15) * 17; }
                    else { a = f == 24 ? 255 : (v >> 15) * 255; r = (v >> 10 & 31) * 255 / 31; g = (v >> 5 & 31) * 255 / 31; bl = (v & 31) * 255 / 31; } }
                o[0] = (BYTE)bl; o[1] = (BYTE)g; o[2] = (BYTE)r; o[3] = (BYTE)a; }
            WriteFile(h, g_mm_row, W * 4, &wr, 0); }
        CloseHandle(h); logw("  -> gespeichert");
    }
    ((HRESULT (WINAPI *)(void*, UINT))VT(tx)[17])(tx, 0);
out:
    ((PFN_v)VT(tx)[2])(tx);
}
/* v32: map only inside the flight boundary (polygon -> triangles -> clipped to the quad, UV from quad corners) */
static void bd_update(void);
static float fsqrt(float x) { float r; __asm__("sqrtss %1, %0" : "=x"(r) : "x"(x)); return r; }
static float tri_cr(int a, int b, int c) { return (g_bd[2*b] - g_bd[2*a]) * (g_bd[2*c+1] - g_bd[2*a+1]) - (g_bd[2*b+1] - g_bd[2*a+1]) * (g_bd[2*c] - g_bd[2*a]); }
static void bd_triang(void)   /* ear clipping, fallback for degenerate polygons */
{
    int idx[256], m = g_bdn, i, k, fail = 0; float ar = 0;
    g_bd_ntri = 0;
    if (m >= 4 && g_bd[0] == g_bd[2 * (m - 1)] && g_bd[1] == g_bd[2 * (m - 1) + 1]) m--;
    if (m < 3) return;
    for (i = 0; i < m; i++) { int j = (i + 1) % m; idx[i] = i; ar += g_bd[2*i] * g_bd[2*j+1] - g_bd[2*j] * g_bd[2*i+1]; }
    i = 0;
    while (m > 3) {
        int a = idx[(i + m - 1) % m], b = idx[i], c = idx[(i + 1) % m], ear = tri_cr(a, b, c) * ar > 0;
        for (k = 0; k < m && ear; k++) { int q = idx[k];
            if (q != a && q != b && q != c && tri_cr(a, b, q) * ar > 0 && tri_cr(b, c, q) * ar > 0 && tri_cr(c, a, q) * ar > 0) ear = 0; }
        if (ear || fail > m) {
            g_bd_tri[3 * g_bd_ntri] = a; g_bd_tri[3 * g_bd_ntri + 1] = b; g_bd_tri[3 * g_bd_ntri + 2] = c; g_bd_ntri++;
            for (k = i; k < m - 1; k++) idx[k] = idx[k + 1];
            m--; fail = 0; if (i >= m) i = 0;
        } else { fail++; i = (i + 1) % m; }
    }
    g_bd_tri[3 * g_bd_ntri] = idx[0]; g_bd_tri[3 * g_bd_ntri + 1] = idx[1]; g_bd_tri[3 * g_bd_ntri + 2] = idx[2]; g_bd_ntri++;
}
static int mk_ok(void)
{
    float du = g_mm_uv[2] - g_mm_uv[0], dv = g_mm_uv[3] - g_mm_uv[1];
    if (!g_mm_maske || g_bdn < 3 || g_bdw <= 0 || g_ss_stride < 28 || g_ss_stride > 32) return 0;
    if (!(du > 0.01f || du < -0.01f) || !(dv > 0.01f || dv < -0.01f)) return 0;
    if (g_bd_ntri < 0) bd_triang();
    return g_bd_ntri > 0;
}
static BYTE g_mk[4800 * 32];
static HRESULT mk_draw(void *d, const BYTE *src, UINT st)
{
    const float *lo = 0, *hi = 0; float slo = 1e9f, shi = -1e9f, du = g_mm_uv[2] - g_mm_uv[0], dv = g_mm_uv[3] - g_mm_uv[1], X[256], Y[256], L, T, R, B;
    int i, k, t, n = 0; HRESULT hr = 0;
    for (i = 0; i < 4; i++) { const float *q = (const float *)(src + i * st); float s = q[0] + q[1];
        if (s < slo) { slo = s; lo = q; } if (s > shi) { shi = s; hi = q; } }
    L = lo[0]; T = lo[1]; R = hi[0]; B = hi[1];
    if (R - L < 1 || B - T < 1) return 0;
    for (i = 0; i < g_bdn; i++) {
        X[i] = g_mm_box[0] + (g_bd[2 * i] / g_bdw - g_mm_uv[0]) / du * (g_mm_box[2] - g_mm_box[0]);
        Y[i] = g_mm_box[1] + (1.0f - g_bd[2 * i + 1] / g_bdw - g_mm_uv[1]) / dv * (g_mm_box[3] - g_mm_box[1]);
    }
    for (t = 0; t < g_bd_ntri; t++) {
        float px[12], py[12], qx[12], qy[12]; int m = 3, e;
        for (k = 0; k < 3; k++) { px[k] = X[g_bd_tri[3 * t + k]]; py[k] = Y[g_bd_tri[3 * t + k]]; }
        for (e = 0; e < 4 && m; e++) {   /* Sutherland-Hodgman against the quad box */
            int o = 0;
            for (k = 0; k < m; k++) { int j = (k + 1) % m;
                float d0 = e == 0 ? px[k] - L : e == 1 ? R - px[k] : e == 2 ? py[k] - T : B - py[k];
                float d1 = e == 0 ? px[j] - L : e == 1 ? R - px[j] : e == 2 ? py[j] - T : B - py[j];
                if (d0 >= 0) { qx[o] = px[k]; qy[o] = py[k]; o++; }
                if ((d0 >= 0) != (d1 >= 0)) { float f = d0 / (d0 - d1); qx[o] = px[k] + (px[j] - px[k]) * f; qy[o] = py[k] + (py[j] - py[k]) * f; o++; }
            }
            m = o; for (k = 0; k < m; k++) { px[k] = qx[k]; py[k] = qy[k]; }
        }
        for (k = 1; k + 1 < m && n + 3 <= 4800; k++) { int v[3] = { 0, k, k + 1 }, z;
            for (z = 0; z < 3; z++) { float x = px[v[z]], y = py[v[z]], *q = (float *)(g_mk + n * st);
                memcpy(q, lo, st);
                q[5] = lo[5] + (x - L) / (R - L) * (hi[5] - lo[5]); q[6] = lo[6] + (y - T) / (B - T) * (hi[6] - lo[6]);
                q[0] = (MMX(x) * g_st_c + g_st_o) * g_sx; q[1] = MMY(y) * g_sy; n++; } }
    }
    if (n) hr = (o_DPUP ? o_DPUP : (PFN_DPUP)VT(d)[D_DrawPrimitiveUP])(d, 4 /*TRIANGLELIST*/, n / 3, g_mk, st);
    { static int ln; if (ln < 6) { char b[96]; ln++; wsprintfA(b, "Maske: %d Ecken, hr=0x%08X, Quad %d,%d-%d,%d", n, hr, (int)L, (int)T, (int)R, (int)B); logw(b); } }
    o_SSS(d, 0, g_ss_vb, st);   /* DrawPrimitiveUP resets stream 0 */
    return hr;
}
static int mm_draw(void *d, DWORD pt, UINT mi, UINT nv, UINT si, UINT pc, HRESULT *hr)
{
    VBS *e = g_ss_vb ? vbs_get(g_ss_vb, 0) : 0; void *ib = 0, *scr; UINT base = 0, a, i, st = g_ss_stride; float bx[4] = { 1e9f, 1e9f, -1e9f, -1e9f }, w, h; BYTE *p;
    if (!e || !e->sh || st < 16 || ((HRESULT (WINAPI *)(void*, void**, UINT*))VT(d)[86])(d, &ib, &base) < 0) { g_mm_act = 0; return 0; }
    if (ib) ((PFN_v)VT(ib)[2])(ib);
    a = (base + mi) * st;
    if (a + nv * st > e->cap) { g_mm_act = 0; return 0; }
    for (i = 0; i < nv; i++) { const float *q = (const float *)(e->sh + a + i * st);
        if (q[0] < bx[0]) bx[0] = q[0]; if (q[0] > bx[2]) bx[2] = q[0]; if (q[1] < bx[1]) bx[1] = q[1]; if (q[1] > bx[3]) bx[3] = q[1]; }
    w = bx[2] - bx[0]; h = bx[3] - bx[1];
    /* v0.84: size limits follow the game height (the game draws the map smaller below 720 px, e.g. 1920x540);
       a small aspect tolerance instead of a fixed 2 px. Rejected large quads on the right are logged once for analysis. */
    { float lo = g_gh < 720 ? 150.0f * g_gh / 720 - 8 : 150.0f, hi = g_gh > 720 ? 400.0f * g_gh / 720 : 400.0f, tol = w * 0.03f + 2;
    if (!g_mm_act && nv == 4 && w - h < tol && h - w < tol && w >= lo && w <= hi && bx[0] > g_gw * 0.5f) {
        float tx = bx[0], ty = bx[1];
        g_mm_act = 1; g_mm_seen = 1; g_mm_q = 0; memcpy(g_mm_box, bx, 16);
        if (g_mm_x >= 0 && g_mm_y >= 0) { tx = (float)g_mm_x; ty = (float)g_mm_y; }
        else if (g_mm_corner >= 1 && g_mm_corner <= 4) {
            tx = (g_mm_corner == 1 || g_mm_corner == 3) ? (float)g_mm_mx : g_gw - w * g_mm_sc - g_mm_mx;
            ty = (g_mm_corner <= 2) ? (float)g_mm_my : g_gh - h * g_mm_sc - g_mm_my;
        }
        g_mm_dx = tx - bx[0]; g_mm_dy = ty - bx[1];
    } else if (g_mm_act) {
        float cx = (bx[0] + bx[2]) * 0.5f, cy = (bx[1] + bx[3]) * 0.5f;
        int big = w > 26 || h > 26, boxsz = w - (g_mm_box[2] - g_mm_box[0]) < 2 && (g_mm_box[2] - g_mm_box[0]) - w < 2;
        if (cx < g_mm_box[0] - 24 || cx > g_mm_box[2] + 24 || cy < g_mm_box[1] - 24 || cy > g_mm_box[3] + 24) g_mm_act = 0;
        else if (big && !boxsz) {   /* v41: large quad (e.g. mouse cursor) is not a minimap marker -> draw normally */
            static int ln; if (ln < 8) { char b[96]; ln++; wsprintfA(b, "MM: Quad %dx%d bei %d,%d ignoriert (kein Kartensymbol)", (int)w, (int)h, (int)bx[0], (int)bx[1]); logw(b); }
            g_mm_act = 0;
        }
        else g_mm_q++;
    } else if (!g_mm_seen && nv == 4 && w >= 60 && h >= 60 && bx[0] > g_gw * 0.5f) {
        static int ln; if (ln < 10) { char b[112]; ln++; wsprintfA(b, "MM: Kandidat %dx%d bei %d,%d abgelehnt (Spiel %dx%d)", (int)w, (int)h, (int)bx[0], (int)bx[1], g_gw, g_gh); logw(b); }
    } }
    if (!g_mm_act) return 0;
    if (!g_mm_on) { *hr = 0; return 1; }   /* v38: minimap off -> draw nothing */
    {   /* map quads (same box): index 0/1 */
        int full = bx[0] - g_mm_box[0] < 1 && g_mm_box[0] - bx[0] < 1 && bx[3] - g_mm_box[3] < 1 && g_mm_box[3] - bx[3] < 1;
        if (full && g_mm_q < 2 && !(g_mm_dumped & (1 << g_mm_q))) { g_mm_dumped |= 1 << g_mm_q; mm_dump(d, g_mm_q); }
        if (full && g_mm_q == 0 && st >= 28) {   /* texture coordinates top left / bottom right (for the outline) */
            float lo = 1e9f, hi = -1e9f;
            for (i = 0; i < nv; i++) { const float *q = (const float *)(e->sh + a + i * st); float sxy = q[0] + q[1];
                if (sxy < lo) { lo = sxy; g_mm_uv[0] = q[5]; g_mm_uv[1] = q[6]; }
                if (sxy > hi) { hi = sxy; g_mm_uv[2] = q[5]; g_mm_uv[3] = q[6]; } }
        }
        { static void *dg; static int dn; if (dg != g_bd_area) { dg = g_bd_area; dn = 0; }   /* v33: diagnostics per area */
            if (dn < 10) { char b[160]; dn++; wsprintfA(b, "MM-Quad q=%d nv=%d pc=%d st=%d box=%d,%d-%d,%d full=%d maske=%d bdn=%d tri=%d", g_mm_q, nv, pc, st, (int)bx[0], (int)bx[1], (int)bx[2], (int)bx[3], full, g_mm_maske, g_bdn, g_bd_ntri); logw(b); } }
        if (full && g_mm_maske) {   /* v32/v33: only inside the flight boundary (all map quads) */
            if (g_mm_q == 0) bd_update();
            if (nv == 4 && mk_ok()) {
                if (g_mm_q == 0 && g_mm_bg > 0 && g_mm_bgon) {
                    typedef HRESULT (WINAPI *GT)(void*, DWORD, DWORD, DWORD*); typedef HRESULT (WINAPI *ST)(void*, DWORD, DWORD, DWORD);
                    DWORD ao = 0, a1 = 0, tf = 0;
                    ((GT)VT(d)[62])(d, 0, 4, &ao); ((GT)VT(d)[62])(d, 0, 5, &a1); ((HRESULT (WINAPI *)(void*, DWORD, DWORD*))VT(d)[51])(d, 60, &tf);
                    ((ST)VT(d)[63])(d, 0, 4, 2); ((ST)VT(d)[63])(d, 0, 5, 3);
                    ((HRESULT (WINAPI *)(void*, DWORD, DWORD))VT(d)[50])(d, 60, (DWORD)(g_mm_bg * 255 / 100) << 24 | 0xFFFFFF);
                    mk_draw(d, e->sh + a, st);
                    ((ST)VT(d)[63])(d, 0, 4, ao); ((ST)VT(d)[63])(d, 0, 5, a1); ((HRESULT (WINAPI *)(void*, DWORD, DWORD))VT(d)[50])(d, 60, tf);
                }
                *hr = mk_draw(d, e->sh + a, st); return 1;
            }
        }
        if (!(scr = mm_scratch(e)) || o_VBLock(scr, a, nv * st, &p, mm_lockfl(e, a, nv * st)) < 0) return 0;   /* v0.93: DISCARD, v1.30: NOOVERWRITE where possible */
        memcpy(p, e->sh + a, nv * st);
        for (i = 0; i < nv; i++) { float *q = (float *)(p + i * st);
            q[0] = (MMX(q[0]) * g_st_c + g_st_o) * g_sx; q[1] = MMY(q[1]) * g_sy; }
        o_VBUnlock(scr);
        o_SSS(d, 0, scr, st);
        if (full && g_mm_q == 0 && g_mm_bg > 0 && g_mm_bgon) {   /* background: map texture with fixed opacity (including unexplored parts) */
            typedef HRESULT (WINAPI *GT)(void*, DWORD, DWORD, DWORD*); typedef HRESULT (WINAPI *ST)(void*, DWORD, DWORD, DWORD);
            DWORD ao = 0, a1 = 0, tf = 0;
            ((GT)VT(d)[62])(d, 0, 4, &ao); ((GT)VT(d)[62])(d, 0, 5, &a1); ((HRESULT (WINAPI *)(void*, DWORD, DWORD*))VT(d)[51])(d, 60, &tf);
            ((ST)VT(d)[63])(d, 0, 4, 2); ((ST)VT(d)[63])(d, 0, 5, 3);
            ((HRESULT (WINAPI *)(void*, DWORD, DWORD))VT(d)[50])(d, 60, (DWORD)(g_mm_bg * 255 / 100) << 24 | 0xFFFFFF);
            o_DIP(d, pt, mi, nv, si, pc);
            ((ST)VT(d)[63])(d, 0, 4, ao); ((ST)VT(d)[63])(d, 0, 5, a1); ((HRESULT (WINAPI *)(void*, DWORD, DWORD))VT(d)[50])(d, 60, tf);
        }
        *hr = o_DIP(d, pt, mi, nv, si, pc); o_SSS(d, 0, g_ss_vb, st);
    }
    return 1;
}
static int rd_ok(const void *p, DWORD n)   /* memory readable? (VirtualQuery) */
{
    DWORD mbi[7];
    if (!p || !VirtualQuery(p, mbi, sizeof(mbi)) || mbi[4] != 0x1000 || (mbi[5] & 0x101) || !(mbi[5] & 0xEE)) return 0;
    return (DWORD)p + n <= mbi[0] + mbi[3];
}
static void bd_update(void)   /* flight boundary of the current area from game memory */
{
    BYTE *app, *p, *ar; int n, i; float *pt, mx = 0;
    g_bdn = 0;
    if (!rd_ok((void *)0x65AF70, 4) || !(app = *(BYTE **)0x65AF70) || !rd_ok(app + 0x1C, 4) || !(p = *(BYTE **)(app + 0x1C))
        || !rd_ok(p + 0x38, 4) || !(ar = *(BYTE **)(p + 0x38)) || !rd_ok(ar + 0x8C, 0x24)) return;
    n = *(int *)(ar + 0x8C); pt = *(float **)(ar + 0x98);
    if (n < 3 || n > 256 || !rd_ok(pt, n * 8)) return;
    for (i = 0; i < 2 * n; i++) { float v = pt[i]; if (!(v >= 0 && v <= 20000)) return; if (v > mx) mx = v; }
    if (g_mm_kdreh & 7) {   /* v36: rotate (90 degree steps) / mirror the outline around the world centre, for alignment */
        static float rp[512]; float c = (g_mm_welt > 0 ? (float)g_mm_welt : (mx > 3072 ? 6144.0f : 3072.0f)) * 0.5f;
        for (i = 0; i < n; i++) { float u = pt[2*i] - c, v = pt[2*i+1] - c, t; int r;
            if (g_mm_kdreh & 4) u = -u;
            for (r = 0; r < (g_mm_kdreh & 3); r++) { t = u; u = -v; v = t; }
            rp[2*i] = u + c; rp[2*i+1] = v + c; }
        pt = rp;
    }
    { static int pn, pk = -1; int ch = n != pn || g_mm_kplus != pk;
      if (!ch) for (i = 0; i < 2 * n; i++) if (g_bdr[i] != pt[i]) { ch = 1; break; }
      pn = n; pk = g_mm_kplus;
      if (ch) {   /* v35: offset the outline outwards by g_mm_kplus world units (mitred, limited) */
          float ar = 0, d = (float)g_mm_kplus;
          g_bd_ntri = -1; memcpy(g_bdr, pt, n * 8);
          for (i = 0; i < n; i++) { int j = (i + 1) % n; ar += pt[2*i] * pt[2*j+1] - pt[2*j] * pt[2*i+1]; }
          if (ar < 0) d = -d;   /* winding: outside = right of the edge for CCW */
          for (i = 0; i < n; i++) {
              int a = i, b = i, k; float ex, ey, l1, l2, n1x = 0, n1y = 0, n2x = 0, n2y = 0, mx2, my2, ml, dt;
              for (k = 1; k < n; k++) { a = (i - k + n) % n; if (pt[2*a] != pt[2*i] || pt[2*a+1] != pt[2*i+1]) break; }
              for (k = 1; k < n; k++) { b = (i + k) % n; if (pt[2*b] != pt[2*i] || pt[2*b+1] != pt[2*i+1]) break; }
              ex = pt[2*i] - pt[2*a]; ey = pt[2*i+1] - pt[2*a+1]; l1 = fsqrt(ex * ex + ey * ey);
              if (l1 > 0) { n1x = ey / l1; n1y = -ex / l1; }
              ex = pt[2*b] - pt[2*i]; ey = pt[2*b+1] - pt[2*i+1]; l2 = fsqrt(ex * ex + ey * ey);
              if (l2 > 0) { n2x = ey / l2; n2y = -ex / l2; }
              mx2 = n1x + n2x; my2 = n1y + n2y; ml = fsqrt(mx2 * mx2 + my2 * my2);
              if (ml < 1e-4f) { mx2 = n1x; my2 = n1y; ml = 1; }
              mx2 /= ml; my2 /= ml; dt = mx2 * n1x + my2 * n1y; if (dt < 0.35f) dt = 0.35f;
              g_bd[2*i] = pt[2*i] + mx2 * d / dt; g_bd[2*i+1] = pt[2*i+1] + my2 * d / dt;
          }
      } }
    g_bdn = n;
    g_bdw = g_mm_welt > 0 ? (float)g_mm_welt : (mx > 3072 ? 6144.0f : 3072.0f);
    if (ar != g_bd_area) {
        char b[160], nm[40] = "?"; const char *s = 0; g_bd_area = ar;
        if (rd_ok(ar + 0xAC, 4)) { s = *(const char **)(ar + 0xAC); if (rd_ok(s, 32)) { for (i = 0; i < 31 && s[i] >= 32; i++) nm[i] = s[i]; nm[i] = 0; } }
        wsprintfA(b, "Kontur: Gebiet %08X \"%s\" Punkte %d Welt %d  P0 %d;%d  UV %d,%d-%d,%d (x100)", (DWORD)ar, nm, n, (int)g_bdw, (int)pt[0], (int)pt[1],
                  (int)(g_mm_uv[0] * 100), (int)(g_mm_uv[1] * 100), (int)(g_mm_uv[2] * 100), (int)(g_mm_uv[3] * 100));
        logw(b);
    }
}
static void seg(float ax, float ay, float bx, float by, float t, DWORD c);
static void rect(float x, float y, float w, float h, DWORD c);
static void text(int x, int y, const char *s, DWORD c);
static int g_s;
static int player_pos(float *p)   /* v39: player position E+0x144/148/14C (like the trainer: P = [[[[0x65AF70]+0x44]+0x28]+0x88], U = 0x427C80(P+0x30), E = [U+0xF94]) */
{
    BYTE *app, *a, *b, *P, *U, *E;
    if (!rd_ok((void *)0x65AF70, 4) || !(app = *(BYTE **)0x65AF70) || !rd_ok(app + 0x44, 4) || !(a = *(BYTE **)(app + 0x44))
        || !rd_ok(a + 0x28, 4) || !(b = *(BYTE **)(a + 0x28)) || !rd_ok(b + 0x88, 4) || !(P = *(BYTE **)(b + 0x88)) || !rd_ok(P, 0x48)) return 0;
    if (*(int *)(P + 0x38) <= 0 || !rd_ok(*(void **)(P + 0x44), 4)) return 0;
    U = ((BYTE *(__thiscall *)(void *))0x427C80)(P + 0x30);
    if (!U || !rd_ok(U, 0xFA0) || !(E = *(BYTE **)(U + 0xF94)) || !rd_ok(E + 0x144, 12)) return 0;
    memcpy(p, E + 0x144, 12); return 1;
}
static void mm_coords(void)   /* v39: coordinates centred below the minimap */
{
    float p[3]; char l[48]; int s = g_mm_ksz ? g_mm_ksz : g_s, s0 = g_s, pad = 2 * s, w, x, y;
    if (!player_pos(p)) return;
    g_s = s;   /* text() draws with g_s */
    wsprintfA(l, "X %d   Y %d   H %d", (int)p[0], (int)p[1], (int)p[2]);
    w = slen(l) * 6 * s + 2 * pad;
    x = (int)((MMX(g_mm_box[0]) + MMX(g_mm_box[2])) * 0.5f * g_sx) - w / 2; y = (int)(MMY(g_mm_box[3]) * g_sy) + 3 * s;
    if (x < 0) x = 0; if (x + w > g_bbw) x = g_bbw - w; if (y + 7 * s + 2 * pad > g_bbh) y = (int)(MMY(g_mm_box[1]) * g_sy) - 7 * s - 2 * pad - 3 * s;
    rect((float)x, (float)y, (float)w, (float)(7 * s + 2 * pad), 0x90000000);
    text(x + pad, y + pad, l, 0xFFFFE080);
    g_s = s0;
}
static void mm_frame(void)   /* in the overlay: frame around the (moved) minimap, real pixels */
{
    float x0 = MMX(g_mm_box[0]) * g_sx, y0 = MMY(g_mm_box[1]) * g_sy, x1 = MMX(g_mm_box[2]) * g_sx, y1 = MMY(g_mm_box[3]) * g_sy;
    float t = g_mm_th * g_sx, o = 1.0f;
    if (g_mm_kontur) bd_update();
    if (g_mm_kontur && g_bdn && g_bdw > 0) {   /* outline: world (X right, Y up) -> texture s = X/W, t = 1 - Y/W -> screen */
        float du = g_mm_uv[2] - g_mm_uv[0], dv = g_mm_uv[3] - g_mm_uv[1], px[256], py[256]; int i, j;
        if (du > 0.01f || du < -0.01f) if (dv > 0.01f || dv < -0.01f) {
            for (i = 0; i < g_bdn; i++) {
                px[i] = x0 + (g_bd[2 * i] / g_bdw - g_mm_uv[0]) / du * (x1 - x0);
                py[i] = y0 + (1.0f - g_bd[2 * i + 1] / g_bdw - g_mm_uv[1]) / dv * (y1 - y0);
            }
            for (i = 0; i < g_bdn; i++) { j = (i + 1) % g_bdn; seg(px[i], py[i], px[j], py[j], t + 2 * o, 0xFF000000); }
            for (i = 0; i < g_bdn; i++) { j = (i + 1) % g_bdn; seg(px[i], py[i], px[j], py[j], t, g_mm_kcol); }
        }
    }
    if (!g_mm_frame) return;
    rect(x0 - t - o, y0 - t - o, x1 - x0 + 2 * (t + o), o, 0xFF000000); rect(x0 - t - o, y1 + t, x1 - x0 + 2 * (t + o), o, 0xFF000000);
    rect(x0 - t - o, y0 - t, o, y1 - y0 + 2 * t, 0xFF000000);         rect(x1 + t, y0 - t, o, y1 - y0 + 2 * t, 0xFF000000);
    rect(x0 - t, y0 - t, x1 - x0 + 2 * t, t, g_mm_col); rect(x0 - t, y1, x1 - x0 + 2 * t, t, g_mm_col);
    rect(x0 - t, y0, t, y1 - y0, g_mm_col);             rect(x1, y0, t, y1 - y0, g_mm_col);
}
/* v0.63: diagnostics of ground decals from 0x458DF0 (target circle vs. spell effects): effect object [0x65AF34], type +0x30, texture size */
static void tgt_diag(void)
{
    const BYTE *o = *(const BYTE **)0x65AF34; DWORD sd[8]; char b[400], t[16]; int i;
    memset(sd, 0, sizeof(sd));
    if (g_tex0) ((HRESULT (WINAPI *)(void*, UINT, DWORD*))VT(g_tex0)[14])(g_tex0, 0, sd);
    wsprintfA(b, "  TGT obj=%08X typ=%.4s tex=%08X %ux%u fmt=%u e2=%u |", (DWORD)o, o ? (const char *)(o + 0x30) : "----", (DWORD)g_tex0, sd[6], sd[7], sd[0], o ? o[0xE2] : 0);
    if (o) for (i = 0; i < 32; i++) { wsprintfA(t, " %08X", ((const DWORD *)o)[i]); scat(b, t); }
    capw(b);
}
/* v0.96: the game draws the mouse cursor last via the quad function 0x4E63E5 <- 0x4E45AF <- 0x4CFF33 (cursor) / 0x4D006F (dot).
   The minimap outline/frame/coordinates are drawn right before it, so the cursor stays on top. */
static int g_mm_mid; static void draw_overlay(void *dev, int mid);
static __attribute__((noinline)) int mm_cursor_chain(void)
{
    volatile DWORD mark = 0; DWORD *sp = (DWORD *)&mark, *end = sp + 1024; int k = 0;
    for (; sp < end && k < 6; sp++) if (is_retaddr(*sp)) { if (*sp == 0x4CFF33 || *sp == 0x4D006F) return 1; k++; }
    return 0;
}
static HRESULT WINAPI hk_DIP(void *d, DWORD pt, UINT mi, UINT nv, UINT si, UINT pc)
{
    if (!g_st_draw && g_auto) ft_first();
    g_st_draw++; g_st_prim += pc;
    void *t; HRESULT hr;
    query_state(d);
    if (fb_on && nv <= 100 && g_fvf == 0x11A && (pt == 4 || pt == 5) && !g_capturing && !g_in_overlay && !g_fog_sbrec
        && (DWORD)__builtin_return_address(0) - 0x472000 < 0xE000 && fb_add(d, pt, mi, nv, si, pc)) return 0;   /* v1.34 */
    fb_sync(d);
    if (g_capturing && !g_in_overlay && (DWORD)__builtin_return_address(0) == 0x459308) tgt_diag();   /* v0.63 */
    if (!g_mm_mid && !g_in_overlay && g_rt_bb && (DWORD)__builtin_return_address(0) == 0x4E63E5 && g_mm_seen && g_mm_on
        && (g_mm_frame || g_mm_kontur || g_mm_koord) && g_menu_a < 0.5f && !g_photo && IS_RHW() && mm_cursor_chain()) {
        g_mm_mid = 1; draw_overlay(d, 1); query_state(d); }   /* v0.96 */
    if (HUD_SKIP() || TGT_SKIP()) { if (g_capturing && !g_in_overlay) cap_draw("SKIP-DIP", pt, nv, 0, 0, 0); return 0; } t = draw_twin();
    if (g_capturing && !g_in_overlay) {
        cap_draw(t ? "DIP*" : "DIP", pt, nv, 0, 0, 0);
        if (IS_RHW()) { VBS *e = g_ss_vb ? vbs_get(g_ss_vb, 0) : 0; void *ib = 0; UINT base = 0;
            if (e && e->sh && ((HRESULT (WINAPI *)(void*, void**, UINT*))VT(d)[86])(d, &ib, &base) >= 0) {
                UINT a = (base + mi) * g_ss_stride, i; float bx[4] = { 1e9f, 1e9f, -1e9f, -1e9f }; char b[120];
                if (ib) ((PFN_v)VT(ib)[2])(ib);
                if (g_ss_stride >= 8 && a + nv * g_ss_stride <= e->cap) {
                    for (i = 0; i < nv; i++) { const float *p = (const float *)(e->sh + a + i * g_ss_stride);
                        if (p[0] < bx[0]) bx[0] = p[0]; if (p[0] > bx[2]) bx[2] = p[0]; if (p[1] < bx[1]) bx[1] = p[1]; if (p[1] > bx[3]) bx[3] = p[1]; }
                    wsprintfA(b, "  box=%d,%d-%d,%d (logisch)", (int)bx[0], (int)bx[1], (int)bx[2], (int)bx[3]); capw(b);
                }
            }
        }
        if (IS_RHW() && !t) { char b[96]; VBS *e = g_ss_vb ? vbs_get(g_ss_vb, 0) : 0;
            wsprintfA(b, "  -> ohne Zwilling: rt_bb=%d vb=%08X eintrag=%d", g_rt_bb, (DWORD)g_ss_vb, e != 0); capw(b); }
    }
    if ((t || (!g_scale_on && g_rt_bb && IS_RHW() && g_ss_vb)) && !g_in_overlay && MM_WANT()) { HRESULT r2; if (mm_draw(d, pt, mi, nv, si, pc, &r2)) return r2; }   /* v0.85: also without HUD scaling */
    if (!t) return o_DIP(d, pt, mi, nv, si, pc);
    o_SSS(d, 0, t, g_ss_stride); hr = o_DIP(d, pt, mi, nv, si, pc); o_SSS(d, 0, g_ss_vb, g_ss_stride);
    return hr;
}
static HRESULT WINAPI hk_DPUP(void *d, DWORD pt, UINT pc, const void *v, UINT stride)
{
    if (!g_st_draw && g_auto) ft_first();
    fb_sync(d); g_qs = 2; fb_ibk = 0;   /* resets stream 0 (and the index buffer): ask again now and at the next draw */
    g_st_draw++; g_st_prim += pc;
    UINT n = nverts(pt, pc);
    if (!g_in_overlay) { DWORD f; if (((PFN_p)VT(d)[77])(d, &f) >= 0) g_fvf = f; }
    if (g_capturing && !g_in_overlay) cap_draw("DPUP", pt, n, v, 0, stride);
    if (HUD_SKIP() || TGT_SKIP()) { if (g_capturing && !g_in_overlay) capw("  -> SKIP"); return 0; }
    return o_DPUP(d, pt, pc, up_xform(v, 0, n, stride), stride);
}
static HRESULT WINAPI hk_DIPUP(void *d, DWORD pt, UINT mi, UINT nv, UINT pc, const void *idx, DWORD ifmt, const void *v, UINT stride)
{
    if (!g_st_draw && g_auto) ft_first();
    fb_sync(d); g_qs = 2; fb_ibk = 0;   /* resets stream 0 (and the index buffer): ask again now and at the next draw */
    g_st_draw++; g_st_prim += pc;
    if (!g_in_overlay) { DWORD f; if (((PFN_p)VT(d)[77])(d, &f) >= 0) g_fvf = f; }
    if (g_capturing && !g_in_overlay) cap_draw("DIPUP", pt, nv, v, mi, stride);
    if (HUD_SKIP() || TGT_SKIP()) { if (g_capturing && !g_in_overlay) capw("  -> SKIP"); return 0; }
    return o_DIPUP(d, pt, mi, nv, pc, idx, ifmt, up_xform(v, mi, nv, stride), stride);
}

/* Guard the backbuffer LockRect: the game locks the backbuffer for screenshot/preview image
   (0x4B5B4C) without error checking. With MSAA it cannot be locked -> NULL -> crash at 0x469B23.
   On failure we return a black substitute buffer. */
typedef HRESULT (WINAPI *PFN_LR)(void*, long*, const void*, DWORD);
static PFN_LR o_LockRect; static PFN_v o_UnlockRect;
static BYTE *g_fakebuf; static DWORD g_fakesz; static void *g_fakesurf;
static HRESULT WINAPI hk_LockRect(void *sf, long *lr, const void *rc, DWORD fl)
{
    HRESULT hr = o_LockRect(sf, lr, rc, fl);
    if (sf == g_bbsurf) g_st_bbl++;
    if (hr < 0 && lr && sf == g_bbsurf) {
        DWORD need = (DWORD)g_bbw * g_bbh * 4;
        static int logged; if (!logged++) { char b[96]; wsprintfA(b, "Backbuffer-LockRect hr=0x%08X -> Ersatzpuffer (Screenshot schwarz)", hr); logw(b); }
        if (g_fakesz < need) { g_fakebuf = VirtualAlloc(0, need, 0x3000, 0x04); g_fakesz = g_fakebuf ? need : 0; }
        if (g_fakebuf) { lr[0] = g_bbw * 4; lr[1] = (long)g_fakebuf; g_fakesurf = sf; return 0; }
    }
    return hr;
}
static HRESULT WINAPI hk_UnlockRect(void *sf)
{
    if (sf && sf == g_fakesurf) { g_fakesurf = 0; return 0; }
    return o_UnlockRect(sf);
}

static void grab_backbuffer(void *dev)
{
    void *s = 0;
    if (((PFN_GBB)VT(dev)[16])(dev, 0, 0, &s) >= 0 && s) {
        void *o;
        g_bbsurf = s;
        if ((o = hook_slot(VT(s), 9, (void *)hk_LockRect)))    o_LockRect = (PFN_LR)o;
        if ((o = hook_slot(VT(s), 10, (void *)hk_UnlockRect))) o_UnlockRect = (PFN_v)o;
        ((PFN_v)VT(s)[2])(s);
    }
    g_rt_bb = 1; vp_reset_full();
}

/* v0.60: fog off. State block recording stays unchanged, after ApplyStateBlock the value is re-applied. */
static PFN_uu o_SRS; static PFN_v o_BSB; static PFN_p o_ESB; static PFN_u o_ASB;
static HRESULT WINAPI hk_SRS(void *d, DWORD st, DWORD v)
{
    if (!fb_rs_same(st, v)) fb_flush(d);
    if (st == 28 && !g_in_overlay && !g_fog_sbrec) { g_fog_req = v; if (g_fog_off) v = 0; }
    return o_SRS(d, st, v);
}
static HRESULT WINAPI hk_BSB(void *d) { HRESULT r; fb_sync(d); r = o_BSB(d); if (r >= 0) g_fog_sbrec = 1; return r; }
static HRESULT WINAPI hk_ESB(void *d, DWORD *t) { g_fog_sbrec = 0; fb_unknown(); return o_ESB(d, t); }
static HRESULT WINAPI hk_ASB(void *d, DWORD t)
{
    HRESULT r; DWORD v; fb_sync(d); r = o_ASB(d, t); fb_unknown(); g_af_cur = -1;
    if (g_fog_off && !g_fog_sbrec && ((PFN_up)VT(d)[D_GetRenderState])(d, 28, &v) >= 0 && v) { g_fog_req = v; o_SRS(d, 28, 0); }
    return r;
}
static void fog_apply(void *d)   /* after toggling in the menu */
{
    DWORD v;
    g_fog_dirty = 0;
    if (!o_SRS || !d) return;
    if (g_fog_off) { if (((PFN_up)VT(d)[D_GetRenderState])(d, 28, &v) >= 0 && v) g_fog_req = v; o_SRS(d, 28, 0); }
    else o_SRS(d, 28, g_fog_req);
}

/* v1.27: anisotropic filtering. The game only knows point (1) and linear (2) minification (D3DTSS_MINFILTER 17): linear becomes
   anisotropic (3), D3DTSS_MAXANISOTROPY (21) holds the strength (1 = same as linear). The overlay and state block recordings stay unchanged.
   v1.29: only texture stage 0, and the full strength only for textures with smaller levels (models) and for the ground (af_land). Light maps,
   shadows, effects and other textures with a single level gain nothing from it and get strength 1. */
static PFN_uuu o_STSS;
static HRESULT WINAPI hk_STSS(void *d, DWORD stage, DWORD type, DWORD v)
{
    fb_flush(d);
    if (type == 17 && stage < 8 && !g_in_overlay && !g_fog_sbrec) { g_af_req[stage] = v == 3 ? 2 : v; if (!stage && g_af && g_af_max && v == 2) v = 3; }
    return o_STSS(d, stage, type, v);
}
static int fb_rs_same(DWORD st, DWORD v)
{
    if (st >= 256 || g_fog_sbrec) return 0;
    if (fb_rsk[st] && fb_rs[st] == v) return 1;
    fb_rs[st] = v; fb_rsk[st] = 1; return 0;
}
static int fb_tex_same(DWORD st, void *t)
{
    if (st >= 8 || g_fog_sbrec) return 0;
    if (fb_texk[st] && fb_tex[st] == t) return 1;
    fb_tex[st] = t; fb_texk[st] = 1; return 0;
}
static void af_set(void *d, int full)
{
    int n = full ? 1 << g_af : 1;
    if (!g_af || !g_af_max || !o_STSS || g_in_overlay || g_fog_sbrec) return;
    if (n > g_af_max) n = g_af_max;
    if (n != g_af_cur) { fb_flush(d); g_af_cur = n; o_STSS(d, 0, 21, n); }
}
static void af_tex(void *d, void *t) { if (g_af_max && !g_in_overlay) af_set(d, ((DWORD (WINAPI *)(void*))VT(t)[13])(t) > 1); }   /* 13 = GetLevelCount */
static void af_land(void *d) { af_set(d, 1); }
static void af_apply(void *d)   /* at start, after a change in the menu, after Reset */
{
    int on = g_af && g_af_max;
    g_af_dirty = 0; g_af_cur = -1;
    if (!o_STSS || !d || !g_af_max) return;
    o_STSS(d, 0, 21, 1); if (g_af_req[0] == 2) o_STSS(d, 0, 17, on ? 3 : 2);
}


/* ---- v1.34: figure batching. The game draws creatures bone by bone: each part (4..60 vertices) sets one or two world matrices and issues
 * its own draw call, up to 11000 per frame, more than half of them in runs with the same texture, material and lights. World matrices 0/1
 * are remembered instead of being set, the draw calls are collected. Any other state change ends the run (fb_flush): from FB_MIN parts on
 * the vertices are moved to world space here and drawn with one call (world matrix = identity), shorter runs are repeated as the game
 * wanted them. fb_sync = fb_flush + set the pending matrices, needed before everything that draws or reads the device state.
 * Source: FVF 0x11A (position, 3 weights, normal, texture coordinate; 44 bytes) in managed buffers, copied once per part. ---- */
typedef float v4f __attribute__((vector_size(16)));
typedef struct __attribute__((packed, aligned(4))) { v4f v; } v4u;
typedef struct { v4f r[4]; float in2; int ok; int pad[2]; } FBM;                                     /* matrix rows, 1/scale^2, uniform scale? */
typedef struct { v4f p, n; float u, v, w, pad; } FBV;
typedef struct { void *vb, *ib; UINT base, mi, nv, si, pc, pt; FBV *vs; WORD *ix; int ni; } FBP;     /* cached part; ni < 0 = unusable */
typedef struct { FBP *p; int m0, m1; } FBE;
#define FB_MIN 4
#define FB_NV 100
#define FB_HASH 16384
#define FB_ARENA 0x1000000
#define FB_MAXE 512
#define FB_MAXV 16000
#define FB_MAXI 60000
static __attribute__((aligned(16))) FBM fb_m[FB_MAXE * 2 + 2]; static int fb_nm, fb_cur[2] = { -1, -1 };
static float fb_w[2][16]; static int fb_dirty[2], fb_known[2];
static FBE fb_e[FB_MAXE]; static int fb_nv, fb_ni; static DWORD fb_blend;
static FBP fb_tab[FB_HASH]; static int fb_ntab; static BYTE *fb_arena; static DWORD fb_apos;
static void *fb_src[32]; static int fb_nsrc; static void *fb_ib; static UINT fb_base; static int fb_ibk;
static float fb_out[FB_MAXV * 8 + 8]; static WORD fb_oix[FB_MAXI];
static DWORD fb_rs[256]; static BYTE fb_rsk[256]; static void *fb_tex[8]; static BYTE fb_texk[8];
static DWORD fb_c_in, fb_c_out, fb_c_batch, fb_c_reset, fb_c_bad, fb_c_sw;                                  /* statistics */
typedef HRESULT (WINAPI *PFN_ST)(void*, DWORD, const void*); typedef HRESULT (WINAPI *PFN_SI)(void*, void*, UINT);
typedef HRESULT (WINAPI *PFN_GI)(void*, void**, UINT*);
static PFN_ST o_ST; static PFN_SI o_SI;
static const __attribute__((aligned(16))) float fb_ident[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };

static void fb_forget(void)   /* source data changed: throw the copies away (only without a pending run) */
{ memset(fb_tab, 0, sizeof(fb_tab)); fb_ntab = 0; fb_apos = 0; fb_nsrc = 0; fb_c_reset++; }
static void fb_lock(void *buf, DWORD fl)   /* the game writes to / frees a buffer */
{
    int i;
    if (fl & 0x10) return;
    for (i = 0; i < fb_nsrc; i++) if (fb_src[i] == buf) { if (g_dev3d) fb_flush(g_dev3d); fb_forget(); return; }
}
static void fb_unknown(void)   /* state block applied / device reset: nothing is known about the device state */
{ memset(fb_rsk, 0, sizeof(fb_rsk)); memset(fb_texk, 0, sizeof(fb_texk)); fb_known[0] = fb_known[1] = fb_dirty[0] = fb_dirty[1] = 0; fb_cur[0] = fb_cur[1] = -1; fb_ibk = 0; g_qs = 1; }
static int fb_note(void *b) { int i; for (i = 0; i < fb_nsrc; i++) if (fb_src[i] == b) return 1; if (fb_nsrc >= 32) return 0; fb_src[fb_nsrc++] = b; return 1; }
static void fb_load(FBP *p)   /* copy one part out of the buffers of the game */
{
    DWORD vd[6], id[5]; BYTE *vp = 0, *ip = 0; UINT i, ni = p->pt == 4 ? p->pc * 3 : p->pc + 2; int n = 0; DWORD need;
    p->ni = -1;
    if (((PFN_vp)VT(p->vb)[13])(p->vb, vd) < 0 || ((PFN_vp)VT(p->ib)[13])(p->ib, id) < 0) return;   /* desc: format, type, usage, pool, size(, fvf) */
    if (vd[3] != 1 || id[3] != 1 || id[0] != 101 || (p->base + p->mi + p->nv) * 44 > vd[4] || (p->si + ni) * 2 > id[4]) return;
    if (!fb_note(p->vb) || !fb_note(p->ib)) return;
    need = p->nv * sizeof(FBV) + ((p->pc * 6 + 15) & ~15u);
    if (((PFN_VBLock)VT(p->vb)[11])(p->vb, (p->base + p->mi) * 44, p->nv * 44, &vp, 0x10) < 0 || !vp) return;   /* v1.35: through the vtable, right class */
    p->vs = (FBV *)(fb_arena + fb_apos); p->ix = (WORD *)(p->vs + p->nv);
    for (i = 0; i < p->nv; i++) { const float *s = (const float *)(vp + i * 44); FBV *v = p->vs + i;
        v->p = (v4f){ s[0], s[1], s[2], 1 }; v->w = s[3]; v->n = (v4f){ s[6], s[7], s[8], 0 }; v->u = s[9]; v->v = s[10]; v->pad = 0; }
    ((PFN_v)VT(p->vb)[12])(p->vb);
    if (((PFN_VBLock)VT(p->ib)[11])(p->ib, p->si * 2, ni * 2, &ip, 0x10) < 0 || !ip) return;
    {   const WORD *s = (const WORD *)ip; int bad = 0;
        for (i = 0; i < ni; i++) if (s[i] < p->mi || s[i] >= p->mi + p->nv) bad = 1;
        if (!bad) for (i = 0; i < p->pc; i++) {
            WORD a, b, c;
            if (p->pt == 4) { a = s[i * 3]; b = s[i * 3 + 1]; c = s[i * 3 + 2]; }
            else { a = s[i]; b = s[i + 1 + (i & 1)]; c = s[i + 2 - (i & 1)]; }
            if (a == b || b == c || a == c) continue;
            p->ix[n++] = (WORD)(a - p->mi); p->ix[n++] = (WORD)(b - p->mi); p->ix[n++] = (WORD)(c - p->mi); }
        ((PFN_v)VT(p->ib)[12])(p->ib);
        if (bad) return;
    }
    fb_apos += need; p->ni = n;
}
static FBP *fb_part(UINT pt, UINT mi, UINT nv, UINT si, UINT pc)
{
    DWORD h = ((DWORD)g_ss_vb >> 4) * 31 + ((DWORD)fb_ib >> 4) * 17 + (fb_base + mi) * 2654435761u + si * 40503u + nv * 97 + pc; int i;
    h ^= h >> 15; h &= FB_HASH - 1;
    for (i = 0; i < 32; i++, h = (h + 1) & (FB_HASH - 1)) {
        FBP *p = &fb_tab[h];
        if (!p->vb) {
            if (fb_ntab > FB_HASH / 2 || fb_apos + nv * sizeof(FBV) + pc * 6 + 32 > FB_ARENA) return 0;
            p->vb = g_ss_vb; p->ib = fb_ib; p->base = fb_base; p->mi = mi; p->nv = nv; p->si = si; p->pc = pc; p->pt = pt; fb_ntab++;
            fb_load(p); if (p->ni < 0) fb_c_bad++;
            return p;
        }
        if (p->si == si && p->mi == mi && p->base == fb_base && p->vb == g_ss_vb && p->ib == fb_ib && p->nv == nv && p->pc == pc && p->pt == pt) return p;
    }
    return 0;
}
static int fb_mat(int k)   /* index of the current world matrix k in the pool */
{
    FBM *m; const float *s = fb_w[k]; float a, b, c; int i;
    if (fb_cur[k] >= 0) return fb_cur[k];
    m = &fb_m[fb_nm]; for (i = 0; i < 4; i++) m->r[i] = (v4f){ s[i * 4], s[i * 4 + 1], s[i * 4 + 2], s[i * 4 + 3] };
    a = s[0] * s[0] + s[1] * s[1] + s[2] * s[2]; b = s[4] * s[4] + s[5] * s[5] + s[6] * s[6]; c = s[8] * s[8] + s[9] * s[9] + s[10] * s[10];
    m->ok = a > 1e-8f && b > a * 0.98f && b < a * 1.02f && c > a * 0.98f && c < a * 1.02f && s[3] == 0 && s[7] == 0 && s[11] == 0 && s[15] == 1;
    m->in2 = m->ok ? 1.0f / a : 0;
    return fb_cur[k] = fb_nm++;
}
static int fb_add(void *d, DWORD pt, UINT mi, UINT nv, UINT si, UINT pc)   /* 1 = collected */
{
    FBP *p; int m0, m1; DWORD bl;
    if (!fb_known[0] || !g_ss_vb || g_ss_stride != 44) return 0;
    if (!fb_arena && !(fb_arena = VirtualAlloc(0, FB_ARENA, 0x3000, 0x04))) { fb_on = 0; return 0; }
    if (!fb_rsk[151]) { if (((PFN_up)VT(d)[D_GetRenderState])(d, 151, &fb_rs[151]) < 0) return 0; fb_rsk[151] = 1; }
    if (!fb_rsk[153]) { if (((PFN_up)VT(d)[D_GetRenderState])(d, 153, &fb_rs[153]) < 0) return 0; fb_rsk[153] = 1; }
    if (fb_rs[153]) { fb_c_sw++; return 0; }   /* v1.35: software vertex processing: DrawIndexedPrimitiveUP breaks the state of Direct3D 8 there */
    bl = fb_rs[151]; if (bl > 1 || (bl && !fb_known[1])) return 0;
    if (!fb_ibk) { void *ib = 0; if (((PFN_GI)VT(d)[86])(d, &ib, &fb_base) < 0 || !ib) return 0; ((PFN_v)VT(ib)[2])(ib); fb_ib = ib; fb_ibk = 1; }
    if (!fb_ib) return 0;
    if (fb_n && (fb_n >= FB_MAXE || fb_nv + nv > FB_MAXV || fb_ni + pc * 3 > FB_MAXI)) fb_flush(d);
    p = fb_part(pt, mi, nv, si, pc);
    if (!p) { if (fb_ntab > FB_HASH / 2 || fb_apos > FB_ARENA - 0x10000) { fb_flush(d); fb_forget(); } return 0; }
    if (p->ni < 0) return 0;
    if (!fb_n) { fb_nm = fb_nv = fb_ni = 0; fb_cur[0] = fb_cur[1] = -1; }
    m0 = fb_mat(0); m1 = bl ? fb_mat(1) : m0;
    if (!fb_m[m0].ok || !fb_m[m1].ok) return 0;
    fb_blend = bl; fb_e[fb_n].p = p; fb_e[fb_n].m0 = m0; fb_e[fb_n].m1 = m1; fb_n++; fb_nv += nv; fb_ni += p->ni;
    return 1;
}
#define SP(x) ((v4f){ (x), (x), (x), (x) })
static void fb_xform(const FBE *e, float *o)
{
    const FBM *a = &fb_m[e->m0], *b = &fb_m[e->m1]; const FBV *v = e->p->vs; UINT i, n = e->p->nv; int two = e->m0 != e->m1;
    v4f a0 = a->r[0], a1 = a->r[1], a2 = a->r[2], a3 = a->r[3], ai = SP(a->in2), b0 = b->r[0], b1 = b->r[1], b2 = b->r[2], b3 = b->r[3], bi = SP(b->in2);
    for (i = 0; i < n; i++, v++, o += 8) {
        v4f px = __builtin_shufflevector(v->p, v->p, 0, 0, 0, 0), py = __builtin_shufflevector(v->p, v->p, 1, 1, 1, 1), pz = __builtin_shufflevector(v->p, v->p, 2, 2, 2, 2);
        v4f nx = __builtin_shufflevector(v->n, v->n, 0, 0, 0, 0), ny = __builtin_shufflevector(v->n, v->n, 1, 1, 1, 1), nz = __builtin_shufflevector(v->n, v->n, 2, 2, 2, 2);
        v4f p = px * a0 + py * a1 + pz * a2 + a3, q = (nx * a0 + ny * a1 + nz * a2) * ai;
        if (two) { v4f w = SP(v->w), w1 = SP(1.0f - v->w);
            p = p * w + (px * b0 + py * b1 + pz * b2 + b3) * w1; q = q * w + (nx * b0 + ny * b1 + nz * b2) * bi * w1; }
        ((v4u *)o)->v = p; ((v4u *)(o + 3))->v = q; o[6] = v->u; o[7] = v->v;
    }
}
static void fb_flush(void *d)
{
    int n = fb_n, i, j, nv = 0, ni = 0;
    if (!n) return;
    fb_n = 0; fb_nv = fb_ni = 0; fb_c_in += n;
    if (n < FB_MIN) {
        int l0 = -1, l1 = -1;
        for (i = 0; i < n; i++) { FBE *e = &fb_e[i]; FBP *p = e->p;
            if (e->m0 != l0) { l0 = e->m0; o_ST(d, 256, &fb_m[l0]); }
            if (fb_blend && e->m1 != l1) { l1 = e->m1; o_ST(d, 257, &fb_m[l1]); }
            o_DIP(d, p->pt, p->mi, p->nv, p->si, p->pc); }
        fb_c_out += n;
    } else {
        for (i = 0; i < n; i++) { FBE *e = &fb_e[i]; const WORD *s = e->p->ix;
            fb_xform(e, fb_out + nv * 8);
            for (j = 0; j < e->p->ni; j++) fb_oix[ni++] = (WORD)(s[j] + nv);
            nv += e->p->nv; }
        if (ni) {
            o_ST(d, 256, fb_ident); if (fb_blend) o_SRS(d, 151, 0);
            o_SVS(d, 0x112);                                                  /* position, normal, 1 texture coordinate */
            o_DIPUP(d, 4, 0, nv, ni / 3, fb_oix, 101, fb_out, 32);            /* resets stream 0 and the index buffer */
            o_SVS(d, 0x11A); if (fb_blend) o_SRS(d, 151, fb_blend);
            o_SSS(d, 0, g_ss_vb, g_ss_stride); o_SI(d, fb_ib, fb_base);
        }
        fb_c_out++; fb_c_batch++; if (g_st_draw >= (DWORD)n) g_st_draw -= n - 1;
    }
    fb_dirty[0] = 1; if (fb_known[1]) fb_dirty[1] = 1;
}
static void fb_sync(void *d)
{
    fb_flush(d);
    if (fb_dirty[0]) { fb_dirty[0] = 0; o_ST(d, 256, fb_w[0]); }
    if (fb_dirty[1]) { fb_dirty[1] = 0; o_ST(d, 257, fb_w[1]); }
}
static HRESULT WINAPI hk_ST(void *d, DWORD t, const void *m)
{
    if ((t == 256 || t == 257) && m && !g_fog_sbrec) {
        int k = (int)t - 256; memcpy(fb_w[k], m, 64); fb_known[k] = 1; fb_cur[k] = -1;
        if (fb_on) { fb_dirty[k] = 1; return 0; }
        fb_sync(d); fb_dirty[k] = 0; return o_ST(d, t, m);
    }
    if (t < 256) fb_flush(d); else fb_sync(d);
    return o_ST(d, t, m);
}
static HRESULT WINAPI hk_SI(void *d, void *ib, UINT base) { if (!fb_ibk || ib != fb_ib || base != fb_base) fb_flush(d); if (!g_fog_sbrec) { fb_ib = ib; fb_base = base; fb_ibk = 1; } return o_SI(d, ib, base); }
static HRESULT WINAPI hk_BKLock(void *b, UINT off, UINT len, BYTE **pp, DWORD fl) { int i = bk_find(VT(b)); fb_lock(b, fl); return bk_t[i].lock(b, off, len, pp, fl); }
static unsigned long WINAPI hk_BKRelease(void *b) { unsigned long rc = bk_t[bk_find(VT(b))].rel(b); if (!rc) { rt_del(b); fb_lock(b, 0); } return rc; }
/* every other call that changes, reads or uses the device state: F = end the run, S = also set the matrices */
typedef HRESULT (WINAPI *PF0)(void*); typedef HRESULT (WINAPI *PF1)(void*, DWORD); typedef HRESULT (WINAPI *PF2)(void*, DWORD, DWORD);
typedef HRESULT (WINAPI *PF3)(void*, DWORD, DWORD, DWORD); typedef HRESULT (WINAPI *PF5)(void*, DWORD, DWORD, DWORD, DWORD, DWORD);
#define FBH0(n, f) static PF0 o_fb##n; static HRESULT WINAPI hk_fb##n(void *d) { f(d); return o_fb##n(d); }
#define FBH1(n, f) static PF1 o_fb##n; static HRESULT WINAPI hk_fb##n(void *d, DWORD a) { f(d); return o_fb##n(d, a); }
#define FBH2(n, f) static PF2 o_fb##n; static HRESULT WINAPI hk_fb##n(void *d, DWORD a, DWORD b) { f(d); return o_fb##n(d, a, b); }
#define FBH3(n, f) static PF3 o_fb##n; static HRESULT WINAPI hk_fb##n(void *d, DWORD a, DWORD b, DWORD c) { f(d); return o_fb##n(d, a, b, c); }
#define FBH5(n, f) static PF5 o_fb##n; static HRESULT WINAPI hk_fb##n(void *d, DWORD a, DWORD b, DWORD c, DWORD e, DWORD g) { f(d); return o_fb##n(d, a, b, c, e, g); }
FBH3(16, fb_flush)  /* GetBackBuffer */       FBH5(28, fb_flush)  /* CopyRects */        FBH2(29, fb_flush)  /* UpdateTexture */
FBH1(30, fb_flush)  /* GetFrontBuffer */      FBH0(35, fb_sync)   /* EndScene */         FBH2(38, fb_sync)   /* GetTransform */
FBH1(42, fb_flush)  /* SetMaterial */         FBH2(44, fb_flush)  /* SetLight */         FBH2(46, fb_flush)  /* LightEnable */
FBH2(48, fb_flush)  /* SetClipPlane */        FBH1(55, fb_sync)   /* CaptureStateBlock */ FBH2(57, fb_sync)  /* CreateStateBlock */
FBH2(66, fb_flush)  /* SetPaletteEntries */   FBH1(68, fb_flush)  /* SetCurrentTexturePalette */ FBH5(74, fb_sync) /* ProcessVertices */
FBH3(79, fb_flush)  /* SetVertexShaderConstant */ FBH1(88, fb_flush) /* SetPixelShader */ FBH3(91, fb_flush)  /* SetPixelShaderConstant */
static PF2 o_MT; static HRESULT WINAPI hk_MT(void *d, DWORD t, DWORD m) { fb_sync(d); if (t == 256 || t == 257) { fb_known[t - 256] = 0; fb_cur[t - 256] = -1; } return o_MT(d, t, m); }
static void fb_hook(void **vt)
{
    static const struct { int i; void *h, **o; } t[] = {
#define T(n) { n, (void *)hk_fb##n, (void **)&o_fb##n }
        T(16), T(28), T(29), T(30), T(35), T(38), T(42), T(44), T(46), T(48), T(55), T(57), T(66), T(68), T(74), T(79), T(88), T(91),
        { 39, (void *)hk_MT, (void **)&o_MT }, { 85, (void *)hk_SI, (void **)&o_SI }, { 37, (void *)hk_ST, (void **)&o_ST } };   /* 37 last: only then matrices are held back */
#undef T
    int i; void *o;
    fb_unknown();
    for (i = 0; i < (int)(sizeof(t) / sizeof(t[0])); i++) if (!*t[i].o) { *t[i].o = vt[t[i].i]; if (!(o = hook_slot(vt, t[i].i, t[i].h))) *t[i].o = 0; else *t[i].o = o; }
    logw(fb_on ? "Figuren-Buendelung aktiv" : "Figuren-Buendelung aus ([Graphics] FigureBatch=0)");
}
static void fb_frame(void *d, double ft, int slow)   /* once per frame; [Debug] FigureTest: 10 s with, 10 s without */
{
    static LONGLONG t0; static int n, ns; static double sum, dr; LONGLONG t; char l[420];
    if (fb_n) fb_sync(d);
    if (!g_fb_test) return;
    QueryPerformanceCounter(&t); if (!t0) t0 = t;
    if (ft < 200.0) { n++; sum += ft; dr += g_st_draw; if (slow) ns++; }
    if ((double)(t - t0) < 10.0 * (double)g_tf) return;
    wsprintfA(l, "Figurentest %s: %d Bilder, avg %d us, %d langsam, Aufrufe je Bild %d | Teile %u -> %u Aufrufe (%u Buendel) je 100 Bilder, Vorrat %d Teile / %u KB, verworfen %u, ungeeignet %u, Software %u",
        fb_on ? "MIT " : "OHNE", n, n ? (int)(sum * 1000.0 / n) : 0, ns, n ? (int)(dr / n) : 0, n ? fb_c_in * 100 / n : 0, n ? fb_c_out * 100 / n : 0, n ? fb_c_batch * 100 / n : 0,
        fb_ntab, fb_apos / 1024, fb_c_reset, fb_c_bad, n ? fb_c_sw * 100 / n : 0);
    logw(l);
    fb_sync(d); fb_on = !fb_on; n = ns = 0; sum = dr = 0; fb_c_in = fb_c_out = fb_c_batch = fb_c_sw = 0; t0 = t;
}

static void hook_draws(void *dev)
{
    void **vt = VT(dev), *o;
    if ((o = hook_slot(vt, 63, (void *)hk_STSS)))  o_STSS = (PFN_uuu)o;     /* v1.27 */
    {   /* D3DCAPS8: +0x40 TextureFilterCaps (0x400 = MINFANISOTROPIC), +0x6C MaxAnisotropy */
        DWORD caps[64], i, v; char b[80]; memset(caps, 0, sizeof(caps)); g_af_max = 0;
        if (((PFN_vp)vt[7])(dev, caps) >= 0 && (caps[16] & 0x400) && caps[27] > 1) g_af_max = caps[27] > 16 ? 16 : (int)caps[27];
        for (i = 0; i < 8; i++) g_af_req[i] = ((PFN_uup)vt[D_GetTSS])(dev, i, 17, &v) >= 0 ? v : 1;
        g_af_dirty = 1; wsprintfA(b, "Anisotrope Filterung: Karte bis %dx, eingestellt %dx", g_af_max, g_af ? 1 << g_af : 0); logw(b);
    }
    if ((o = hook_slot(vt, 23, (void *)hk_CVB)))   o_CVB = (PFN_CVB)o;
    if ((o = hook_slot(vt, 20, (void *)hk_CTex)))  o_CTex = (PFN_CTex)o;    /* v0.68 statistics */
    if ((o = hook_slot(vt, 21, (void *)hk_CVol)))  o_CVol = (PFN_CVol)o;
    if ((o = hook_slot(vt, 22, (void *)hk_CCube))) o_CCube = (PFN_CCube)o;
    if ((o = hook_slot(vt, 24, (void *)hk_CIB)))   o_CIB = (PFN_CIB)o;
    if ((o = hook_slot(vt, 31, (void *)hk_SRT)))   o_SRT = (PFN_SRT)o;
    if ((o = hook_slot(vt, 36, (void *)hk_Clear))) o_Clear = (PFN_Clear)o;
    if ((o = hook_slot(vt, 40, (void *)hk_SVP)))   o_SVP = (PFN_SVP)o;
    if ((o = hook_slot(vt, 41, (void *)hk_GVP)))   o_GVP = (PFN_GVP)o;
    if ((o = hook_slot(vt, 61, (void *)hk_STex)))  o_STex = (PFN_STex)o;
    if ((o = hook_slot(vt, 70, (void *)hk_DP)))    o_DP = (PFN_DP)o;
    if ((o = hook_slot(vt, 71, (void *)hk_DIP)))   o_DIP = (PFN_DIP)o;
    if ((o = hook_slot(vt, 72, (void *)hk_DPUP)))  o_DPUP = (PFN_DPUP)o;
    if ((o = hook_slot(vt, 73, (void *)hk_DIPUP))) o_DIPUP = (PFN_DIPUP)o;
    if ((o = hook_slot(vt, 76, (void *)hk_SVS)))   o_SVS = (PFN_SVS)o;
    if ((o = hook_slot(vt, 83, (void *)hk_SSS)))   o_SSS = (PFN_SSS)o;
    if ((o = hook_slot(vt, 50, (void *)hk_SRS)))   o_SRS = (PFN_uu)o;   /* v0.60 fog */
    if ((o = hook_slot(vt, 52, (void *)hk_BSB)))   o_BSB = (PFN_v)o;
    if ((o = hook_slot(vt, 53, (void *)hk_ESB)))   o_ESB = (PFN_p)o;
    if ((o = hook_slot(vt, 54, (void *)hk_ASB)))   o_ASB = (PFN_u)o;
    if (o_SRS) { DWORD v; if (((PFN_up)vt[D_GetRenderState])(dev, 28, &v) >= 0) g_fog_req = v; if (g_fog_off) o_SRS(dev, 28, 0); }
    g_dev3d = dev; fb_hook(vt);   /* v1.34 */
    logw("Draw-Hooks aktiv (Skalierung/Aufzeichnung)");
}

/* --- Font -------------------------------------------------------------- */
static const BYTE font_digits[10][7] = {
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},
 {31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12}};
static const BYTE font_alpha[26][7] = {
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},
 {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
 {14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
 {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
 {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,17,10,4,4,4},{31,1,2,4,8,16,31}};
static const char punct_ch[] = ".:-/%()=<>,+*!?'_";   /* v0.47: _ */
static const BYTE font_punct[17][7] = {
 {0,0,0,0,0,12,12},{0,12,12,0,12,12,0},{0,0,0,31,0,0,0},{0,1,2,4,8,16,0},{24,25,2,4,8,19,3},
 {2,4,8,8,8,4,2},{8,4,2,2,2,4,8},{0,0,31,0,31,0,0},{2,4,8,16,8,4,2},{8,4,2,1,2,4,8},{0,0,0,0,12,4,8},{0,4,4,31,4,4,0},
 {0,4,21,14,21,4,0},{4,4,4,4,4,0,4},{14,17,1,2,4,0,4},{4,4,8,0,0,0,0},{0,0,0,0,0,0,31}};

static int g_s = 2;   /* current overlay scale */
static const BYTE *glyph(char c)
{
    int i;
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c >= '0' && c <= '9') return font_digits[c - '0'];
    if (c >= 'A' && c <= 'Z') return font_alpha[c - 'A'];
    for (i = 0; punct_ch[i]; i++) if (punct_ch[i] == c) return font_punct[i];
    return 0;
}

/* --- Drawing ----------------------------------------------------------- */
#include "embersight.h"
static ES_UI *g_esui;   /* v1.02: set while an EmberSight panel callback runs: rect/text go to EmberSight (UI coordinates) */
static int g_es_bot;    /* v1.12: lowest point drawn by rect/text in the current panel (EmberSight sizes the window by it) */
typedef struct { float x, y, z, rhw; DWORD col; } VTX;
#define MAXV 6000
static VTX g_v[MAXV]; static int g_nv;
static void *g_dev;

static void flush(void)
{
    if (g_nv) (o_DPUP ? o_DPUP : (PFN_DPUP)VT(g_dev)[D_DrawPrimitiveUP])(g_dev, 4 /*TRIANGLELIST*/, g_nv / 3, g_v, sizeof(VTX));
    g_nv = 0;
}
static void rect(float x, float y, float w, float h, DWORD c)
{
    VTX *v;
    if (g_esui) { if ((int)(y + h) > g_es_bot) g_es_bot = (int)(y + h); g_esui->rect(g_esui, (int)x, (int)y, (int)w, (int)h, c); return; }
    x -= 0.5f; y -= 0.5f;
    if (g_nv + 6 > MAXV) flush();
    v = &g_v[g_nv]; g_nv += 6;
    v[0].x = x;     v[0].y = y;     v[1].x = x + w; v[1].y = y;     v[2].x = x;     v[2].y = y + h;
    v[3].x = x + w; v[3].y = y;     v[4].x = x + w; v[4].y = y + h; v[5].x = x;     v[5].y = y + h;
    { int i; for (i = 0; i < 6; i++) { v[i].z = 0; v[i].rhw = 1; v[i].col = c; } }
}
static void seg(float ax, float ay, float bx, float by, float t, DWORD c)   /* line of thickness t (ends extended by t/2) */
{
    VTX *v; float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy, nx, ny; int i;
    if (l < 0.01f) return;
    __asm__("sqrtss %1, %0" : "=x"(l) : "x"(l));
    dx = dx / l * t * 0.5f; dy = dy / l * t * 0.5f; nx = -dy; ny = dx;
    ax -= dx; ay -= dy; bx += dx; by += dy;
    if (g_nv + 6 > MAXV) flush();
    v = &g_v[g_nv]; g_nv += 6;
    v[0].x = ax + nx; v[0].y = ay + ny; v[1].x = bx + nx; v[1].y = by + ny; v[2].x = ax - nx; v[2].y = ay - ny;
    v[3].x = bx + nx; v[3].y = by + ny; v[4].x = bx - nx; v[4].y = by - ny; v[5].x = ax - nx; v[5].y = ay - ny;
    for (i = 0; i < 6; i++) { v[i].z = 0; v[i].rhw = 1; v[i].col = c; }
}
static void text(int x, int y, const char *s, DWORD c)
{
    int s_ = g_s;
    if (g_esui) { if (y + 7 * s_ > g_es_bot) g_es_bot = y + 7 * s_; g_esui->text(g_esui, x, y, s, c); return; }
    for (; *s; s++, x += 6 * s_) {
        const BYTE *g = glyph(*s); int r;
        if (!g) continue;
        for (r = 0; r < 7; r++) {
            int b = 4;
            while (b >= 0) {
                if (g[r] & (1 << b)) { int st = b; while (b >= 0 && (g[r] & (1 << b))) b--;
                    rect((float)(x + (4 - st) * s_), (float)(y + r * s_), (float)((st - b) * s_), (float)s_, c); }
                else b--;
            }
        }
    }
}

/* --- FPS measurement + limiter ----------------------------------------- */
static LONGLONG g_freq, g_last, g_next; static int g_frames; static int g_fps10, g_ms10;
static void fps_tick(void)
{
    LONGLONG now; double dt;
    QueryPerformanceCounter(&now);
    if (!g_last) { QueryPerformanceFrequency(&g_freq); g_last = now; return; }
    {   /* v0.48: frame time for the frame time graph */
        static LONGLONG lf; if (lf) { g_ftg[g_ftg_i] = (float)((double)(now - lf) * 1000.0 / (double)g_freq); g_ftg_i = (g_ftg_i + 1) % FTG_N; } lf = now; }
    g_frames++;
    dt = (double)(now - g_last) / (double)g_freq;
    if (dt >= 0.5) {
        g_fps10 = (int)(g_frames / dt * 10.0 + 0.5);
        g_ms10  = (int)(dt * 10000.0 / g_frames + 0.5);
        g_frames = 0; g_last = now;
    }
}
static void fps_limit(void)
{
    LONGLONG now, iv; int fps = fps_steps[cfg.step];
    if (!fps || !g_freq) { g_next = 0; return; }
    iv = (DWORD)(g_freq > 0xFFFFFFFFLL ? 0xFFFFFFFFLL : g_freq) / (DWORD)fps;   /* 32-bit division (no CRT) */
    QueryPerformanceCounter(&now);
    if (!g_next || now - g_next > iv) g_next = now;       /* too late -> resync */
    while (now < g_next) {
        if ((double)(g_next - now) / (double)g_freq > 0.002) Sleep(1);
        QueryPerformanceCounter(&now);
    }
    g_next += iv;
}

/* --- Overlay ----------------------------------------------------------- */
static const DWORD rs_ids[] = { 7, 8, 14, 15, 19, 20, 22, 27, 28, 29, 52, 136, 137, 168, 171, 151 };
#define NRS (sizeof(rs_ids) / sizeof(rs_ids[0]))
static const DWORD rs_val[NRS] = { 0, 3, 0, 0, 5, 6, 1, 1, 0, 0, 0, 1, 0, 0xF, 1, 0 };
static const DWORD ts_ids[] = { 1, 2, 4, 5 };   /* Stage0: COLOROP, COLORARG1, ALPHAOP, ALPHAARG1 */
static const DWORD ts_val[] = { 2, 0, 2, 0 };   /* SELECTARG1, DIFFUSE */

static int g_drag, g_save;   /* g_drag: 0 = nothing, 1 = FPS slider, 2 = FOV slider */

static void save_ini_int(const char *sec, const char *key, int val)
{ char v[16]; wsprintfA(v, "%d", val); WritePrivateProfileStringA(sec, key, v, g_ini); }

static int g_block;   /* mouse over the graphics menu -> main panel gets no input */
/* draw + operate a slider. Returns the new step. */
static int slider(int id, int tx, int ty, int tw, int n, int cur, int s)
{
    int i, kx;
    rect((float)tx, (float)ty, (float)tw, (float)(2 * s), 0xFF808080);
    for (i = 0; i < n; i++) rect((float)(tx + tw * i / (n - 1) - s / 2), (float)(ty - 2 * s), (float)(s ? s : 1), (float)(6 * s), 0xFFA0A0A0);
    if (g_mousemode) {
        if (g_btn && !g_drag && !g_block && g_cx >= tx - 6 * s && g_cx <= tx + tw + 6 * s && g_cy >= ty - 8 * s && g_cy <= ty + 10 * s) g_drag = id;
        if (g_drag == id) {
            int st = ((g_cx - tx) * (n - 1) + tw / 2) / tw;
            if (st < 0) st = 0; if (st > n - 1) st = n - 1;
            if (st != cur) { cur = st; g_save |= id; }
        }
    }
    kx = tx + tw * cur / (n - 1);
    rect((float)(kx - 3 * s), (float)(ty - 4 * s), (float)(6 * s), (float)(10 * s), g_drag == id ? 0xFFFFD060 : 0xFFE0A040);
    return cur;
}

/* ======================================================================= */
/* Graphics submenu: game settings in HKCU\Software\Primal\Dragon */
/* ints/floats as REG_SZ, bools as REG_DWORD (as the game reads them). */
/* Many values are applied live (gset_live, v0.76), the rest only at startup. */
/* ======================================================================= */
static char g_valmsg[96];   /* note from the hardware check */
typedef struct { const char *label, *sub, *name; char type; signed char def, max, n; const char *opt[8]; } GSET;
static const GSET gset[] = {
 { "QUALITAETS-PRESET",  "Options\\Video",     "Quality",              'i', 1, 2, 3, {"0","1","2"} },
 { "EIGENE QUALITAET",   "Options\\Video",     "CustomQuality",        'b', 0, 1, 2, {"0","1"} },
 { "GEOMETRIE",          "Options\\Video",     "GeometryQuality",      'i', 1, 2, 3, {"0","1","2"} },
 { "EFFEKTE",            "Options\\Video",     "EffectsQuality",       'i', 1, 2, 3, {"0","1","2"} },
 { "WOLKEN",             "Options\\Video",     "CloudsQuality",        'i', 2, 2, 3, {"0","1","2"} },
 { "STATISCHE SCHATTEN", "Options\\Video",     "StaticShadowsQuality", 'i', 0, 2, 3, {"0","1","2"} },
 { "HIMMEL",             "Options\\Video",     "Sky",                  'b', 1, 1, 2, {"0","1"} },
 { "LOD AUS",            "Graphics\\Models",   "DisableLOD",           'b', 0, 1, 2, {"0","1"} },
 { "BUMPMAPPING",        "Graphics\\Models",   "BumpMapping",          'b', 0, 1, 2, {"0","1"} },
 { "BUMP-DISTANZ",       "Graphics\\Models",   "BumpDistance",         'f', 1, 4, 5, {"20","40","80","120","200"} },
 { "SCHATTENAUFLOESUNG", "Graphics\\Shadows",  "TextureSize",          'i', 0, 4, 6, {"128","256","512","1024","2048","4096"} },   /* v0.90: + 4096; v0.91: 8192 removed (32-bit address space, crash at 0x58E7CA) */
 { "SCHATTEN-FILTER",    "Graphics\\Shadows",  "FilterType",           'i', 2, 2, 3, {"0","1","2"} },
 { "SCHATTEN-DISTANZ",   "Graphics\\Shadows",  "FastShadowDistance",   'f', 0, 3, 7, {"30","60","100","200","300","500","1000"} },   /* v0.90: + 300, 500, 1000 */
 { "STENCIL-SCHATTEN",   "Graphics",           "StencilShadows",       'b', 0,-1, 2, {"0","1"} },
 { "SICHTWEITE",         "Graphics",           "FarPlane",             'f', 0, 2, 8, {"1000","1500","2000","3000","4500","6000","9000","12000"} },
 { "OBJEKT-SICHTWEITE",  "Graphics",           "ObjectsFarPlane",      'f', 0, 2, 8, {"900","1500","2000","3000","4500","6000","9000","12000"} },
 { "LOD-FAKTOR",         "Graphics\\Models",   "LODMultiplier",        'f', 1, 5, 6, {"0.5","1","1.5","2","3","4"} },   /* v0.78: next to the view distances */
 { "MODELLE IM NEBEL",   "Graphics\\Fog",      "ModelDistance",        'f', 0, 2, 4, {"100","200","300","500"} },
 { "MAX. LICHTER",       "Graphics\\Lighting", "MaxLights",            'i',-1, 3, 5, {"4","8","16","32","64"} },
 { "KANTENGLAETTUNG",    "Graphics",           "MultiSampling",        'i', 0, 2, 4, {"0","2","4","8"} },
 { "Z-BUFFER BIT",       "Graphics",           "ZBufferDepth",         'i', 0, 1, 3, {"16","24","32"} },
 { "TEXTURKOMPRESSION",  "Graphics",           "CompressedTextures",   'b', 1, 0, 2, {"0","1"} },
 { "VSYNC",              "Graphics",           "VSync",                'b', 0,-1, 2, {"0","1"} },
 { "TRIPLE BUFFER",      "Graphics",           "TripleBuffer",         'b', 0,-1, 2, {"0","1"} },
 { "GAMEPAD-SUCHE AUS",  "Input",              "SkipEnumeration",      'b', 0,-1, 2, {"0","1"} },
};
#define NGSET ((int)(sizeof(gset) / sizeof(gset[0])))
static const char *const gtip[] = {
 "QUALITAETSSTUFE DES SPIEL-OPTIONSMENUES (0 NIEDRIG, 1 MITTEL, 2 HOCH). GILT FUER GEOMETRIE, EFFEKTE, WOLKEN UND STAT. SCHATTEN, SOLANGE EIGENE QUALITAET AUS IST.",
 "AN = GEOMETRIE, EFFEKTE, WOLKEN UND STATISCHE SCHATTEN EINZELN EINSTELLEN. AUS = DAS PRESET BESTIMMT DIESE WERTE.",
 "DETAILSTUFE VON MODELLEN UND LANDSCHAFT. 2 = VEREINFACHTE MODELLE ERST IN DOPPELTER ENTFERNUNG. WIRKT ZUSAETZLICH ZUM LOD-FAKTOR, ALSO AUCH AUF DIE SICHTWEITE DER OBJEKTE.",
 "MENGE UND QUALITAET VON PARTIKELN (FEUER, RAUCH, ZAUBER). HOCH KANN IN GROSSEN KAEMPFEN FPS KOSTEN.",
 "QUALITAET DER WOLKENSCHICHT AM HIMMEL.",
 "SCHATTEN VON GEBAEUDEN, BAEUMEN UND FELSEN AUF DEM BODEN. 2 = OHNE ENTFERNUNGSGRENZE.",
 "HIMMEL MIT SONNE UND ATMOSPHAERE ZEICHNEN. AUS = EINFACHER HINTERGRUND.",
 "LOD = VEREINFACHTE MODELLE IN DER FERNE. AN = IMMER DAS VOLLE MODELL (SCHOENER, MEHR LAST).",
 "RELIEF-EFFEKT AUF OBERFLAECHEN (SCHUPPEN, MAUERWERK) DURCH LICHT UND SCHATTEN.",
 "BIS ZU DIESER ENTFERNUNG WIRD BUMPMAPPING GEZEICHNET.",
 "AUFLOESUNG DER FIGUREN-SCHATTEN IN PIXEL. HOEHER = SCHAERFERE SCHATTEN. 4096 BRAUCHT CA. 90-180 MB SPEICHER UND WIRKT NACH NEUSTART. MEHR GEHT NICHT: DAS 32-BIT-SPIEL HAT DANN KEINEN SPEICHER MEHR.",
 "WEICHZEICHNEN DER SCHATTENKANTEN (0 AUS, 2 AM WEICHSTEN).",
 "BIS ZU DIESER ENTFERNUNG WERDEN FIGUREN-SCHATTEN GENAU BERECHNET (IN STUFEN VOLLE, HALBE, VIERTEL AUFLOESUNG), DAHINTER VEREINFACHT. HOEHER = SCHARFE SCHATTEN WEITER WEG, KOSTET FPS.",
 "ANDERE, EXAKTE SCHATTENTECHNIK. KANN IN DIESEM SPIEL FEHLER UND FPS-EINBRUECHE VERURSACHEN - STANDARD AUS.",
 "MAXIMALE ZEICHENENTFERNUNG DER LANDSCHAFT. DER NEBEL ENDET HIER. OBJEKTE WERDEN NIE WEITER GEZEICHNET ALS DIESE SICHTWEITE.",
 "OBERGRENZE FUER OBJEKTE (BAEUME, GEBAEUDE, EINHEITEN). JEDES MODELL HAT ZUSAETZLICH EINE EIGENE MAXIMALDISTANZ, DIE MIT DEM LOD-FAKTOR WAECHST - ES GILT DER KLEINERE WERT. FUER MEHR OBJEKTE IN DER FERNE AUCH DEN LOD-FAKTOR ERHOEHEN.",
 "VERVIELFACHT DIE ENTFERNUNGEN DER DETAILSTUFEN JEDES MODELLS UND DAMIT AUCH, WIE WEIT MODELLE UEBERHAUPT GEZEICHNET WERDEN (HOECHSTENS BIS ZUR OBJEKT-SICHTWEITE). HOEHER = MEHR OBJEKTE IN DER FERNE UND MEHR DETAILS, ABER MEHR LAST.",
 "BIS ZU DIESER ENTFERNUNG WERDEN MODELLE IM NEBEL NOCH GEZEICHNET.",
 "WIE VIELE LICHTQUELLEN EIN OBJEKT GLEICHZEITIG BELEUCHTEN. STD = WERT DES SPIELS.",
 "MSAA. GLAETTET TREPPENARTIGE KANTEN. 4X EMPFOHLEN. NEBENWIRKUNG: VORSCHAUBILD IM SPEICHERMENUE BLEIBT SCHWARZ.",
 "GENAUIGKEIT DER TIEFENBERECHNUNG. 24 VERHINDERT FLIMMERN ENTFERNTER FLAECHEN. 32 KOENNEN DIE MEISTEN KARTEN NICHT (WIRD AUTOMATISCH HERABGESTUFT).",
 "AN = KOMPRIMIERTE TEXTUREN (WENIGER SPEICHER, LEICHT UNSCHAERFER). AUS = VOLLE QUALITAET.",
 "BILD MIT DER MONITORFREQUENZ SYNCHRONISIEREN, VERHINDERT BILDRISSE. DAS FPS-LIMIT IN DIESEM MENUE IST MEIST DIE BESSERE WAHL.",
 "DRITTER BILDPUFFER, GLAETTET VSYNC BEI SCHWANKENDEN FPS. NUR MIT VSYNC SINNVOLL.",
 "AN = SPIEL SUCHT NICHT BEI JEDEM MENUE-WECHSEL NACH GAMEPADS (DAUERT CA. 4 S). TASTATUR+MAUS GEHEN WEITER, GAMEPADS NICHT. WIRKT SOFORT.",
};
typedef char gtip_count_check[(sizeof(gtip) / sizeof(gtip[0]) == NGSET) ? 1 : -1];
static const char *const glabel_en[] = {   /* v37: English labels (same order as gset) */
 "QUALITY PRESET", "CUSTOM QUALITY", "GEOMETRY", "EFFECTS", "CLOUDS", "STATIC SHADOWS", "SKY", "DISABLE LOD",
 "BUMP MAPPING", "BUMP DISTANCE", "SHADOW RESOLUTION", "SHADOW FILTER", "SHADOW DISTANCE", "STENCIL SHADOWS", "VIEW DISTANCE",
 "OBJECT DISTANCE", "LOD FACTOR", "MODELS IN FOG", "MAX. LIGHTS", "ANTI-ALIASING", "Z-BUFFER BITS", "TEXTURE COMPRESS.", "VSYNC",
 "TRIPLE BUFFER", "SKIP GAMEPAD SCAN",
};
static const char *const gtip_en[] = {
 "QUALITY LEVEL OF THE GAME'S OPTIONS MENU (0 LOW, 1 MEDIUM, 2 HIGH). APPLIES TO GEOMETRY, EFFECTS, CLOUDS AND STATIC SHADOWS WHILE CUSTOM QUALITY IS OFF.",
 "ON = SET GEOMETRY, EFFECTS, CLOUDS AND STATIC SHADOWS INDIVIDUALLY. OFF = THE PRESET DECIDES THESE VALUES.",
 "DETAIL LEVEL OF MODELS AND TERRAIN. 2 = SIMPLIFIED MODELS ONLY AT TWICE THE DISTANCE. WORKS ON TOP OF THE LOD FACTOR, SO IT ALSO AFFECTS HOW FAR OBJECTS ARE DRAWN.",
 "AMOUNT AND QUALITY OF PARTICLES (FIRE, SMOKE, SPELLS). HIGH CAN COST FPS IN LARGE BATTLES.",
 "QUALITY OF THE CLOUD LAYER IN THE SKY.",
 "SHADOWS OF BUILDINGS, TREES AND ROCKS ON THE GROUND. 2 = NO DISTANCE LIMIT.",
 "DRAW THE SKY WITH SUN AND ATMOSPHERE. OFF = PLAIN BACKGROUND.",
 "LOD = SIMPLIFIED MODELS IN THE DISTANCE. ON = ALWAYS THE FULL MODEL (NICER, MORE LOAD).",
 "RELIEF EFFECT ON SURFACES (SCALES, MASONRY) THROUGH LIGHT AND SHADOW.",
 "BUMP MAPPING IS DRAWN UP TO THIS DISTANCE.",
 "RESOLUTION OF CHARACTER SHADOWS IN PIXELS. HIGHER = SHARPER SHADOWS. 4096 NEEDS ABOUT 90-180 MB OF MEMORY AND TAKES EFFECT AFTER A RESTART. MORE IS NOT POSSIBLE: THE 32-BIT GAME RUNS OUT OF MEMORY.",
 "SOFTENS SHADOW EDGES (0 OFF, 2 SOFTEST).",
 "UP TO THIS DISTANCE CHARACTER SHADOWS ARE CALCULATED EXACTLY (IN STEPS FULL, HALF, QUARTER RESOLUTION), BEYOND IT SIMPLIFIED. HIGHER = SHARP SHADOWS FURTHER AWAY, COSTS FPS.",
 "DIFFERENT, EXACT SHADOW TECHNIQUE. CAN CAUSE GLITCHES AND FPS DROPS IN THIS GAME - DEFAULT OFF.",
 "MAXIMUM DRAW DISTANCE OF THE TERRAIN. THE FOG ENDS HERE. OBJECTS ARE NEVER DRAWN FURTHER THAN THIS VIEW DISTANCE.",
 "UPPER LIMIT FOR OBJECTS (TREES, BUILDINGS, UNITS). EVERY MODEL ALSO HAS ITS OWN MAXIMUM DISTANCE THAT GROWS WITH THE LOD FACTOR - THE SMALLER VALUE APPLIES. FOR MORE OBJECTS IN THE DISTANCE ALSO RAISE THE LOD FACTOR.",
 "MULTIPLIES THE DISTANCES OF EVERY MODEL'S DETAIL LEVELS AND SO ALSO HOW FAR MODELS ARE DRAWN AT ALL (AT MOST UP TO THE OBJECT DISTANCE). HIGHER = MORE OBJECTS IN THE DISTANCE AND MORE DETAIL, BUT MORE LOAD.",
 "UP TO THIS DISTANCE MODELS ARE STILL DRAWN INSIDE FOG.",
 "HOW MANY LIGHT SOURCES CAN LIGHT AN OBJECT AT ONCE. STD = GAME DEFAULT.",
 "MSAA. SMOOTHS JAGGED EDGES. 4X RECOMMENDED. SIDE EFFECT: PREVIEW IMAGE IN THE SAVE MENU STAYS BLACK.",
 "PRECISION OF DEPTH CALCULATION. 24 PREVENTS FLICKERING OF DISTANT SURFACES. MOST GPUS CANNOT DO 32 (LOWERED AUTOMATICALLY).",
 "ON = COMPRESSED TEXTURES (LESS MEMORY, SLIGHTLY BLURRIER). OFF = FULL QUALITY.",
 "SYNC THE IMAGE TO THE MONITOR REFRESH RATE, PREVENTS TEARING. THE FPS LIMIT IN THIS MENU IS USUALLY THE BETTER CHOICE.",
 "THIRD FRAME BUFFER, SMOOTHS VSYNC WITH FLUCTUATING FPS. ONLY USEFUL WITH VSYNC.",
 "ON = THE GAME DOES NOT SEARCH FOR GAMEPADS ON EVERY MENU CHANGE (TAKES ABOUT 4 S). KEYBOARD AND MOUSE KEEP WORKING, GAMEPADS DO NOT. TAKES EFFECT IMMEDIATELY.",
};
typedef char gen_count_check[(sizeof(glabel_en) / sizeof(glabel_en[0]) == NGSET && sizeof(gtip_en) / sizeof(gtip_en[0]) == NGSET) ? 1 : -1];
static const char *const gtip_max = "SETZT ALLE WERTE AUF DAS HOECHSTE, WAS SINNVOLL IST (STENCIL-SCHATTEN, VSYNC, TRIPLE BUFFER BLEIBEN UNVERAENDERT).";
static const char *const gtip_std = "SETZT ALLE WERTE AUF DIE STANDARDWERTE DES SPIELS ZURUECK.";
static const char *const gtip_max_en = "SETS ALL VALUES TO THE HIGHEST SENSIBLE SETTING (STENCIL SHADOWS, VSYNC AND TRIPLE BUFFER STAY UNCHANGED).";
static const char *const gtip_std_en = "RESETS ALL VALUES TO THE GAME'S DEFAULTS.";
static signed char g_gcur[NGSET], g_gchg[NGSET]; static int g_gmenu, g_gloaded;

static long fixnum(const char *s)   /* "1.5" -> 1500 (thousandths) */
{
    long v = 0, f = 0, d = 1000; int neg = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    if (*s == '.') { s++; while (*s >= '0' && *s <= '9' && d > 1) { d /= 10; f += (*s++ - '0') * d; } }
    v = v * 1000 + f; return neg ? -v : v;
}
static void gkey(char *path, const GSET *g) { scpy(path, "Software\\Primal\\Dragon\\"); scat(path, g->sub); }
static void gset_load(void)
{
    int i, j; char path[128], buf[32]; HANDLE k; DWORD type, sz, dw;
    for (i = 0; i < NGSET; i++) {
        const GSET *g = &gset[i]; g_gcur[i] = g->def; g_gchg[i] = 0;
        gkey(path, g);
        if (RegOpenKeyExA((HANDLE)0x80000001, path, 0, 0x20019 /*KEY_READ*/, &k) != 0) continue;
        sz = sizeof(buf) - 1;
        if (RegQueryValueExA(k, g->name, 0, &type, (BYTE *)buf, &sz) == 0) {
            long v;
            if (type == 4 /*DWORD*/) { memcpy(&dw, buf, 4); v = (long)dw * 1000; }
            else { buf[sz < sizeof(buf) ? sz : sizeof(buf) - 1] = 0; v = fixnum(buf); }
            for (j = 0; j < g->n; j++) if (fixnum(g->opt[j]) == v) { g_gcur[i] = (signed char)j; break; }
        }
        RegCloseKey(k);
    }
    g_gloaded = 1;
}
/* v0.76: apply a setting in the running game. The game's config getters read the registry live; after a
   resolution change (0x468850) the game itself calls these reload functions. Returns 1 if applied. */
static int code_ok(DWORD va, const BYTE *b, int n) { int i; for (i = 0; i < n; i++) if (((BYTE *)va)[i] != b[i]) return 0; return 1; }
static int gset_live(const GSET *g, int cur)
{
    static const BYTE f_lod[4] = { 0x56, 0x57, 0x8B, 0xF9 }, f_obj[4] = { 0x56, 0x8B, 0xF1, 0x8B };
    BYTE *app = *(BYTE **)0x65AF70, *mr, *wo; const char *n = g->name; float fv;
    if (!app) return 0;
    mr = *(BYTE **)(app + 0x48);   /* model renderer (settings reader 0x47FE60) */
    wo = *(BYTE **)(app + 0x44);   /* world/sky object */
    fv = (float)fixnum(g->opt[cur]) / 1000.0f;
    if (seq(n, "GeometryQuality") || seq(n, "LODMultiplier")) {          /* +0x1EC = LODMultiplier x geometry factor */
        if (!mr || !code_ok(0x4716E0, f_lod, 4)) return 0;
        ((void (__thiscall *)(void *))0x4716E0)(mr); return 1; }
    if (seq(n, "Sky") || seq(n, "StaticShadowsQuality")) {               /* sky +0x50, static shadows via 0x564550 */
        if (!wo || !code_ok(0x51ED80, f_obj, 4)) return 0;
        ((void (__thiscall *)(void *))0x51ED80)(wo); return 1; }
    if (seq(n, "EffectsQuality")) {
        BYTE *o = wo ? *(BYTE **)(wo + 0xC) : 0;
        if (!o || !code_ok(0x4513E0, f_obj, 4)) return 0;
        ((void (__thiscall *)(void *))0x4513E0)(o); return 1; }
    if (seq(n, "CloudsQuality")) {
        BYTE *o = wo ? *(BYTE **)(wo + 0x10) : 0;
        if (!o || !code_ok(0x58E250, f_obj, 4)) return 0;
        ((void (__thiscall *)(void *))0x58E250)(o); return 1; }
    if (!mr) return 0;                                                    /* fields written by 0x47FE60 */
    if (seq(n, "DisableLOD"))         { mr[0x1EA] = (BYTE)(cur != 0); return 1; }
    if (seq(n, "BumpDistance"))       { *(float *)(mr + 0x1AF4) = fv; return 1; }
    if (seq(n, "ModelDistance"))      { *(float *)(mr + 0x1F8) = fv; return 1; }
    if (seq(n, "FastShadowDistance")) { *(float *)(mr + 0x2D8) = fv; return 1; }
    if (seq(n, "FilterType"))         { *(int *)(mr + 0x2BC) = cur; return 1; }
    return 0;
}
static void gset_write(int i)
{
    const GSET *g = &gset[i]; char path[128]; HANDLE k; DWORD disp;
    if (g_gcur[i] < 0) return;
    gkey(path, g);
    if (RegCreateKeyExA((HANDLE)0x80000001, path, 0, 0, 0, 0x20006, 0, &k, &disp) != 0) return;
    if (g->type == 'b') { DWORD v = (DWORD)g_gcur[i]; RegSetValueExA(k, g->name, 0, 4, &v, 4); }
    else { const char *v = g->opt[(int)g_gcur[i]]; RegSetValueExA(k, g->name, 0, 1, v, slen(v) + 1); }
    RegCloseKey(k);
    g_land_reread = 1;
    /* v0.74: view distances take effect immediately with FullTerrain (land_update), no restart mark */
    g_gchg[i] = !(g_land_ok && g_land_on && g->type == 'f' && (seq(g->name, "FarPlane") || seq(g->name, "ObjectsFarPlane")));
    if (g_gchg[i] && gset_live(g, g_gcur[i])) g_gchg[i] = 0;   /* v0.76 */
}
static void gset_all(int to_max)
{
    int i;
    for (i = 0; i < NGSET; i++) {
        int t = to_max ? gset[i].max : gset[i].def;
        if (t < 0 || t == g_gcur[i]) continue;
        g_gcur[i] = (signed char)t; gset_write(i);
    }
}
static int g_click;   /* click edge in this frame */
static int hit(int x, int y, int w, int h) { return g_mousemode && !g_block && g_cx >= x && g_cx < x + w && g_cy >= y && g_cy < y + h; }
/* v1.01: a row button whose text has an on/off state ("LABEL: AN", "LABEL: OFF (!)") is drawn
   as the trainer's switch: label left, green/grey switch right; clicking the row toggles. */
static int onoff_split(const char *t, char *lab, int *on)
{
    static const char *const w[4] = { "AN", "ON", "AUS", "OFF" };
    int i, k, n = slen(t);
    for (i = n - 3; i >= 1; i--) {
        if (t[i] != ':' || t[i + 1] != ' ') continue;
        for (k = 0; k < 4; k++) {
            int m = slen(w[k]), j;
            for (j = 0; j < m && t[i + 2 + j] == w[k][j]; j++);
            if (j == m && (t[i + 2 + m] == 0 || t[i + 2 + m] == ' ')) {
                if (i > 60) return 0;
                memcpy(lab, t, i); lab[i] = 0; scat(lab, t + i + 2 + m);
                *on = k < 2; return 1;
            }
        }
    }
    return 0;
}
static int button(int x, int y, int w, int h, const char *t, int s)
{
    int over = hit(x, y, w, h), max = w / (6 * s), on; char b[64], lab[80];
    if (w > 30 * 6 * s && onoff_split(t, lab, &on)) {
        int sw = 22 * s, sh = 9 * s, sx = x + w - sw, sy = y + (h - sh) / 2, lm = (w - sw - 3 * s) / (6 * s);
        if (lm > 0 && lm < 79 && slen(lab) > lm) lab[lm] = 0;
        if (over) rect((float)x, (float)y, (float)w, (float)h, 0x30FFFFFF);
        text(x, y + (h - 7 * s) / 2, lab, over ? 0xFFFFFFFF : 0xFFD0D0D0);
        rect((float)sx, (float)sy, (float)sw, (float)sh, on ? 0xFF2E8B3A : 0xFF505050);
        rect((float)(on ? sx + sw - sh + s : sx + s), (float)(sy + s), (float)(sh - 2 * s), (float)(sh - 2 * s), 0xFFF0F0F0);
        return over && g_click;
    }
    if (max > 0 && max < 64 && slen(t) > max) { memcpy(b, t, max); b[max] = 0; t = b; }   /* v0.73: never wider than the button */
    rect((float)x, (float)y, (float)w, (float)h, over ? 0xE0806030 : 0xC0403020);
    text(x + (w - slen(t) * 6 * s) / 2, y + (h - 7 * s) / 2, t, 0xFFFFE0A0);
    return over && g_click;
}

/* text with word wrap; returns the number of lines (draw=0: count only) */
static int text_wrap(int x, int y, int maxc, int lh, const char *t, DWORD c, int draw)
{
    char l[96]; int lines = 0;
    if (maxc > 95) maxc = 95;
    while (*t) {
        int n = 0, cut = -1;
        while (t[n] && n < maxc) { if (t[n] == ' ') cut = n; n++; }
        if (t[n] && cut > 0) n = cut;
        memcpy(l, t, n); l[n] = 0;
        if (draw) text(x, y + lines * lh, l, c);
        lines++; t += n; while (*t == ' ') t++;
    }
    return lines;
}

/* v1.02: game graphics settings as their own EmberSight panel (gfx_game_panel); EmberSight draws frame and title */
static void gfx_menu(int s)
{
    ES_UI *u = g_esui;
    int pad = 4 * s, lh = 12 * s, lw = 19 * 6 * s, sw = 26 * 6 * s, w = u->w + 2 * pad, i, any = 0;
    int x0 = u->x - pad, y;
    char l[48]; const char *tip = 0;
    if (!g_gloaded) gset_load();
    y = u->top; if (g_bbh < 800) lh = 11 * s;   /* v1.28: two more rows */
    for (i = 0; i < 2; i++) {   /* v1.28: own settings of this mod, immediate (anisotropic filter moved here from tab VIEW) */
        int cx = x0 + 2 * pad + lw + 3 * s, tw = sw - 9 * 6 * s, id = (NGSET + 1 + i) << 8, na = 4, st, cur = i ? g_af : g_tq, ok = i ? g_af_max > 0 : g_tq_ok;
        if (i) { na = 1; while (na < 5 && (1 << na) <= g_af_max) na++; if (cur > na - 1) cur = na - 1; }
        if (hit(x0, y, w, lh)) {
            rect((float)x0, (float)y, (float)w, (float)lh, 0x40FFFFFF);
            tip = i ? TR("SCHAERFERE TEXTUREN AUF SCHRAEG GESEHENEN FLAECHEN. BEIM BODEN SIEHT MAN DAS ERST ZUSAMMEN MIT BODENTEXTUREN 2 ODER 3, WEIL DAS SPIEL DEN BODEN SONST NUR GROB ZEICHNET. 16X = BESTE QUALITAET. WIRKT SOFORT.",
                         "SHARPER TEXTURES ON SURFACES SEEN AT AN ANGLE. ON THE GROUND THIS ONLY SHOWS TOGETHER WITH GROUND TEXTURES 2 OR 3, BECAUSE THE GAME DRAWS THE GROUND COARSELY OTHERWISE. 16X = BEST QUALITY. TAKES EFFECT IMMEDIATELY.")
                    : TR("ZEIGT DIE FEINEN BODENTEXTUREN IN GROESSEREM UMKREIS UM DEN DRACHEN. DAS SPIEL NIMMT SCHON KURZ VOR DIR GROBE. 3 = AM SCHAERFSTEN, BRAUCHT MEHR SPEICHER UND ETWAS LEISTUNG. WIRKT SOFORT.",
                         "SHOWS THE FINE GROUND TEXTURES IN A WIDER AREA AROUND THE DRAGON. THE GAME SWITCHES TO COARSE ONES CLOSE TO YOU. 3 = SHARPEST, NEEDS MORE MEMORY AND SOME PERFORMANCE. TAKES EFFECT IMMEDIATELY.");
        }
        text(x0 + pad, y + 2 * s, i ? TR("ANISOTROPIE", "ANISOTROPIC FILTER") : TR("BODENTEXTUREN", "GROUND TEXTURES"), 0xFFA0E0FF);
        if (!ok || na < 2) text(cx, y + 2 * s, TR("NICHT MOEGLICH", "NOT AVAILABLE"), 0xFF909090);
        else {
            st = slider(id, cx, y + 5 * s, tw, na, cur, s);
            if (st != cur) { cur = st; if (i) { g_af = st; g_af_dirty = 1; save_ini_int("Graphics", "Anisotropy", g_af ? 1 << g_af : 0); } else { g_tq = st; save_ini_int("Graphics", "TerrainDetail", g_tq); } }
            if (!cur) scpy(l, i ? TR("AUS", "OFF") : TR("SPIEL", "GAME")); else wsprintfA(l, i ? "%dX" : "%d", i ? 1 << cur : cur);
            text(cx + tw + 5 * s, y + 2 * s, l, 0xFFFFFFFF);
        }
        y += lh;
    }
    rect((float)(x0 + pad), (float)(y + s), (float)(w - 2 * pad), (float)s, 0x60FFFFFF); y += 3 * s;
    for (i = 0; i < NGSET; i++) {
        const GSET *g = &gset[i]; int cx = x0 + 2 * pad + lw, cy = y + 1 * s, st;
        if (hit(x0, y, w, lh)) { tip = TR(gtip[i], gtip_en[i]); rect((float)x0, (float)y, (float)w, (float)lh, 0x40FFFFFF); }
        text(x0 + pad, y + 2 * s, TR(g->label, glabel_en[i]), g_gchg[i] ? 0xFFFFD060 : 0xFFE0E0E0);
        if (g_gchg[i]) { text(x0 + pad + lw - 6 * s, y + 2 * s, "*", 0xFFFFD060); any = 1; }
        if (g->type == 'b') {                                         /* switch */
            int on = g_gcur[i] == 1, bw = 7 * 6 * s;
            rect((float)cx, (float)cy, (float)bw, (float)(9 * s), on ? 0xFF2E8B3A : 0xFF505050);
            text(cx + s * 3, cy + s, on ? TR("AN", "ON") : TR("AUS", "OFF"), 0xFFFFFFFF);
            if (hit(cx, cy, bw, 9 * s) && g_click) { g_gcur[i] = on ? 0 : 1; gset_write(i); }
        } else {                                                      /* step slider */
            int tw = sw - 9 * 6 * s, tx = cx + 3 * s;
            st = slider((i + 1) << 8, tx, cy + 4 * s, tw, g->n, g_gcur[i] < 0 ? 0 : g_gcur[i], s);
            if (g_gcur[i] < 0 && g_drag != ((i + 1) << 8)) st = -1;
            if (st != g_gcur[i] && st >= 0) { g_gcur[i] = (signed char)st; gset_write(i); }
            wsprintfA(l, "%s", g_gcur[i] < 0 ? "STD" : g->opt[(int)g_gcur[i]]);
            text(tx + tw + 5 * s, y + 2 * s, l, 0xFFFFFFFF);
        }
        y += lh;
    }
    y += pad;
    if (hit(x0 + pad, y, 15 * 6 * s, lh)) tip = TR(gtip_max, gtip_max_en);
    if (hit(x0 + pad + 16 * 6 * s, y, 10 * 6 * s, lh)) tip = TR(gtip_std, gtip_std_en);
    if (button(x0 + pad, y, 15 * 6 * s, lh, TR("ALLES MAXIMUM", "ALL MAXIMUM"), s)) gset_all(1);
    if (button(x0 + pad + 16 * 6 * s, y, 10 * 6 * s, lh, TR("STANDARD", "DEFAULTS"), s)) gset_all(0);
    if (button(x0 + w - pad - 13 * 6 * s, y, 13 * 6 * s, lh, TR("SCHLIESSEN", "CLOSE"), s)) g_gmenu = 0;
    y += lh + pad;
    text(x0 + pad, y, any ? TR("* = WIRKT ERST NACH NEUSTART DES SPIELS", "* = TAKES EFFECT AFTER A GAME RESTART") : TR("AENDERUNGEN OHNE * WIRKEN SOFORT", "CHANGES WITHOUT * APPLY IMMEDIATELY"), any ? 0xFFFFD060 : 0xFF909090);
    if (g_valmsg[0]) text(x0 + pad, y + lh, g_valmsg, 0xFFFF7060);
    u->y = y + (g_valmsg[0] ? 2 * lh : lh);
    if (tip) u->tooltip(u, tip);
}
/* ======================================================================= */
/* Hardware check of the game settings (before its device init) */
/* ZBufferDepth 32 -> the game only accepts D32 (0x4B3BB1) -> aborts without */
/* CreateDevice. Same for unsupported MultiSampling levels. */
/* ======================================================================= */
static int reg_get_int(const char *name, int def)
{
    HANDLE k; char buf[32]; DWORD type, sz = sizeof(buf) - 1, dw; int v = def;
    if (RegOpenKeyExA((HANDLE)0x80000001, "Software\\Primal\\Dragon\\Graphics", 0, 0x20019, &k) != 0) return def;
    if (RegQueryValueExA(k, name, 0, &type, (BYTE *)buf, &sz) == 0) {
        if (type == 4) { memcpy(&dw, buf, 4); v = (int)dw; }
        else { buf[sz < sizeof(buf) ? sz : sizeof(buf) - 1] = 0; v = (int)(fixnum(buf) / 1000); }
    }
    RegCloseKey(k); return v;
}
static void reg_set_int(const char *name, int v)
{
    HANDLE k; DWORD disp; char b[16];
    if (RegCreateKeyExA((HANDLE)0x80000001, "Software\\Primal\\Dragon\\Graphics", 0, 0, 0, 0x20006, 0, &k, &disp) != 0) return;
    wsprintfA(b, "%d", v); RegSetValueExA(k, name, 0, 1, b, slen(b) + 1); RegCloseKey(k);
}
typedef HRESULT (WINAPI *PFN_GADM)(void*, UINT, DWORD*);
typedef HRESULT (WINAPI *PFN_DXF)(void*, UINT, DWORD, DWORD, DWORD, DWORD, DWORD);
typedef HRESULT (WINAPI *PFN_CMS)(void*, UINT, DWORD, DWORD, BOOL, DWORD);
typedef HRESULT (WINAPI *PFN_CDSM)(void*, UINT, DWORD, DWORD, DWORD, DWORD);
static DWORD depth_ok(void *d3d, DWORD af, int bits)   /* returns a matching depth format or 0 */
{
    static const DWORD f32[] = { 71, 0 }, f24[] = { 75, 77, 79, 0 }, f16[] = { 80, 73, 0 };
    const DWORD *f = bits >= 32 ? f32 : bits >= 24 ? f24 : f16; int i;
    for (i = 0; f[i]; i++)
        if (((PFN_DXF)VT(d3d)[10])(d3d, 0, 1, af, 2 /*USAGE_DEPTHSTENCIL*/, 1 /*SURFACE*/, f[i]) == 0 &&
            ((PFN_CDSM)VT(d3d)[12])(d3d, 0, 1, af, af, f[i]) == 0) return f[i];
    return 0;
}
static void validate_settings(void *d3d)
{
    DWORD mode[4], af, df = 0; int z, z0, ms, ms0; char b[128];
    if (((PFN_GADM)VT(d3d)[8])(d3d, 0, mode) < 0) return;          /* GetAdapterDisplayMode */
    af = mode[3];
    z = z0 = reg_get_int("ZBufferDepth", 16);
    while (!(df = depth_ok(d3d, af, z)) && z > 16) z = z >= 32 ? 24 : 16;
    if (z != z0) { reg_set_int("ZBufferDepth", z); wsprintfA(b, "Z-Buffer %d Bit nicht unterstuetzt -> %d Bit", z0, z); logw(b); wsprintfA(g_valmsg, TR("Z-BUFFER %d NICHT MOEGLICH -> %d", "Z-BUFFER %d NOT SUPPORTED -> %d"), z0, z); }
    ms = ms0 = reg_get_int("MultiSampling", 0);
    while (ms > 0) {
        if (((PFN_CMS)VT(d3d)[11])(d3d, 0, 1, af, 1, ms) == 0 && (!df || ((PFN_CMS)VT(d3d)[11])(d3d, 0, 1, df, 1, ms) == 0)) break;
        ms = ms > 4 ? 4 : ms > 2 ? 2 : 0;
    }
    if (ms != ms0) { reg_set_int("MultiSampling", ms); wsprintfA(b, "Kantenglaettung %dx nicht unterstuetzt -> %dx", ms0, ms); logw(b);
                     if (!g_valmsg[0]) wsprintfA(g_valmsg, TR("MSAA %dX NICHT MOEGLICH -> %dX", "MSAA %dX NOT SUPPORTED -> %dX"), ms0, ms); }
    wsprintfA(b, "Pruefung: Anzeigeformat %u, Z-Buffer %d (Format %u), MSAA %d", af, z, df, ms); logw(b);
    {   /* v0.91: shadow TextureSize 8192 fills the 32-bit address space (render targets + LOD chain) -> the cloud
           CreateVertexBuffer at 0x58E7BD fails and the game crashes at 0x58E7CA. Limit to 4096. */
        HANDLE k; char buf[32]; DWORD type, sz = sizeof(buf) - 1, dw; int v = 0;
        if (RegOpenKeyExA((HANDLE)0x80000001, "Software\\Primal\\Dragon\\Graphics\\Shadows", 0, 0x2001F, &k) == 0) {
            if (RegQueryValueExA(k, "TextureSize", 0, &type, (BYTE *)buf, &sz) == 0) {
                if (type == 4) { memcpy(&dw, buf, 4); v = (int)dw; } else { buf[sz < sizeof(buf) ? sz : sizeof(buf) - 1] = 0; v = (int)(fixnum(buf) / 1000); }
                if (v > 4096) { RegSetValueExA(k, "TextureSize", 0, 1, "4096", 5);
                    wsprintfA(b, "Schatten-Aufloesung %d zu gross (32-Bit-Speicher) -> 4096", v); logw(b);
                    if (!g_valmsg[0]) wsprintfA(g_valmsg, TR("SCHATTEN %d ZU GROSS -> 4096", "SHADOWS %d TOO LARGE -> 4096"), v); }
            }
            RegCloseKey(k);
        }
    }
}

static char g_keyname[24]; static int g_keycap;   /* v0.46: 1 = waiting for a new menu key */
static void key_text(int vk, char *out, int n);   /* v1.11 */
static void tip_box(int x0, int y0, int w, int h, int s, const char *tip)   /* v37: help text below (or above) a panel */
{
    int pad = 4 * s, maxc = (w - 2 * pad) / (6 * s), tl = 9 * s, n = text_wrap(0, 0, maxc, tl, tip, 0, 0);
    int th = n * tl + 2 * pad, ty = y0 + h + 2 * s;
    if (ty + th > g_bbh) ty = y0 - th - 2 * s; if (ty < 0) ty = 0;
    rect((float)x0, (float)ty, (float)w, (float)th, 0xE8101820);
    rect((float)x0, (float)ty, (float)(2 * s), (float)th, 0xFFE0A040);
    text_wrap(x0 + pad, ty + pad, maxc, tl, tip, 0xFFF0F0F0, 1);
}
static void dbg_set_auto(int on); static void vk_name(int vk, char *out, int n);
/* v0.94: Graphics\Shadows\LODs (number of shadow sizes, read by the game at start) */
static int shc_lods_get(void)
{
    HANDLE k; char buf[32]; DWORD type, sz = sizeof(buf) - 1, dw; int v = 3;
    if (RegOpenKeyExA((HANDLE)0x80000001, "Software\\Primal\\Dragon\\Graphics\\Shadows", 0, 0x20019, &k) != 0) return v;
    if (RegQueryValueExA(k, "LODs", 0, &type, (BYTE *)buf, &sz) == 0) {
        if (type == 4) { memcpy(&dw, buf, 4); v = (int)dw; } else { buf[sz < sizeof(buf) ? sz : sizeof(buf) - 1] = 0; v = (int)(fixnum(buf) / 1000); } }
    RegCloseKey(k); return v;
}
static void shc_lods_set(int v)
{
    HANDLE k; DWORD disp; char b[16];
    if (RegCreateKeyExA((HANDLE)0x80000001, "Software\\Primal\\Dragon\\Graphics\\Shadows", 0, 0, 0, 0x20006, 0, &k, &disp) != 0) return;
    wsprintfA(b, "%d", v); RegSetValueExA(k, "LODs", 0, 1, b, slen(b) + 1); RegCloseKey(k);
}
static int shc_lods_now(void) { const BYTE *app = *(const BYTE **)0x65AF70, *mr; return app && (mr = *(const BYTE **)(app + 0x48)) ? *(const int *)(mr + 0x2B0) : 0; }
static int shc_ts_now(void) { const BYTE *app = *(const BYTE **)0x65AF70, *mr; return app && (mr = *(const BYTE **)(app + 0x48)) ? *(const int *)(mr + 0x2B8) : 0; }
static void res_sel_wh(int i, int *w, int *h)   /* v0.70: resolution for a list slot (0 = desktop, NRES = custom from the INI) */
{ if (i >= NRES) { *w = g_res_cw; *h = g_res_ch; } else if (i <= 0) { *w = GetSystemMetrics(0); *h = GetSystemMetrics(1); } else { *w = res_list[i][0]; *h = res_list[i][1]; } }
typedef struct { BYTE k, de, lift; DWORD tint; const char *de_, *en; } PH_STY;
static const PH_STY ph_sty[] = {
    { 0, 0, 0, 0, "NORMAL", "NORMAL" }, { 255, 1, 0, 0, "SCHWARZWEISS", "BLACK + WHITE" }, { 255, 1, 0, 0x88765C, "SEPIA", "SEPIA" },
    { 110, 0, 0, 0, "KRAEFTIG", "VIVID" }, { 120, 1, 20, 0x84807A, "VERBLASST", "FADED" }, { 80, 1, 0, 0x707C8C, "KUEHL", "COOL" },
    { 50, 0, 0, 0x8C8068, "GOLDEN", "GOLDEN" } };
#define NPHSTY ((int)(sizeof(ph_sty) / sizeof(ph_sty[0])))
static const struct { float a; const char *name; } ph_fmt[] = { { 0, "" }, { 2.39f, "2.39:1 KINO" }, { 2.0f, "2:1" }, { 1.85f, "1.85:1" },
    { 4.0f / 3.0f, "4:3" }, { 1.0f, "1:1" }, { 0.8f, "4:5" }, { 0.5625f, "9:16" } };
#define NPHFMT ((int)(sizeof(ph_fmt) / sizeof(ph_fmt[0])))
static void ui(int s)
{
    /* v1.02: drawn as EmberSight panel (gfx_panel): frame, header (title, DBG, DE/EN, ZOOM), tabs, footer,
       tooltip and mouse come from embersight.dll; coordinates are EmberSight UI coordinates */
    ES_UI *u = g_esui;
    char l[80]; int pad = 4 * s, lh = 10 * s, w = u->w + 2 * pad, y, x0 = u->x - pad, ry, bw = w - 2 * pad, bh = lh + 2 * s;
    int fps = fps_steps[cfg.step], st, tx, tw;
    const char *tip = 0;
    int a100 = g_bbh ? g_bbw * 100 / g_bbh : 0;
    g_click = u->click && !g_drag;
#define ON_OFF(v) ((v) ? TR("AN", "ON") : TR("AUS", "OFF"))
#define ROWTIP(yy, hh, de, en) if (hit(x0, (yy), w, (hh))) tip = TR(de, en)

    tx = x0 + pad + 3 * s; tw = w - 2 * pad - 6 * s;
    g_block = 0;
    if (u->hbutton(u, "DBG", g_sub == 6)) g_sub = g_sub == 6 ? 0 : 6;
    y = u->top;

    {   /* v1.02: tabs of EmberSight; debug = DBG button in the header */
        static const struct { signed char id; const char *de, *en, *tde, *ten; } tb[10] = {
            { 0, "GRAFIK", "GENERAL", "FPS, FPS-LIMIT UND DIE GRAFIK-EINSTELLUNGEN DES SPIELS.", "FPS, FPS LIMIT AND THE GAME'S GRAPHICS SETTINGS." },
            { 7, "ANZEIGE", "DISPLAY", "AUFLOESUNG UND FENSTERMODUS. WIRKT NACH NEUSTART DES SPIELS.", "RESOLUTION AND WINDOW MODE. TAKES EFFECT AFTER A GAME RESTART." },
            { 1, "BILD", "VIEW", "SICHTFELD (FOV), NEBEL, GELAENDE-SICHTWEITE UND GELAENDE-NEUBERECHNUNG.", "FIELD OF VIEW, FOG, TERRAIN VIEW DISTANCE AND TERRAIN UPDATE." },
            { 2, "HUD", "HUD", "HUD-GROESSE, HUD-TASTE, INFOLEISTE, FRAMETIME-GRAPH UND STATISTIK.", "HUD SIZE, HUD KEY, INFO BAR, FRAME TIME GRAPH AND STATISTICS." },
            { 3, "KAMERA", "CAMERA", "FREIE KAMERA: AN/AUS, TASTE, HINWEIS UND POSITIONEN.", "FREE CAMERA: ON/OFF, KEY, HINT AND POSITIONS." },
            { 8, "FARBE", "COLOR", "HELLIGKEIT, KONTRAST, FARBWAERME UND VIGNETTE. WIRKT SOFORT, NUR IM SPIEL.", "BRIGHTNESS, CONTRAST, COLOR WARMTH AND VIGNETTE. IMMEDIATE, IN GAME ONLY." },
            { 9, "FOTO", "PHOTO", "SCREENSHOT-TASTE, FOTOMODUS UND INFOFELD MIT DEN EINSTELLUNGEN.", "SCREENSHOT KEY, PHOTO MODE AND THE SETTINGS LABEL." },
            { 10, "SCHATTEN", "SHADOWS", "HOECHSTE SCHATTEN-AUFLOESUNG JE TYP (DRACHE, KREATUREN, HOEHLEN, ZIVILISTEN, MENSCHEN).", "MAXIMUM SHADOW RESOLUTION PER TYPE (DRAGON, CREATURES, LAIRS, CIVILIANS, HUMANS)." },
            { 4, "KARTE", "MAP", "POSITION, GROESSE, KOORDINATEN, KONTUR UND KARTEN-KOPIE DER MINIMAP.", "MINIMAP POSITION, SIZE, COORDINATES, OUTLINE AND MAP COPY." },
            { 5, "TASTEN", "KEYS", "MAUS IM FENSTER HALTEN UND TASTE FUER DIESES MENUE.", "KEEP MOUSE IN WINDOW AND KEY FOR THIS MENU." } };
        const char *nm[10], *tp[10]; int t, cur = -1, c;
        for (t = 0; t < 10; t++) { nm[t] = TR(tb[t].de, tb[t].en); tp[t] = TR(tb[t].tde, tb[t].ten); if (tb[t].id == g_sub) cur = t; }
        u->y = y; c = u->tabs(u, nm, tp, 10, cur); y = u->y;
        if (c != cur && c >= 0 && c < 10) g_sub = tb[c].id;
        if (g_sub == 6) { text(x0 + pad, y, "DEBUG", 0xFFFFB060); y += lh + 2 * s; }
    }

    if (g_sub == 0) {   /* --- 0: general (v1.01 tab) --- */
    wsprintfA(l, "FPS %d.%d  (%d.%d MS)", g_fps10 / 10, g_fps10 % 10, g_ms10 / 10, g_ms10 % 10);
    text(x0 + pad, y, l, 0xFFFFFFFF); y += lh;
    wsprintfA(l, TR("AUFLOESUNG %dX%d (%d.%02d:1)", "RESOLUTION %dX%d (%d.%02d:1)"), g_bbw, g_bbh, a100 / 100, a100 % 100);
    text(x0 + pad, y, l, 0xFFC0C0C0); y += lh + 2 * s;

    ry = y;
    if (fps) wsprintfA(l, "FPS-LIMIT: %d", fps); else wsprintfA(l, "FPS-LIMIT: %s", TR("AUS", "OFF"));
    text(x0 + pad, y, l, 0xFFFFFFFF); y += lh;
    st = slider(1, tx, y + 3 * s, tw, NSTEPS, cfg.step, s); if (st != cfg.step) cfg.step = st;
    y += lh + 2 * s;
    ROWTIP(ry, y - ry, "BEGRENZT DIE BILDRATE. SPART STROM UND HAELT DIE BILDZEIT GLEICHMAESSIG. AUS = UNBEGRENZT.",
                       "LIMITS THE FRAME RATE. SAVES POWER AND KEEPS FRAME TIMES EVEN. OFF = UNLIMITED.");

    if (button(x0 + pad, y, bw, bh, g_gmenu ? TR("< GRAFIK SCHLIESSEN", "< CLOSE GRAPHICS") : TR("GRAFIK-EINSTELLUNGEN >", "GRAPHICS SETTINGS >"), s)) g_gmenu = !g_gmenu;
    ROWTIP(y, bh, "OEFFNET DIE GRAFIKOPTIONEN DES SPIELS (QUALITAET, SCHATTEN, SICHTWEITE, KANTENGLAETTUNG ...). DIE MEISTEN WIRKEN ERST NACH NEUSTART DES SPIELS.",
                  "OPENS THE GAME'S GRAPHICS OPTIONS (QUALITY, SHADOWS, VIEW DISTANCE, ANTI-ALIASING ...). MOST TAKE EFFECT AFTER A GAME RESTART.");
    y += lh + 4 * s;
    }
#define SUBHDR(id, de, en, tde, ten) y1 = y   /* v1.01: tabs above replace the fold-out headers */
#define SUBEND() (void)y1
    {
    int ix = x0 + pad, iw = bw, itx = tx, itw = tw, y1;

    /* --- 7: resolution and window (v0.70, takes effect after restart) --- */
    SUBHDR(7, "AUFLOESUNG UND FENSTER", "RESOLUTION AND WINDOW", "AUFLOESUNG UND FENSTERMODUS (VOLLBILD, FENSTER, RANDLOSES FENSTER). WIRKT NACH NEUSTART DES SPIELS.", "RESOLUTION AND WINDOW MODE (FULLSCREEN, WINDOW, BORDERLESS WINDOW). TAKES EFFECT AFTER A GAME RESTART.");
    if (g_sub == 7) {
        static const char *mode_de[3] = { "VOLLBILD", "FENSTER", "RANDLOSES FENSTER" }, *mode_en[3] = { "FULLSCREEN", "WINDOW", "BORDERLESS WINDOW" };
        int rw, rh, nr = NRES + (g_res_cw ? 1 : 0), sw = GetSystemMetrics(0), sh = GetSystemMetrics(1);
        ry = y;
        res_sel_wh(g_res_sel, &rw, &rh);
        if (!g_res_sel) wsprintfA(l, TR("AUFLOESUNG: AUTO (%dX%d)", "RESOLUTION: AUTO (%dX%d)"), rw, rh);
        else wsprintfA(l, TR("AUFLOESUNG: %dX%d%s", "RESOLUTION: %dX%d%s"), rw, rh, g_res_sel >= NRES ? TR(" (INI)", " (INI)") : "");
        text(ix, y, l, 0xFFFFFFFF); y += lh;
        st = slider(0x100000, itx, y + 3 * s, itw, nr, g_res_sel, s);
        if (st != g_res_sel) g_res_sel = st;
        y += lh + 2 * s;
        if (rw > sw || rh > sh) { text(ix, y, TR("GROESSER ALS MONITOR", "LARGER THAN MONITOR"), 0xFF909090); y += lh; }
        ROWTIP(ry, y - ry, "AUFLOESUNG, MIT DER DAS SPIEL RENDERT. AUTO = DESKTOP-AUFLOESUNG. IM RANDLOSEN FENSTER WIRD DAS BILD AUF DEN MONITOR GESTRECKT: KLEINER = MEHR FPS, GROESSER ALS DER MONITOR = SCHAERFERES BILD (DOWNSAMPLING). DAS HUD PASST SICH BEI HUD AUTO AN. WIRKT NACH NEUSTART.",
                           "RESOLUTION THE GAME RENDERS AT. AUTO = DESKTOP RESOLUTION. IN A BORDERLESS WINDOW THE IMAGE IS STRETCHED TO THE MONITOR: SMALLER = MORE FPS, LARGER THAN THE MONITOR = SHARPER IMAGE (DOWNSAMPLING). WITH HUD AUTO THE HUD ADAPTS. TAKES EFFECT AFTER A RESTART.");
        wsprintfA(l, TR("MODUS: %s", "MODE: %s"), TR(mode_de[g_mode_sel], mode_en[g_mode_sel]));
        if (button(ix, y, iw, bh, l, s)) { g_mode_sel = (g_mode_sel + 1) % 3; save_ini_int("Display", "WindowMode", g_mode_sel); save_ini_int("Display", "Borderless", g_mode_sel == 2); }
        ROWTIP(y, bh, "KLICK = NAECHSTER MODUS. VOLLBILD = EXKLUSIV, AUFLOESUNG MUSS DER MONITOR KOENNEN (SONST AUTOMATISCH RANDLOS). FENSTER = MIT TITELLEISTE, INNENFLAECHE = AUFLOESUNG. RANDLOSES FENSTER = UEBER DEN GANZEN MONITOR, SCHNELLES ALT+TAB. WIRKT NACH NEUSTART.",
                      "CLICK = NEXT MODE. FULLSCREEN = EXCLUSIVE, THE MONITOR MUST SUPPORT THE RESOLUTION (OTHERWISE BORDERLESS AUTOMATICALLY). WINDOW = WITH TITLE BAR, INNER AREA = RESOLUTION. BORDERLESS WINDOW = COVERS THE WHOLE MONITOR, FAST ALT+TAB. TAKES EFFECT AFTER A RESTART.");
        y += lh + 4 * s;
        { int want = hud_pct(hud_steps[cfg.hudstep], rw, rh);   /* v0.88 */
          wsprintfA(l, TR("HUD %d%%, SPIEL %dX%d", "HUD %d%%, GAME %dX%d"), want, rw * 100 / want, rh * 100 / want);
          text(ix, y, l, 0xFFC0C0C0); y += lh; }
        if (g_res_sel != g_res_start || g_mode_sel != g_mode_start) { text(ix, y, TR("-> NEUSTART NOETIG", "-> RESTART NEEDED"), 0xFFFFD060); y += lh; }
        if (g_fs_force_win) { text(ix, y, TR("VOLLBILD FEHLGESCHLAGEN", "FULLSCREEN FAILED"), 0xFFFF8060); y += lh; }
        y += 4 * s;
        SUBEND();
    }

    /* --- 1: image and view --- */
    SUBHDR(1, "BILD UND SICHT", "IMAGE AND VIEW", "SICHTFELD (FOV), NEBEL, GELAENDE-SICHTWEITE UND GELAENDE-NEUBERECHNUNG.", "FIELD OF VIEW, FOG, TERRAIN VIEW DISTANCE AND TERRAIN UPDATE.");
    if (g_sub == 1) {
        ry = y;
        if (g_rend) {
            int hf = (int)(*(float *)((BYTE *)g_rend + 0x1290) * 10.0f), vf = (int)(*(float *)((BYTE *)g_rend + 0x1294) * 10.0f);
            wsprintfA(l, "FOV %d%% H %d.%d V %d.%d%s", fov_steps[cfg.fovstep], hf / 10, hf % 10, vf / 10, vf % 10, cfg.horplus ? "" : TR(" (AUS)", " (OFF)"));
        } else wsprintfA(l, "FOV %d%%", fov_steps[cfg.fovstep]);
        text(ix, y, l, 0xFFFFFFFF); y += lh;
        st = slider(2, itx, y + 3 * s, itw, NFOV, cfg.fovstep, s);
        if (st != cfg.fovstep) { cfg.fovstep = st; reapply_projection(); }
        y += lh + 2 * s;
        ROWTIP(ry, y - ry, "SICHTFELD IN PROZENT DES SPIEL-STANDARDS. H UND V = WAAGERECHTER UND SENKRECHTER BLICKWINKEL IN GRAD. WIRKT SOFORT.",
                           "FIELD OF VIEW IN PERCENT OF THE GAME DEFAULT. H AND V = HORIZONTAL AND VERTICAL ANGLE IN DEGREES. TAKES EFFECT IMMEDIATELY.");
        wsprintfA(l, TR("NEBEL: %s", "FOG: %s"), ON_OFF(!g_fog_off));   /* v0.60 */
        if (button(ix, y, iw, bh, l, s)) { g_fog_off = !g_fog_off; g_fog_dirty = 1; save_ini_int("Graphics", "FogOff", g_fog_off); }
        ROWTIP(y, bh, "SCHALTET DEN ENTFERNUNGSNEBEL DES SPIELS AUS (SOFORT WIRKSAM). FERNE OBJEKTE KOENNEN DANN AM RAND DER SICHTWEITE PLOETZLICH ERSCHEINEN.",
                      "TURNS OFF THE GAME'S DISTANCE FOG (TAKES EFFECT IMMEDIATELY). DISTANT OBJECTS MAY THEN POP IN AT THE EDGE OF THE VIEW DISTANCE.");
        y += lh + 4 * s;
        y += 2 * s;   /* v0.64 */
        wsprintfA(l, TR("GELAENDE BIS SICHTWEITE: %s", "TERRAIN TO VIEW DISTANCE: %s"), ON_OFF(g_land_on));
        if (button(ix, y, iw, bh, l, s)) { g_land_on = !g_land_on; save_ini_int("Graphics", "FullTerrain", g_land_on); }
        ROWTIP(y, bh, "AN: GELAENDE WIRD BIS ZUR SICHTWEITE (GRAFIK-EINSTELLUNGEN) GEZEICHNET. AUS: SPIEL-STANDARD (KAMERA-ZOOM x OBJEKT-SICHTWEITE). SOFORT WIRKSAM.",
                      "ON: TERRAIN IS DRAWN UP TO THE VIEW DISTANCE (GRAPHICS SETTINGS). OFF: GAME DEFAULT (CAMERA ZOOM x OBJECT VIEW DISTANCE). TAKES EFFECT IMMEDIATELY.");
        y += lh + 4 * s;
        if (g_sh_on) {   /* v45: recalculation after terrain changes (ShadowTargetFps) */
            ry = y;
            if (shfps_steps[g_shstep]) wsprintfA(l, TR("GELAENDE-UPDATE: %d FPS", "TERRAIN UPDATE: %d FPS"), shfps_steps[g_shstep]);
            else wsprintfA(l, TR("GELAENDE-UPDATE: FEST %d MS", "TERRAIN UPDATE: FIXED %d MS"), (int)(g_shms * 1000 + 0.5));
            text(ix, y, l, 0xFFFFFFFF); y += lh;
            st = slider(0x40000, itx, y + 3 * s, itw, NSHFPS, g_shstep, s);
            if (st != g_shstep) sh_set_step(st);
            y += lh + 2 * s;
            ROWTIP(ry, y - ry, "NACH GELAENDE-ZAUBERN BERECHNET DAS SPIEL GELAENDE UND SCHATTEN NEU. DIESE ARBEIT WIRD AUF VIELE BILDER VERTEILT. HOEHER = BILDRATE BLEIBT HOEHER, DIE NEUBERECHNUNG DAUERT DAFUER LAENGER. NIEDRIGER = SCHNELLER FERTIG, DAFUER KURZ STAERKERER FPS-EINBRUCH. FEST = FESTE ARBEITSZEIT JE BILD (SHADOWBUDGETMS). WIRKT SOFORT.",
                               "AFTER TERRAIN SPELLS THE GAME RECALCULATES TERRAIN AND SHADOWS. THIS WORK IS SPREAD OVER MANY FRAMES. HIGHER = FRAME RATE STAYS HIGHER, BUT THE UPDATE TAKES LONGER. LOWER = DONE FASTER, BUT A STRONGER SHORT FPS DROP. FIXED = FIXED WORK TIME PER FRAME (SHADOWBUDGETMS). TAKES EFFECT IMMEDIATELY.");
        }
        SUBEND();
    }

    /* --- 2: HUD and displays --- */
    SUBHDR(2, "HUD UND ANZEIGEN", "HUD AND DISPLAYS", "HUD-GROESSE, HUD-TASTE, INFOLEISTE, FRAMETIME-GRAPH UND STATISTIK (VRAM, OBJEKTE).", "HUD SIZE, HUD KEY, INFO BAR, FRAME TIME GRAPH AND STATISTICS (VRAM, OBJECTS).");
    if (g_sub == 2) {
        ry = y;
        if (hud_steps[cfg.hudstep]) wsprintfA(l, "HUD %d%%", hud_steps[cfg.hudstep]); else { int rw, rh, a; res_sel_wh(g_res_sel, &rw, &rh); a = rh * 100 / 720; wsprintfA(l, "HUD AUTO %d%%", a < 100 ? 100 : a); }   /* v0.70 */
        { int want = hud_pct(hud_steps[cfg.hudstep], cfg.res_w, cfg.res_h); char t[32];   /* v0.88 */
          if (hud_steps[cfg.hudstep] > want) { wsprintfA(t, "  -> MAX %d%%", want); scat(l, t); }   /* v0.88: limited (game min. 640x360) */
          else if (want != cfg.uipct) scat(l, TR("  -> NEUSTART", "  -> RESTART"));
          else { wsprintfA(t, "  (%dX%d)", g_gw, g_gh); scat(l, t); } }   /* v0.73: internal resolution, shorter */
        text(ix, y, l, 0xFFFFFFFF); y += lh;
        cfg.hudstep = slider(4, itx, y + 3 * s, itw, NHUD, cfg.hudstep, s);
        y += lh + 2 * s;
        ROWTIP(ry, y - ry, "GROESSE VON HUD UND MENUES DES SPIELS. AUTO = PASSEND ZUR AUFLOESUNG. IN KLAMMERN = AUFLOESUNG, MIT DER DAS SPIEL INTERN RECHNET. AENDERUNG WIRKT NACH NEUSTART DES SPIELS.",
                           "SIZE OF THE GAME'S HUD AND MENUS. AUTO = MATCHES THE RESOLUTION. IN BRACKETS = RESOLUTION THE GAME WORKS WITH INTERNALLY. CHANGES TAKE EFFECT AFTER A GAME RESTART.");
        if (!g_hudkeyname[0]) vk_name(g_hudkey, g_hudkeyname, sizeof(g_hudkeyname));
        if (g_keycap == 2) wsprintfA(l, TR("TASTE DRUECKEN (ESC=ABBRUCH)", "PRESS A KEY (ESC = CANCEL)"));
        else wsprintfA(l, TR("HUD-TASTE: %s%s", "HUD KEY: %s%s"), g_hudkeyname, g_hudoff ? TR(" (AUS)", " (HIDDEN)") : "");
        if (button(ix, y, iw, bh, l, s)) g_keycap = g_keycap == 2 ? 0 : 2;
        ROWTIP(y, bh, "DIESE TASTE BLENDET IM SPIEL DAS KOMPLETTE HUD SAMT ZIELKREIS AUS UND WIEDER EIN (Z.B. FUER SCREENSHOTS). ZAUBEREFFEKTE UND MENUES BLEIBEN SICHTBAR. KLICK = ANDERE TASTE WAEHLEN.",
                      "THIS KEY HIDES AND SHOWS THE WHOLE IN-GAME HUD INCLUDING THE TARGET CIRCLE (E.G. FOR SCREENSHOTS). SPELL EFFECTS AND MENUS STAY VISIBLE. CLICK = CHOOSE ANOTHER KEY.");
        y += lh + 4 * s;
        wsprintfA(l, TR("INFOLEISTE OBEN: %s", "INFO BAR AT TOP: %s"), ON_OFF(cfg.info));   /* v0.69 */
        if (button(ix, y, iw, bh, l, s)) { cfg.info = !cfg.info; save_ini_int("Overlay", "InfoBar", cfg.info); }
        ROWTIP(y, bh, "ZEIGT OBEN MITTIG DIE ZEILE MIT MENUE-TASTE, FPS UND BILDZEIT, SOLANGE DIESES MENUE ZU IST.",
                      "SHOWS THE LINE WITH MENU KEY, FPS AND FRAME TIME AT THE TOP CENTER WHILE THIS MENU IS CLOSED.");
        y += lh + 4 * s;
        wsprintfA(l, TR("FRAMETIME-GRAPH: %s", "FRAME TIME GRAPH: %s"), ON_OFF(g_ftg_on));   /* v0.48 */
        if (button(ix, y, iw, bh, l, s)) { g_ftg_on = !g_ftg_on; save_ini_int("Overlay", "FrametimeGraph", g_ftg_on); }
        ROWTIP(y, bh, "ZEIGT OBEN DIE ZEIT JEDES BILDES DER LETZTEN SEKUNDEN. GRUEN = FLUESSIG, GELB = UNTER 60 FPS, ROT = RUCKLER (UNTER 30 FPS).",
                      "SHOWS THE TIME OF EVERY FRAME OF THE LAST SECONDS AT THE TOP. GREEN = SMOOTH, YELLOW = BELOW 60 FPS, RED = STUTTER (BELOW 30 FPS).");
        y += lh + 4 * s;
        wsprintfA(l, TR("STATISTIK (VRAM): %s", "STATISTICS (VRAM): %s"), ON_OFF(g_stat_on));   /* v0.68 */
        if (button(ix, y, iw, bh, l, s)) { g_stat_on = !g_stat_on; save_ini_int("Overlay", "Statistics", g_stat_on); }
        ROWTIP(y, bh, "ZEIGT GRAFIKSPEICHER (VRAM: BELEGT / VON WINDOWS ERLAUBT), ARBEITSSPEICHER, ADRESSRAUM DES 32-BIT-SPIELS (BELEGT / MAXIMAL - IST ER VOLL, STUERZT DAS SPIEL AB), GELADENE TEXTUREN UND GEOMETRIE-PUFFER (ANZAHL + MB) SOWIE DRAWS UND DREIECKE JE BILD. BEI OFFENEM MENUE MIT DER MAUS VERSCHIEBBAR.",
                      "SHOWS VIDEO MEMORY (VRAM: USED / ALLOWED BY WINDOWS), RAM, ADDRESS SPACE OF THE 32-BIT GAME (USED / MAXIMUM - IF IT IS FULL THE GAME CRASHES), LOADED TEXTURES AND GEOMETRY BUFFERS (COUNT + MB) AND DRAWS AND TRIANGLES PER FRAME. CAN BE DRAGGED WITH THE MOUSE WHILE THIS MENU IS OPEN.");
        y += lh + 4 * s;
        if (g_stat_on) {   /* v0.69 */
            wsprintfA(l, TR("STAT.-POSITION: %s", "STATS POSITION: %s"), g_stat_x >= 0 ? TR("FREI", "FREE") : TR("OBEN LINKS", "TOP LEFT"));
            if (button(ix, y, iw, bh, l, s) && g_stat_x >= 0) { g_stat_x = g_stat_y = -1; save_ini_int("Overlay", "StatisticsX", -1); save_ini_int("Overlay", "StatisticsY", -1); }
            ROWTIP(y, bh, "DIE STATISTIK LAESST SICH BEI OFFENEM MENUE MIT DER MAUS VERSCHIEBEN. KLICK = ZURUECK NACH OBEN LINKS.",
                          "THE STATISTICS CAN BE DRAGGED WITH THE MOUSE WHILE THIS MENU IS OPEN. CLICK = BACK TO THE TOP LEFT.");
            y += lh + 4 * s;
        }
        SUBEND();
    }

    /* --- 3: Free Cam (v0.59, taken over from the trainer) --- */
    SUBHDR(3, "FREE CAM", "FREE CAM", "FREIE KAMERA: AN/AUS, TASTE UND STEUERUNGSHINWEIS.", "FREE CAMERA: ON/OFF, KEY AND CONTROLS HINT.");
    if (g_sub == 3) {
        /* v0.73: on/off and key in two rows (one row was too narrow) */
        if (!g_fckeyname[0]) vk_name(g_fckey, g_fckeyname, sizeof(g_fckeyname));
        wsprintfA(l, g_fc ? TR("FREE CAM: AN", "FREE CAM: ON") : TR("FREE CAM: AUS", "FREE CAM: OFF"));
        if (button(ix, y, iw, bh, l, s)) fc_set(!g_fc);
        ROWTIP(y, bh, "KAMERA LOEST SICH VOM DRACHEN: WASD BEWEGEN, Q/E (STRG/LEER) RUNTER/HOCH, MAUS SCHAUEN, SHIFT x4, MAUSRAD TEMPO. DER DRACHE BEKOMMT SOLANGE KEINE EINGABEN.",
                      "CAMERA DETACHES FROM THE DRAGON: WASD MOVE, Q/E (CTRL/SPACE) DOWN/UP, MOUSE LOOK, SHIFT x4, WHEEL SPEED. THE DRAGON GETS NO INPUT MEANWHILE.");
        y += lh + 4 * s;
        if (g_keycap == 3) wsprintfA(l, TR("TASTE DRUECKEN (ESC=ABBRUCH)", "PRESS A KEY (ESC = CANCEL)"));
        else wsprintfA(l, TR("TASTE: %s", "KEY: %s"), g_fckeyname);
        if (button(ix, y, iw, bh, l, s)) g_keycap = g_keycap == 3 ? 0 : 3;
        ROWTIP(y, bh, "TASTE, DIE DIE FREE CAM EIN- UND AUSSCHALTET. KLICK = ANDERE TASTE WAEHLEN (STD. BILD AB).",
                      "KEY THAT TURNS FREE CAM ON AND OFF. CLICK = CHOOSE ANOTHER KEY (DEFAULT PAGE DOWN).");
        y += lh + 4 * s;
        /* v0.79: photo mode */
        if (!g_phkeyname[0]) vk_name(g_photokey, g_phkeyname, sizeof(g_phkeyname));
        if (g_keycap == 4) wsprintfA(l, TR("TASTE DRUECKEN (ESC=ABBRUCH)", "PRESS A KEY (ESC = CANCEL)"));
        else wsprintfA(l, TR("FOTOMODUS: %s%s", "PHOTO MODE: %s%s"), g_phkeyname, g_photo ? " *" : "");
        if (button(ix, y, iw, bh, l, s)) g_keycap = g_keycap == 4 ? 0 : 4;
        ROWTIP(y, bh, "IN DER FREE CAM: DIESE TASTE FRIERT DIE KAMERA EIN (MAUS UND TASTATUR BEWEGEN NICHTS MEHR) UND BLENDET SPIEL-HUD, INFOLEISTE, GRAPH, STATISTIK UND MINIMAP-RAHMEN AUS - FUER SAUBERE SCREENSHOTS. NOCHMAL DRUECKEN = WEITER BEWEGEN. DAS SPIEL SELBST LAEUFT WEITER. KLICK = ANDERE TASTE WAEHLEN (STD. F8).",
                      "IN FREE CAM: THIS KEY FREEZES THE CAMERA (MOUSE AND KEYBOARD NO LONGER MOVE IT) AND HIDES THE GAME HUD, INFO BAR, GRAPH, STATISTICS AND MINIMAP FRAME - FOR CLEAN SCREENSHOTS. PRESS AGAIN = MOVE ON. THE GAME ITSELF KEEPS RUNNING. CLICK = CHOOSE ANOTHER KEY (DEFAULT F8).");
        y += lh + 4 * s;   /* v0.82: position memory (3 slots in the INI) */
        { int pv[5], full = fc_slot_read(g_fcslot, pv);
          wsprintfA(l, TR("POSITION: %d %s", "POSITION: %d %s"), g_fcslot, full ? TR("(BELEGT)", "(SAVED)") : TR("(LEER)", "(EMPTY)"));
          if (button(ix, y, iw, bh, l, s)) g_fcslot = g_fcslot % 3 + 1;
          ROWTIP(y, bh, "SPEICHERPLATZ 1-3 FUER EINE KAMERAPOSITION (KLICK = NAECHSTER). DIE POSITIONEN STEHEN IN DER INI UND BLEIBEN NACH EINEM NEUSTART ERHALTEN - Z.B. FUER SCREENSHOTS MIT VERSCHIEDENEN EINSTELLUNGEN VON DERSELBEN STELLE.",
                        "SLOT 1-3 FOR A CAMERA POSITION (CLICK = NEXT). POSITIONS ARE STORED IN THE INI AND KEPT AFTER A RESTART - E.G. FOR SCREENSHOTS WITH DIFFERENT SETTINGS FROM THE SAME SPOT.");
          y += lh + 4 * s;
          wsprintfA(l, TR("POSITION %d SPEICHERN", "SAVE POSITION %d"), g_fcslot);
          if (button(ix, y, iw, bh, l, s)) fc_slot_save(g_fcslot);
          ROWTIP(y, bh, "SPEICHERT ORT UND BLICKRICHTUNG DER FREE CAM IN DIESEN PLATZ (UEBERSCHREIBT IHN). NUR BEI EINGESCHALTETER FREE CAM.",
                        "SAVES THE FREE CAM LOCATION AND VIEW DIRECTION TO THIS SLOT (OVERWRITES IT). ONLY WITH FREE CAM ON.");
          y += lh + 4 * s;
          wsprintfA(l, TR("POSITION %d LADEN", "LOAD POSITION %d"), g_fcslot);
          if (button(ix, y, iw, bh, l, s)) fc_slot_load(g_fcslot);
          ROWTIP(y, bh, "SPRINGT MIT DER FREE CAM AN DIE GESPEICHERTE STELLE (SCHALTET DIE FREE CAM BEI BEDARF EIN). GILT FUER DIE KARTE, AUF DER GESPEICHERT WURDE.",
                        "MOVES THE FREE CAM TO THE SAVED SPOT (TURNS FREE CAM ON IF NEEDED). MEANT FOR THE MAP IT WAS SAVED ON.");
          y += lh + 4 * s; }
        /* v0.62: controls hint can be switched off */
        wsprintfA(l, TR("FREE CAM HINWEIS: %s", "FREE CAM HINT: %s"), ON_OFF(g_fchelp));
        if (button(ix, y, iw, bh, l, s)) { g_fchelp = !g_fchelp; save_ini_int("Overlay", "FreeCamHint", g_fchelp); }
        ROWTIP(y, bh, "ZEIGT BEIM EINSCHALTEN DER FREE CAM OBEN KURZ DIE STEUERUNG AN. KAMERAFAHRT: P = PUNKT SETZEN, RUECKTASTE = LOESCHEN, ENTER = START (EINSTELLUNGEN: FOTOMODUS, REITER FAHRT).",
                      "BRIEFLY SHOWS THE CONTROLS AT THE TOP WHEN FREE CAM IS TURNED ON. CAMERA PATH: P = SET POINT, BACKSPACE = REMOVE, ENTER = RUN (SETTINGS: PHOTO MODE, PATH TAB).");
        y += lh + 4 * s;
        SUBEND();
    }

    /* --- 8: colour correction (v0.79) --- */
    SUBHDR(8, "FARBKORREKTUR", "COLOR CORRECTION", "HELLIGKEIT, KONTRAST, FARBWAERME UND VIGNETTE (DUNKLE RAENDER) FUER DAS SPIELBILD. WIRKT SOFORT, NUR IM SPIEL (NICHT IN MENUES).", "BRIGHTNESS, CONTRAST, COLOR WARMTH AND VIGNETTE (DARK EDGES) FOR THE GAME IMAGE. TAKES EFFECT IMMEDIATELY, IN GAME ONLY (NOT IN MENUS).");
    if (g_sub == 8) {
        wsprintfA(l, TR("FARBKORREKTUR: %s", "COLOR CORRECTION: %s"), ON_OFF(g_cc_on));
        if (button(ix, y, iw, bh, l, s)) { g_cc_on = !g_cc_on; save_ini_int("Color", "Enabled", g_cc_on); }
        ROWTIP(y, bh, "SCHALTET DIE FARBKORREKTUR EIN ODER AUS. SIE LIEGT UEBER DEM FERTIGEN BILD, ALSO AUCH UEBER DEM SPIEL-HUD (IM FOTOMODUS IST DAS AUS).",
                      "TURNS THE COLOR CORRECTION ON OR OFF. IT IS LAID OVER THE FINISHED IMAGE, SO ALSO OVER THE GAME HUD (WHICH IS HIDDEN IN PHOTO MODE).");
        y += lh + 4 * s;
#define CCROW(id, var, fmt_de, fmt_en, val, tde, ten) \
        ry = y; wsprintfA(l, TR(fmt_de, fmt_en), (val)); text(ix, y, l, g_cc_on ? 0xFFFFFFFF : 0xFF909090); y += lh; \
        st = slider(id, itx, y + 3 * s, itw, 11, var, s); if (st != var) var = st; y += lh + 2 * s; ROWTIP(ry, y - ry, tde, ten)
        CCROW(0x200000, g_cc_b, "HELLIGKEIT: %d%%", "BRIGHTNESS: %d%%", (g_cc_b - 5) * 10,
              "MACHT DAS BILD HELLER ODER DUNKLER (MULTIPLIZIERT ALLE FARBEN). SCHWARZ BLEIBT SCHWARZ.", "MAKES THE IMAGE BRIGHTER OR DARKER (MULTIPLIES ALL COLORS). BLACK STAYS BLACK.");
        CCROW(0x400000, g_cc_c, "KONTRAST: %d%%", "CONTRAST: %d%%", 50 + g_cc_c * 10,
              "UNTERSCHIED ZWISCHEN HELL UND DUNKEL. UEBER 100 % = KRAEFTIGER, UNTER 100 % = FLAUER.", "DIFFERENCE BETWEEN LIGHT AND DARK. ABOVE 100 % = PUNCHIER, BELOW 100 % = FLATTER.");
        CCROW(0x800000, g_cc_w, "FARBWAERME: %d", "WARMTH: %d", g_cc_w - 5,
              "PLUS = WAERMER (WENIGER BLAU, GOLDENER), MINUS = KUEHLER (WENIGER ROT).", "PLUS = WARMER (LESS BLUE, MORE GOLDEN), MINUS = COOLER (LESS RED).");
        CCROW(0x1000000, g_cc_v, "VIGNETTE: %d%%", "VIGNETTE: %d%%", g_cc_v * 10,
              "DUNKELT DIE BILDRAENDER AB UND LENKT DEN BLICK IN DIE MITTE.", "DARKENS THE EDGES OF THE IMAGE AND DRAWS THE EYE TO THE CENTER.");
        CCROW(0x2000000, g_fx_blur, "WEICHZEICHNER: %d", "SOFT FOCUS: %d", g_fx_blur,   /* v1.07 */
              "ZEICHNET DAS GANZE BILD WEICH (0 = AUS). WIRKT NICHT MIT KANTENGLAETTUNG (MSAA) DES SPIELS.", "BLURS THE WHOLE IMAGE (0 = OFF). DOES NOT WORK WITH THE GAME'S ANTI-ALIASING (MSAA).");
        wsprintfA(l, TR("TILT-SHIFT: %s", "TILT-SHIFT: %s"), ON_OFF(g_fx_tilt));
        if (button(ix, y, iw, bh, l, s)) { g_fx_tilt = !g_fx_tilt; save_ini_int("Color", "TiltShift", g_fx_tilt); }
        ROWTIP(y, bh, "MINIATUR-EFFEKT: OBEN UND UNTEN UNSCHARF, EIN SCHARFER STREIFEN BLEIBT. WIRKT NICHT MIT KANTENGLAETTUNG (MSAA).",
                      "MINIATURE EFFECT: TOP AND BOTTOM BLURRED, A SHARP BAND STAYS. DOES NOT WORK WITH ANTI-ALIASING (MSAA).");
        y += lh + 4 * s;
        CCROW(0x4000000, g_fx_tpos, "TILT FOKUS: %d%%", "TILT FOCUS: %d%%", g_fx_tpos * 10,
              "HOEHE DES SCHARFEN STREIFENS: 0 % = OBEN, 100 % = UNTEN.", "HEIGHT OF THE SHARP BAND: 0 % = TOP, 100 % = BOTTOM.");
        CCROW(0x8000000, g_fx_tw, "TILT BREITE: %d", "TILT WIDTH: %d", g_fx_tw,
              "BREITE DES SCHARFEN STREIFENS.", "WIDTH OF THE SHARP BAND.");
        CCROW(0x10000000, g_fx_ts, "TILT STAERKE: %d", "TILT STRENGTH: %d", g_fx_ts,
              "WIE STARK OBEN UND UNTEN UNSCHARF WERDEN.", "HOW STRONGLY TOP AND BOTTOM ARE BLURRED.");
        CCROW(0x20000000, g_fx_mini, "MINIATUR-LOOK: %d", "MINIATURE LOOK: %d", g_fx_mini,   /* v1.09 */
              "MIT TILT-SHIFT: KRAEFTIGERE FARBEN, MEHR KONTRAST UND DUNKLE RAENDER WIE BEI EINEM MODELL (0 = AUS).", "WITH TILT-SHIFT: STRONGER COLORS, MORE CONTRAST AND DARK EDGES LIKE A MODEL (0 = OFF).");
        /* v1.15: the photo mode effects in normal play (own values in [Color]; photo mode keeps its own) */
        text(ix, y, TR("EFFEKTE IM SPIEL (FOTOMODUS HAT EIGENE WERTE)", "EFFECTS IN GAME (PHOTO MODE HAS ITS OWN VALUES)"), 0xFFFFB060); y += lh + 2 * s;
        wsprintfA(l, TR("FARBSTIL: %s", "COLOR STYLE: %s"), TR(ph_sty[g_cl_style].de_, ph_sty[g_cl_style].en));
        if (button(ix, y, iw, bh, l, s)) { g_cl_style = (g_cl_style + 1) % NPHSTY; save_ini_int("Color", "Style", g_cl_style); }
        ROWTIP(y, bh, "KLICK = NAECHSTER FARBSTIL: NORMAL, SCHWARZWEISS, SEPIA, KRAEFTIG, VERBLASST, KUEHL, GOLDEN. SCHWARZWEISS, SEPIA UND KRAEFTIG WIRKEN NICHT MIT MSAA.",
                      "CLICK = NEXT COLOR STYLE: NORMAL, BLACK + WHITE, SEPIA, VIVID, FADED, COOL, GOLDEN. BLACK + WHITE, SEPIA AND VIVID DO NOT WORK WITH MSAA.");
        y += lh + 4 * s;
        CCROW(0x40000000, g_cl_glow, "LEUCHTEN: %d", "GLOW: %d", g_cl_glow,
              "HELLE STELLEN STRAHLEN WEICH AUS (BLOOM, 0 = AUS). WIRKT NICHT MIT MSAA.", "BRIGHT AREAS GLOW SOFTLY (BLOOM, 0 = OFF). DOES NOT WORK WITH MSAA.");
        CCROW((int)0x80000000, g_cl_ca, "FARBSAUM: %d", "COLOR FRINGE: %d", g_cl_ca,
              "ROT UND BLAU LEICHT VERSETZT WIE BEI EINEM OBJEKTIV (0 = AUS). WIRKT NICHT MIT MSAA.", "RED AND BLUE SLIGHTLY OFFSET LIKE A LENS (0 = OFF). DOES NOT WORK WITH MSAA.");
        CCROW((int)0xC0000000, g_cl_grain, "FILMKORN: %d", "FILM GRAIN: %d", g_cl_grain,
              "FEINES BEWEGTES RAUSCHEN WIE AUF FILM (0 = AUS).", "FINE MOVING NOISE LIKE ON FILM (0 = OFF).");
        wsprintfA(l, TR("BILDFORMAT: %s", "FRAME FORMAT: %s"), g_cl_bars ? ph_fmt[g_cl_bars].name : TR("VOLLBILD", "FULL SCREEN"));
        if (button(ix, y, iw, bh, l, s)) { g_cl_bars = (g_cl_bars + 1) % NPHFMT; save_ini_int("Color", "Format", g_cl_bars); }
        ROWTIP(y, bh, "KLICK = NAECHSTES FORMAT: SCHWARZE BALKEN FUER KINO-LOOK (2.39:1 USW.). VOLLBILD = AUS.",
                      "CLICK = NEXT FORMAT: BLACK BARS FOR A CINEMA LOOK (2.39:1 ETC.). FULL SCREEN = OFF.");
        y += lh + 4 * s;
        if (!g_cc_on && (g_cl_style || g_cl_glow || g_cl_ca || g_cl_grain || g_cl_bars)) { text(ix, y, TR("WIRKT NUR MIT FARBKORREKTUR: AN", "ONLY WITH COLOR CORRECTION: ON"), 0xFFFF8060); y += lh + 2 * s; }
        else if (g_fx_fail && (g_cl_style || g_cl_glow || g_cl_ca)) { text(ix, y, TR("LEUCHTEN/FARBSAUM/FARBSTIL: NICHT MIT MSAA", "GLOW/FRINGE/STYLE: NOT WITH MSAA"), 0xFFFF8060); y += lh + 2 * s; }
#undef CCROW
        if (button(ix, y, iw, bh, TR("ZURUECKSETZEN", "RESET"), s)) { g_cc_b = g_cc_c = g_cc_w = 5; g_cc_v = 0;
            save_ini_int("Color", "Brightness", 0); save_ini_int("Color", "Contrast", 100); save_ini_int("Color", "Warmth", 0); save_ini_int("Color", "Vignette", 0); }
        ROWTIP(y, bh, "ALLE FARBWERTE ZURUECK AUF NEUTRAL.", "ALL COLOR VALUES BACK TO NEUTRAL.");
        y += lh + 4 * s;
        SUBEND();
    }

    /* --- 9: screenshots (v0.81) --- */
    SUBHDR(9, "SCREENSHOTS", "SCREENSHOTS", "SCREENSHOT-TASTE UND EINBLENDUNG DER GRAFIK-EINSTELLUNGEN INS BILD.", "SCREENSHOT KEY AND SETTINGS LABEL IN THE IMAGE.");
    if (g_sub == 9) {
        static const char *lab_de[3] = { "AUS", "KLEIN", "GROSS" }, *lab_en[3] = { "OFF", "SMALL", "LARGE" };
        if (!g_shkeyname[0]) vk_name(g_shotkey, g_shkeyname, sizeof(g_shkeyname));
        if (g_keycap == 5) wsprintfA(l, TR("TASTE DRUECKEN (ESC=ABBRUCH)", "PRESS A KEY (ESC = CANCEL)"));
        else wsprintfA(l, TR("SCREENSHOT: %s", "SCREENSHOT: %s"), g_shkeyname);
        if (button(ix, y, iw, bh, l, s)) g_keycap = g_keycap == 5 ? 0 : 5;
        ROWTIP(y, bh, "DIESE TASTE SPEICHERT DAS SPIELBILD ALS PNG (ORDNER DRAGON_GFX-MOD/SCREENSHOTS). DIESES MENUE UND DIE MOD-ANZEIGEN SIND DABEI AUSGEBLENDET, DAS SPIEL-HUD NUR IM FOTOMODUS ODER MIT HUD-TASTE. KLICK = ANDERE TASTE WAEHLEN (STD. F9).",
                      "THIS KEY SAVES THE GAME IMAGE AS PNG (FOLDER DRAGON_GFX-MOD/SCREENSHOTS). THIS MENU AND THE MOD DISPLAYS ARE HIDDEN FOR IT, THE GAME HUD ONLY IN PHOTO MODE OR WITH THE HUD KEY. CLICK = CHOOSE ANOTHER KEY (DEFAULT F9).");
        y += lh + 4 * s;
        wsprintfA(l, TR("EINSTELLUNGEN IM BILD: %s", "SETTINGS IN IMAGE: %s"), TR(lab_de[g_shotlabel], lab_en[g_shotlabel]));
        if (button(ix, y, iw, bh, l, s)) { g_shotlabel = (g_shotlabel + 1) % 3; save_ini_int("Overlay", "ShotLabel", g_shotlabel); }
        ROWTIP(y, bh, "SCHREIBT UNTEN LINKS DIE WICHTIGSTEN GRAFIK-EINSTELLUNGEN INS BILD (SICHTWEITEN, LOD, NEBEL, SCHATTEN, MSAA, FARBKORREKTUR). KLICK = AUS / KLEIN / GROSS.",
                      "WRITES THE MAIN GRAPHICS SETTINGS AT THE BOTTOM LEFT INTO THE IMAGE (VIEW DISTANCES, LOD, FOG, SHADOWS, MSAA, COLOR CORRECTION). CLICK = OFF / SMALL / LARGE.");
        y += lh + 4 * s;   /* v0.86: label position */
        wsprintfA(l, TR("INFOFELD: %s", "LABEL POSITION: %s"), g_shl_x >= 0 ? TR("FREI", "FREE") : TR("UNTEN LINKS", "BOTTOM LEFT"));
        if (button(ix, y, iw, bh, l, s) && g_shl_x >= 0) { g_shl_x = g_shl_y = -1; save_ini_int("Overlay", "ShotLabelX", -1); save_ini_int("Overlay", "ShotLabelY", -1); }
        ROWTIP(y, bh, "SOLANGE DIESES MENUE OFFEN IST, WIRD DAS INFOFELD ANGEZEIGT UND LAESST SICH MIT DER MAUS VERSCHIEBEN. KLICK = ZURUECK NACH UNTEN LINKS.",
                      "WHILE THIS MENU IS OPEN THE LABEL IS SHOWN AND CAN BE DRAGGED WITH THE MOUSE. CLICK = BACK TO THE BOTTOM LEFT.");
        y += lh + 4 * s;
        text(ix, y, TR("DATEIEN: DRAGON_GFX-MOD/SCREENSHOTS", "FILES: DRAGON_GFX-MOD/SCREENSHOTS"), 0xFF909090);
        y += lh + 4 * s;
        SUBEND();
    }

    /* --- 10: shadow resolution per type (v0.94) --- */
    SUBHDR(10, "SCHATTEN JE TYP", "SHADOWS PER TYPE", "HOECHSTE SCHATTEN-AUFLOESUNG GETRENNT FUER DRACHE, KREATUREN, HOEHLEN, ZIVILISTEN UND MENSCHEN/STADT. SPART VIEL GRAFIKLEISTUNG, Z.B. DRACHE 4096, ZIVILISTEN 128. WIRKT SOFORT.",
           "HIGHEST SHADOW RESOLUTION SEPARATELY FOR DRAGON, CREATURES, LAIRS, CIVILIANS AND HUMANS/CITY. SAVES A LOT OF GPU POWER, E.G. DRAGON 4096, CIVILIANS 128. TAKES EFFECT IMMEDIATELY.");
    if (g_sub == 10) {
        static const char *nde[NSHC] = { "DRACHE", "KREATUREN", "HOEHLEN", "ZIVILISTEN", "MENSCHEN/STADT" };
        static const char *nen[NSHC] = { "DRAGON", "CREATURES", "LAIRS", "CIVILIANS", "HUMANS/CITY" };
        static const char *key[NSHC] = { "Dragon", "Creatures", "Lairs", "Civilians", "Humans" };
        static const int cyc[8] = { 0, 4096, 2048, 1024, 512, 256, 128, -1 };
        int j, ts = shc_ts_now(), ln = shc_lods_now(), lr = shc_lods_get(); char v[16];
        for (j = 0; j < NSHC; j++) {
            int r = g_shc[j], k;
            if (!r) wsprintfA(v, "STD"); else if (r < 0) wsprintfA(v, TR("EINFACH", "SIMPLE")); else wsprintfA(v, "%d", r);
            wsprintfA(l, "%s: %s (%d)", TR(nde[j], nen[j]), v, g_shc_seen[j]);
            if (button(ix, y, iw, bh, l, s)) {
                for (k = 0; k < 8 && cyc[k] != r; k++) {}
                g_shc[j] = cyc[(k + 1) % 8]; save_ini_int("Shadows", key[j], g_shc[j]); }
            ROWTIP(y, bh, "KLICK = NAECHSTER WERT: STD (NACH ENTFERNUNG WIE IM SPIEL), 4096 ... 128 (HOECHSTENS DIESE AUFLOESUNG, WEITER WEG WIRD SIE WIE GEWOHNT KLEINER), EINFACH (KEIN TEXTUR-SCHATTEN). DIE ZAHL IN KLAMMERN = SCHATTENWERFER DIESES TYPS IM BILD. KLEINER ALS DIE KLEINSTE SCHATTENSTUFE GEHT NICHT (SIEHE UNTEN).",
                          "CLICK = NEXT VALUE: STD (BY DISTANCE AS IN THE GAME), 4096 ... 128 (AT MOST THIS RESOLUTION, FURTHER AWAY IT GETS SMALLER AS USUAL), SIMPLE (NO TEXTURE SHADOW). THE NUMBER IN BRACKETS = SHADOW CASTERS OF THIS TYPE IN VIEW. SMALLER THAN THE SMALLEST SHADOW STEP IS NOT POSSIBLE (SEE BELOW).");
            y += lh + 4 * s;
        }
        wsprintfA(l, TR("SCHATTENSTUFEN: %d%s", "SHADOW STEPS: %d%s"), lr, ln && lr != ln ? TR(" -> NEUSTART", " -> RESTART") : "");
        if (button(ix, y, iw, bh, l, s)) { lr = lr >= 6 ? 3 : lr < 3 ? 3 : lr + 1; shc_lods_set(lr); }
        ROWTIP(y, bh, "ANZAHL DER SCHATTEN-GROESSEN, DIE DAS SPIEL BEIM START ANLEGT (STD. 3: Z.B. 4096, 2048, 1024). MIT 6 GIBT ES AUCH 512, 256, 128 - NOETIG, DAMIT KLEINE WERTE OBEN WIRKEN. KOSTET KAUM SPEICHER. WIRKT NACH NEUSTART.",
                      "NUMBER OF SHADOW SIZES THE GAME CREATES AT START (DEFAULT 3: E.G. 4096, 2048, 1024). WITH 6 THERE ARE ALSO 512, 256, 128 - NEEDED FOR SMALL VALUES ABOVE. COSTS LITTLE MEMORY. TAKES EFFECT AFTER A RESTART.");
        y += lh + 4 * s;
        if (ts > 0 && ln > 0) { wsprintfA(l, TR("JETZT: %d BIS %d", "NOW: %d TO %d"), ts, ts >> (ln - 1)); text(ix, y, l, 0xFF909090); y += lh + 4 * s; }
        SUBEND();
    }

    /* --- 4: Minimap (v35/v37) --- */
    SUBHDR(4, "MINIMAP", "MINIMAP", "EINSTELLUNGEN FUER DIE MINIMAP (POSITION, GROESSE, KOORDINATEN, FLUGBEGRENZUNG).", "MINIMAP SETTINGS (POSITION, SIZE, COORDINATES, FLIGHT BOUNDARY).");
    g_mmenu = g_sub == 4; if (g_mmenu && g_es_keep) g_es_keep();   /* v1.05: show the game HUD (minimap) while its settings are open */
    if (g_mmenu) {
        static const char *ecken_de[5] = { "ORIGINAL", "OBEN LINKS", "OBEN RECHTS", "UNTEN LINKS", "UNTEN RECHTS" };
        static const char *ecken_en[5] = { "ORIGINAL", "TOP LEFT", "TOP RIGHT", "BOTTOM LEFT", "BOTTOM RIGHT" };
        wsprintfA(l, "MINIMAP: %s", ON_OFF(g_mm_on));
        if (button(ix, y, iw, bh, l, s)) { g_mm_on = !g_mm_on; save_ini_int("Minimap", "Show", g_mm_on); }
        ROWTIP(y, bh, "BLENDET DIE MINIMAP KOMPLETT AUS ODER EIN. DIE KONTUR VERSCHWINDET MIT UND KOMMT BEIM EINSCHALTEN WIEDER, FALLS SIE AN WAR.",
                      "HIDES OR SHOWS THE WHOLE MINIMAP. THE OUTLINE IS HIDDEN TOO AND COMES BACK WHEN SWITCHED ON, IF IT WAS ON.");
        y += lh + 4 * s;
        { int c = g_mm_corner >= 0 && g_mm_corner <= 4 ? g_mm_corner : 0;
          wsprintfA(l, TR("POSITION: %s", "POSITION: %s"), g_mm_x >= 0 && g_mm_y >= 0 ? TR("FREI (GEZOGEN)", "FREE (DRAGGED)") : TR(ecken_de[c], ecken_en[c])); }
        if (button(ix, y, iw, bh, l, s)) {
            if (g_mm_x >= 0 && g_mm_y >= 0) g_mm_x = g_mm_y = -1; else g_mm_corner = (g_mm_corner + 1) % 5;
            save_ini_int("Minimap", "Corner", g_mm_corner); save_ini_int("Minimap", "X", g_mm_x); save_ini_int("Minimap", "Y", g_mm_y);
        }
        ROWTIP(y, bh, "KLICK = NAECHSTE BILDSCHIRMECKE. SOLANGE DIESES MENUE OFFEN IST, KANNST DU DIE MINIMAP AUCH MIT DER MAUS FREI VERSCHIEBEN.",
                      "CLICK = NEXT SCREEN CORNER. WHILE THIS MENU IS OPEN YOU CAN ALSO DRAG THE MINIMAP FREELY WITH THE MOUSE.");
        y += lh + 6 * s;
        ry = y;
        wsprintfA(l, TR("GROESSE: %d%%", "SIZE: %d%%"), mmsz_steps[g_mm_szstep]);
        text(ix, y, l, 0xFFFFFFFF); y += lh;
        st = slider(64, itx, y + 3 * s, itw, NMMSZ, g_mm_szstep, s);
        if (st != g_mm_szstep) { g_mm_szstep = st; g_mm_sc = mmsz_steps[st] / 100.0f; }
        y += lh + 2 * s;
        ROWTIP(ry, y - ry, "VERKLEINERT ODER VERGROESSERT DIE GANZE MINIMAP SAMT SYMBOLEN, KONTUR UND MASKE.",
                           "SHRINKS OR ENLARGES THE WHOLE MINIMAP INCLUDING ICONS, OUTLINE AND MASK.");
        /* v0.96: minimap texture copy ring on/off (for comparison) */
        wsprintfA(l, TR("KARTEN-KOPIE: %s%s", "MAP COPY: %s%s"), ON_OFF(g_mmt_on), g_mmt_ok ? "" : " (!)");
        if (button(ix, y, iw, bh, l, s)) { g_mmt_on = !g_mmt_on; save_ini_int("Minimap", "TexCopy", g_mmt_on); }
        ROWTIP(y, bh, "AN = DIE MOD ZEICHNET DIE MINIMAP AUS EIGENEN KOPIEN DER KARTENBILDER. DAS SPIEL SCHREIBT SIE JEDES BILD NEU, UND BEIM ZEICHNEN DES ORIGINALS MUSS DIE CPU AUF DIE GRAFIKKARTE WARTEN - DAS KOSTET VIELE FPS. AUS = WIE IM ORIGINAL (ZUM VERGLEICHEN).",
                      "ON = THE MOD DRAWS THE MINIMAP FROM ITS OWN COPIES OF THE MAP IMAGES. THE GAME REWRITES THEM EVERY FRAME, AND DRAWING THE ORIGINAL MAKES THE CPU WAIT FOR THE GRAPHICS CARD - THAT COSTS MANY FPS. OFF = AS IN THE ORIGINAL (FOR COMPARISON).");
        y += lh + 4 * s;
        wsprintfA(l, TR("KOORDINATEN: %s", "COORDINATES: %s"), ON_OFF(g_mm_koord));
        if (button(ix, y, iw, bh, l, s)) { g_mm_koord = !g_mm_koord; save_ini_int("Minimap", "Coordinates", g_mm_koord); }
        ROWTIP(y, bh, "ZEIGT DEINE POSITION (X, Y UND HOEHE H IN SPIELEINHEITEN) UNTER DER MINIMAP AN.",
                      "SHOWS YOUR POSITION (X, Y AND HEIGHT H IN GAME UNITS) BELOW THE MINIMAP.");
        y += lh + 4 * s;
        if (g_mm_koord) {
            ry = y;
            if (g_mm_ksz) wsprintfA(l, TR("KOORDINATEN-GROESSE: %d", "COORDINATE SIZE: %d"), g_mm_ksz); else wsprintfA(l, "%s", TR("KOORDINATEN-GROESSE: AUTO", "COORDINATE SIZE: AUTO"));
            text(ix, y, l, 0xFFFFFFFF); y += lh;
            st = slider(128, itx, y + 3 * s, itw, 9, g_mm_ksz, s);
            if (st != g_mm_ksz) g_mm_ksz = st;
            y += lh + 2 * s;
            ROWTIP(ry, y - ry, "SCHRIFTGROESSE DER KOORDINATEN. AUTO = WIE DIESES MENUE.", "FONT SIZE OF THE COORDINATES. AUTO = SAME AS THIS MENU.");
        }
        wsprintfA(l, TR("KONTUR ANZEIGEN: %s", "SHOW OUTLINE: %s"), ON_OFF(g_mm_kontur));
        if (button(ix, y, iw, bh, l, s)) { g_mm_kontur = !g_mm_kontur; save_ini_int("Minimap", "Outline", g_mm_kontur); }
        ROWTIP(y, bh, "ZEICHNET DIE FLUGBEGRENZUNG DES GEBIETS ALS LINIE AUF DIE MINIMAP.",
                      "DRAWS THE AREA'S FLIGHT BOUNDARY AS A LINE ON THE MINIMAP.");
        y += lh + 4 * s;   /* v0.93: helper buffer mode, to compare in game */
        wsprintfA(l, TR("MINIMAP-PUFFER: %s", "MINIMAP BUFFER: %s"), g_mm_sync ? TR("ALT (WARTET)", "OLD (WAITS)") : TR("SCHNELL", "FAST"));
        if (button(ix, y, iw, bh, l, s)) { g_mm_sync = !g_mm_sync; save_ini_int("Minimap", "SyncLock", g_mm_sync); }
        ROWTIP(y, bh, "SCHNELL = DIE VERSCHOBENE MINIMAP WIRD OHNE WARTEN AUF DIE GRAFIKKARTE GEZEICHNET. ALT = WIE BIS V0.92: JEDES MINIMAP-ELEMENT LAESST DIE CPU WARTEN, BIS DIE GRAFIKKARTE DAS BILD BIS DAHIN FERTIG HAT - BEI HOHER GPU-LAST (Z.B. GROSSE SCHATTEN) WENIGER FPS. NUR ZUM VERGLEICHEN.",
                      "FAST = THE MOVED MINIMAP IS DRAWN WITHOUT WAITING FOR THE GRAPHICS CARD. OLD = AS UP TO V0.92: EVERY MINIMAP ELEMENT MAKES THE CPU WAIT UNTIL THE GRAPHICS CARD HAS FINISHED THE FRAME SO FAR - FEWER FPS WITH HIGH GPU LOAD (E.G. LARGE SHADOWS). ONLY FOR COMPARISON.");
        y += lh + 4 * s;
        wsprintfA(l, TR("VERDECKTE KARTE: %s", "UNEXPLORED MAP: %s"), ON_OFF(g_mm_bgon));
        if (button(ix, y, iw, bh, l, s)) { g_mm_bgon = !g_mm_bgon; save_ini_int("Minimap", "UnexploredMap", g_mm_bgon); }
        ROWTIP(y, bh, "AN = NOCH NICHT ERKUNDETE TEILE DER KARTE BLASS IM HINTERGRUND ZEIGEN. AUS = NUR DER AUFGEDECKTE TEIL.",
                      "ON = SHOW UNEXPLORED PARTS OF THE MAP FAINTLY IN THE BACKGROUND. OFF = ONLY THE REVEALED PART.");
        y += lh + 4 * s;
        wsprintfA(l, TR("DREHUNG: %d GRAD%s", "ROTATION: %d DEG%s"), (g_mm_kdreh & 3) * 90, g_mm_kdreh & 4 ? TR(" GESPIEGELT", " MIRRORED") : "");
        if (button(ix, y, iw, bh, l, s)) { g_mm_kdreh = (g_mm_kdreh + 1) & 7; save_ini_int("Minimap", "OutlineRotation", g_mm_kdreh); }
        ROWTIP(y, bh, "DREHT ODER SPIEGELT KONTUR UND MASKE, FALLS SIE NICHT ZUR KARTE PASSEN. RICHTIG FUER DIESES SPIEL: 90 GRAD.",
                      "ROTATES OR MIRRORS OUTLINE AND MASK IF THEY DO NOT MATCH THE MAP. CORRECT FOR THIS GAME: 90 DEG.");
        y += lh + 6 * s;
        ry = y;
        wsprintfA(l, TR("KONTUR ERWEITERN: +%d", "EXPAND OUTLINE: +%d"), kplus_steps[g_mm_kstep]);
        text(ix, y, l, 0xFFFFFFFF); y += lh;
        st = slider(32, itx, y + 3 * s, itw, NKPLUS, g_mm_kstep, s);
        if (st != g_mm_kstep) { g_mm_kstep = st; g_mm_kplus = kplus_steps[st]; }
        y += lh + 2 * s;
        ROWTIP(ry, y - ry, "SCHIEBT KONTUR UND MASKE UM SO VIELE SPIELEINHEITEN NACH AUSSEN. DAS SPIEL LAESST DICH ETWAS UEBER DIE BEGRENZUNG HINAUS FLIEGEN.",
                           "PUSHES OUTLINE AND MASK OUTWARDS BY THIS MANY GAME UNITS. THE GAME LETS YOU FLY A LITTLE BEYOND THE BOUNDARY.");
        text(ix, y, g_mm_seen ? TR("MINIMAP MIT MAUS VERSCHIEBEN", "DRAG MINIMAP WITH THE MOUSE") : TR("MINIMAP NICHT SICHTBAR", "MINIMAP NOT VISIBLE"), 0xFF909090);
        y += lh + 4 * s;
        SUBEND();
    }

    /* --- 5: controls --- */
    SUBHDR(5, "STEUERUNG", "CONTROLS", "MAUS IM FENSTER HALTEN UND TASTE FUER DIESES MENUE.", "KEEP MOUSE IN WINDOW AND KEY FOR THIS MENU.");
    if (g_sub == 5) {
        wsprintfA(l, TR("MAUS IM FENSTER HALTEN: %s", "KEEP MOUSE IN WINDOW: %s"), ON_OFF(cfg.mcatch));
        if (button(ix, y, iw, bh, l, s)) { cfg.mcatch = !cfg.mcatch; save_ini_int("Graphics", "CaptureMouse", cfg.mcatch); }
        ROWTIP(y, bh, "HAELT DEN MAUSZEIGER IM SPIELFENSTER, SOLANGE DAS SPIEL IM VORDERGRUND IST (PRAKTISCH BEI MEHREREN MONITOREN).",
                      "KEEPS THE MOUSE CURSOR INSIDE THE GAME WINDOW WHILE THE GAME IS IN THE FOREGROUND (USEFUL WITH MULTIPLE MONITORS).");
        y += lh + 4 * s;
        /* v0.46: rebind the menu key (click -> next key pressed, ESC = cancel; polled in poll_keys) */
        if (g_keycap == 1) wsprintfA(l, TR("TASTE DRUECKEN (ESC=ABBRUCH)", "PRESS A KEY (ESC = CANCEL)"));
        else { if (!g_keyname[0]) key_text(cfg.key, g_keyname, sizeof(g_keyname));   /* v1.11: name was only refilled by the info bar */
               wsprintfA(l, TR("MENUE-TASTE: %s", "MENU KEY: %s"), g_keyname); }
        { int k; for (k = 0; l[k]; k++) if (l[k] >= 'a' && l[k] <= 'z') l[k] -= 32; }
        if (button(ix, y, iw, bh, l, s)) g_keycap = g_keycap == 1 ? 0 : 1;
        ROWTIP(y, bh, "KLICK, DANN DIE NEUE TASTE DRUECKEN, MIT DER DIESES MENUE GEOEFFNET UND GESCHLOSSEN WIRD. ESC = ABBRUCH. ENDE UND BILD AUF SIND BELEGT (FRAME-AUFNAHME, TRAINER). AM BESTEN EINE TASTE WAEHLEN, DIE DAS SPIEL NICHT NUTZT.",
                      "CLICK, THEN PRESS THE NEW KEY THAT OPENS AND CLOSES THIS MENU. ESC = CANCEL. END AND PAGE UP ARE TAKEN (FRAME CAPTURE, TRAINER). BEST PICK A KEY THE GAME DOES NOT USE.");
        y += lh + 4 * s;
        SUBEND();
    }

    /* --- 6: debug (v0.47, everything off by default) --- */
    SUBHDR(6, "DEBUG", "DEBUG", "OPTIONEN ZUR FEHLERSUCHE (LOG, AUFNAHMEN, PROFILE). NORMALERWEISE ALLES AUS LASSEN.", "TROUBLESHOOTING OPTIONS (LOG, CAPTURES, PROFILES). NORMALLY LEAVE EVERYTHING OFF.");
    g_dmenu = g_sub == 6;
    if (g_dmenu) {
        wsprintfA(l, TR("LOG SCHREIBEN: %s", "WRITE LOG: %s"), ON_OFF(g_dbg_log));
        if (button(ix, y, iw, bh, l, s)) { g_dbg_log = !g_dbg_log; save_ini_int("Debug", "Log", g_dbg_log); }
        ROWTIP(y, bh, "SCHREIBT DRAGON_GFX.LOG (START, LANGSAME BILDER, MINIMAP ...). AUS = NUR FEHLER.",
                      "WRITES DRAGON_GFX.LOG (STARTUP, SLOW FRAMES, MINIMAP ...). OFF = ERRORS ONLY.");
        y += lh + 4 * s;
        wsprintfA(l, TR("FRAME-AUFNAHME (ENDE): %s", "FRAME CAPTURE (END): %s"), ON_OFF(g_dbg_frame));
        if (button(ix, y, iw, bh, l, s)) { g_dbg_frame = !g_dbg_frame; save_ini_int("Debug", "FrameCapture", g_dbg_frame); }
        ROWTIP(y, bh, "TASTE ENDE SPEICHERT DIE ZEICHENBEFEHLE EINES BILDES ALS FRAME_NN.TXT.",
                      "THE END KEY SAVES THE DRAW CALLS OF ONE FRAME AS FRAME_NN.TXT.");
        y += lh + 4 * s;
        wsprintfA(l, TR("CPU-PROFIL (BILD AB): %s", "CPU PROFILE (PG DN): %s"), ON_OFF(g_dbg_prof));
        if (button(ix, y, iw, bh, l, s)) { g_dbg_prof = !g_dbg_prof; save_ini_int("Debug", "ProfileCapture", g_dbg_prof); }
        ROWTIP(y, bh, "TASTE BILD AB STARTET UND STOPPT EINE CPU-AUFNAHME DES SPIELS (PROFIL_NN.TXT). FUER RUCKLER.",
                      "THE PAGE DOWN KEY STARTS AND STOPS A CPU RECORDING OF THE GAME (PROFIL_NN.TXT). FOR STUTTERS.");
        y += lh + 4 * s;
        wsprintfA(l, TR("AUTO-PROFIL: %s", "AUTO PROFILE: %s"), ON_OFF(g_dbg_auto));
        if (button(ix, y, iw, bh, l, s)) { g_dbg_auto = !g_dbg_auto; dbg_set_auto(g_dbg_auto); save_ini_int("Debug", "AutoProfile", g_dbg_auto); }
        ROWTIP(y, bh, "ZEICHNET LAUFEND LANGSAME BILDER UND HAENGER AUF (PROFIL_AUTO.TXT). KOSTET ETWAS LEISTUNG.",
                      "CONTINUOUSLY RECORDS SLOW FRAMES AND HITCHES (PROFIL_AUTO.TXT). COSTS SOME PERFORMANCE.");
        y += lh + 4 * s;
        wsprintfA(l, TR("START-PROFIL: %s", "STARTUP PROFILE: %s"), ON_OFF(g_dbg_start));
        if (button(ix, y, iw, bh, l, s)) { g_dbg_start = !g_dbg_start; save_ini_int("Debug", "StartupProfile", g_dbg_start); }
        ROWTIP(y, bh, "ZEICHNET DEN SPIELSTART AUF (PROFIL_START.TXT). WIRKT BEIM NAECHSTEN START.",
                      "RECORDS THE GAME STARTUP (PROFIL_START.TXT). TAKES EFFECT ON THE NEXT START.");
        y += lh + 4 * s;
        wsprintfA(l, TR("MINIMAP-TEXTUR SPEICHERN: %s", "SAVE MINIMAP TEXTURE: %s"), ON_OFF(g_dbg_tex));
        if (button(ix, y, iw, bh, l, s)) { g_dbg_tex = !g_dbg_tex; g_mm_dumped = g_dbg_tex ? 0 : 3; save_ini_int("Debug", "TextureDump", g_dbg_tex); }
        ROWTIP(y, bh, "SPEICHERT DIE MINIMAP-TEXTUREN EINMAL ALS MINIMAP_TEX0/1.TGA.",
                      "SAVES THE MINIMAP TEXTURES ONCE AS MINIMAP_TEX0/1.TGA.");
        y += lh + 4 * s;
        if (g_shot_mt) { int left = (int)(g_shot_mt - GetTickCount()); wsprintfA(l, TR("SCREENSHOT IN %d S ... (KLICK = ABBRUCH)", "SCREENSHOT IN %d S ... (CLICK = CANCEL)"), left > 0 ? left / 1000 + 1 : 0); }
        else scpy(l, TR("SCREENSHOT MIT MENUE (IN 3 S)", "SCREENSHOT WITH MENU (IN 3 S)"));   /* v1.23 */
        if (button(ix, y, iw, bh, l, s)) g_shot_mt = g_shot_mt ? 0 : GetTickCount() + 3000;
        ROWTIP(y, bh, "SCREENSHOT MIT ALLEN MENUES UND ANZEIGEN (FUER DOKU/GITHUB). NACH DEM KLICK HAST DU 3 SEKUNDEN, UM DEN GEWUENSCHTEN REITER ODER EIN ANDERES FENSTER ZU OEFFNEN. "
                      "SOFORT: UMSCHALT + SCREENSHOT-TASTE. BILD IN DRAGON_GFX-MOD/SCREENSHOTS.",
                      "SCREENSHOT WITH ALL MENUS AND DISPLAYS (FOR DOCS/GITHUB). AFTER THE CLICK YOU HAVE 3 SECONDS TO OPEN THE WANTED TAB OR ANOTHER WINDOW. "
                      "INSTANT: SHIFT + SCREENSHOT KEY. IMAGE IN DRAGON_GFX-MOD/SCREENSHOTS.");
        y += lh + 4 * s;
        if (g_dbg_frame) { text(ix, y, g_capn ? TR("ENDE: FRAME GESPEICHERT", "END: FRAME SAVED") : TR("ENDE: FRAME AUFZEICHNEN", "END: CAPTURE FRAME"), 0xFF909090); y += lh + 2 * s; }
        text(ix, y, TR("DATEIEN IN DRAGON_GFX-MOD", "FILES IN DRAGON_GFX-MOD"), 0xFF909090);
        y += lh + 4 * s;
        SUBEND();
    }
    (void)y1;
    }
#undef SUBHDR
#undef SUBEND

    /* v1.02: footer of the EmberSight panel: warning or key hint */
    if (g_nosave) u->footer(u, TR("SPEICHERN NICHT MOEGLICH", "SETTINGS CANNOT BE SAVED"), 0xFFFF6040);   /* v0.97: mod folder not writable */
    else u->footer(u, TR("X: SCHLIESSEN - KOPF ZIEHEN: VERSCHIEBEN", "X: CLOSE - DRAG HEADER: MOVE"), 0xFF707070);
    u->y = y;

    if (!g_btn && g_drag) {
        if (g_save & 1) save_ini_int("Graphics", "FpsLimit", fps_steps[cfg.step]);
        if (g_save & 2) save_ini_int("Graphics", "FovPercent", fov_steps[cfg.fovstep]);
        if (g_save & 4) save_ini_int("HUD", "Scale", hud_steps[cfg.hudstep]);
        if (g_save & 0x100000) { int rw, rh; res_sel_wh(g_res_sel, &rw, &rh); if (!g_res_sel) rw = rh = 0; save_ini_int("Display", "Width", rw); save_ini_int("Display", "Height", rh); }   /* v0.70 */
        if (g_save & 32) save_ini_int("Minimap", "OutlineExpand", g_mm_kplus);
        if (g_save & 64) save_ini_int("Minimap", "Size", mmsz_steps[g_mm_szstep]);
        if (g_save & 128) save_ini_int("Minimap", "CoordSize", g_mm_ksz);
        if (g_save & 0x40000) save_ini_int("Graphics", "ShadowTargetFps", shfps_steps[g_shstep]);
        if (g_save & 0x200000) save_ini_int("Color", "Brightness", (g_cc_b - 5) * 10);   /* v0.79 */
        if (g_save & 0x400000) save_ini_int("Color", "Contrast", 50 + g_cc_c * 10);
        if (g_save & 0x800000) save_ini_int("Color", "Warmth", g_cc_w - 5);
        if (g_save & 0x1000000) save_ini_int("Color", "Vignette", g_cc_v * 10);
        if (g_save & 0x2000000) save_ini_int("Color", "Blur", g_fx_blur);   /* v1.07 */
        if (g_save & 0x4000000) save_ini_int("Color", "TiltFocus", g_fx_tpos);
        if (g_save & 0x8000000) save_ini_int("Color", "TiltWidth", g_fx_tw);
        if (g_save & 0x10000000) save_ini_int("Color", "TiltStrength", g_fx_ts);
        if (g_save & 0x20000000) save_ini_int("Color", "Miniature", g_fx_mini);   /* v1.09 */
        if (g_save & 0xC0000000) { save_ini_int("Color", "Glow", g_cl_glow); save_ini_int("Color", "Fringe", g_cl_ca); save_ini_int("Color", "Grain", g_cl_grain); }   /* v1.15 (ids share these bits) */
        g_save = 0; g_drag = 0;
    }
    g_block = 0;
    if (tip && !g_drag) u->tooltip(u, tip);
#undef ON_OFF
#undef ROWTIP
}

/* v1.02: drag minimap, statistics and screenshot label with the EmberSight cursor (outside of all
   panels, render = backbuffer coordinates) while the menu is open */
static int g_hud_drag;
static void hud_drags(int s)
{
    const char *tip = 0; int free_ = g_mousemode && !g_es_over, tx = 0, ty = 0, tw = 0, th = 0;
    if (!g_mousemode) { g_hud_drag = 0; return; }
    if (g_mm_seen && g_mm_on) {   /* drag the minimap */
        static int mdx, mdy;
        float mx0 = MMX(g_mm_box[0]) * g_sx, my0 = MMY(g_mm_box[1]) * g_sy, mw = (g_mm_box[2] - g_mm_box[0]) * g_mm_sc * g_sx, mh = (g_mm_box[3] - g_mm_box[1]) * g_mm_sc * g_sy;
        if (g_btn && !g_hud_drag && free_ && g_cx >= mx0 && g_cx < mx0 + mw && g_cy >= my0 && g_cy < my0 + mh)
            { g_hud_drag = 16; mdx = g_cx - (int)mx0; mdy = g_cy - (int)my0; }
        if (g_hud_drag == 16) {
            int bw2 = (int)((g_mm_box[2] - g_mm_box[0]) * g_mm_sc), bh2 = (int)((g_mm_box[3] - g_mm_box[1]) * g_mm_sc);
            g_mm_x = (int)((g_cx - mdx) / g_sx); g_mm_y = (int)((g_cy - mdy) / g_sy);
            if (g_mm_x > g_gw - bw2) g_mm_x = g_gw - bw2; if (g_mm_x < 0) g_mm_x = 0;
            if (g_mm_y > g_gh - bh2) g_mm_y = g_gh - bh2; if (g_mm_y < 0) g_mm_y = 0;
        }
    }
    if (g_stat_on && g_stat_box[2]) {   /* v0.69: drag the statistics */
        static int sdx, sdy;
        int over = g_cx >= g_stat_box[0] && g_cx < g_stat_box[0] + g_stat_box[2] && g_cy >= g_stat_box[1] && g_cy < g_stat_box[1] + g_stat_box[3];
        if (g_btn && !g_hud_drag && free_ && over) { g_hud_drag = 0x80000; sdx = g_cx - g_stat_box[0]; sdy = g_cy - g_stat_box[1]; }
        if (g_hud_drag == 0x80000) { g_stat_x = g_cx - sdx; g_stat_y = g_cy - sdy; if (g_stat_x < 0) g_stat_x = 0; if (g_stat_y < 0) g_stat_y = 0; }
        if (!g_hud_drag && free_ && over) { tip = TR("STATISTIK: MIT GEDRUECKTER MAUSTASTE VERSCHIEBEN.", "STATISTICS: HOLD THE MOUSE BUTTON TO DRAG.");
            tx = g_stat_box[0]; ty = g_stat_box[1]; tw = g_stat_box[2]; th = g_stat_box[3]; }
    }
    if (g_sub == 9 && g_shotlabel && g_shl_box[2]) {   /* v0.86: drag the screenshot label (preview) */
        static int ldx, ldy;
        int over = g_cx >= g_shl_box[0] && g_cx < g_shl_box[0] + g_shl_box[2] && g_cy >= g_shl_box[1] && g_cy < g_shl_box[1] + g_shl_box[3];
        if (g_btn && !g_hud_drag && free_ && over) { g_hud_drag = 0x2000000; ldx = g_cx - g_shl_box[0]; ldy = g_cy - g_shl_box[1]; }
        if (g_hud_drag == 0x2000000) { g_shl_x = g_cx - ldx; g_shl_y = g_cy - ldy; if (g_shl_x < 0) g_shl_x = 0; if (g_shl_y < 0) g_shl_y = 0; }
        if (!g_hud_drag && free_ && over) { tip = TR("INFOFELD: MIT GEDRUECKTER MAUSTASTE VERSCHIEBEN.", "INFO LABEL: HOLD THE MOUSE BUTTON TO DRAG.");
            tx = g_shl_box[0]; ty = g_shl_box[1]; tw = g_shl_box[2]; th = g_shl_box[3]; }
    }
    if (!g_btn && g_hud_drag) {
        if (g_hud_drag == 16) { save_ini_int("Minimap", "X", g_mm_x); save_ini_int("Minimap", "Y", g_mm_y); }
        if (g_hud_drag == 0x80000) { g_stat_x = g_stat_box[0]; g_stat_y = g_stat_box[1]; save_ini_int("Overlay", "StatisticsX", g_stat_x); save_ini_int("Overlay", "StatisticsY", g_stat_y); }   /* v0.69 */
        if (g_hud_drag == 0x2000000) { g_shl_x = g_shl_box[0]; g_shl_y = g_shl_box[1]; save_ini_int("Overlay", "ShotLabelX", g_shl_x); save_ini_int("Overlay", "ShotLabelY", g_shl_y); }   /* v0.86 */
        g_hud_drag = 0;
    }
    if (tip) tip_box(tx, ty, tw > 40 * 6 * s ? tw : 40 * 6 * s, th, s, tip);
}

/* v0.68: statistics display. VRAM = usage of this process according to DXGI (IDXGIAdapter3::QueryVideoMemoryInfo, Win10+),
   otherwise D3D8 GetAvailableTextureMem (free memory only). Values once per second, draws/triangles averaged. */
typedef struct { ULONGLONG budget, usage, avail, resv; } DXGI_QVMI;
typedef HRESULT (WINAPI *PFN_QVMI)(void*, UINT, DWORD, DXGI_QVMI*);
typedef HRESULT (WINAPI *PFN_DXGICF)(const GUID*, void**);
typedef HRESULT (WINAPI *PFN_EnumAd)(void*, UINT, void**);
typedef struct { DWORD cb, pf; SIZE_T peakws, ws, qpp, qp, qpnp, qnp, pfu, peakpfu, priv; } PMC_EX;
typedef BOOL (WINAPI *PFN_GPMI)(HANDLE, PMC_EX*, DWORD);
static void *g_dxad[4]; static int g_ndxad, g_dx_init; static PFN_GPMI g_gpmi;
static DWORD g_sv_used, g_sv_budget, g_sv_shared, g_sv_free, g_sv_ram, g_sv_draw, g_sv_tri, g_sv_t;
/* v0.92: address space of the 32-bit process (used / maximum) - this, not VRAM, is the limit that crashed with 8192 shadows */
typedef struct { DWORD len, load; ULONGLONG tphys, aphys, tpage, apage, tvirt, avirt, axvirt; } MEMSTATEX;
typedef BOOL (WINAPI *PFN_GMSX)(MEMSTATEX*);
static PFN_GMSX g_gmsx; static DWORD g_sv_va, g_sv_vamax;
static int g_sv_ok;
static void dxgi_init(void)
{
    static const GUID iid_f1 = { 0x770aae78, 0xf26f, 0x4dba, { 0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87 } };
    static const GUID iid_a3 = { 0x645967a4, 0x1392, 0x4310, { 0xa7, 0x98, 0x80, 0x53, 0xce, 0x3e, 0x93, 0xfd } };
    HMODULE m; PFN_DXGICF cf; void *fac = 0, *ad, *a3; UINT i; char b[96];
    g_dx_init = 1;
    if ((m = GetModuleHandleA("kernel32.dll"))) { g_gpmi = (PFN_GPMI)GetProcAddress(m, "K32GetProcessMemoryInfo"); g_gmsx = (PFN_GMSX)GetProcAddress(m, "GlobalMemoryStatusEx"); }
    if (!(m = LoadLibraryA("dxgi.dll")) || !(cf = (PFN_DXGICF)GetProcAddress(m, "CreateDXGIFactory1")) || cf(&iid_f1, &fac) < 0 || !fac) {
        logw("Statistik: DXGI nicht verfuegbar -> nur D3D8-Speicherangabe"); return; }
    for (i = 0; i < 8 && g_ndxad < 4; i++) {
        if (((PFN_EnumAd)VT(fac)[7])(fac, i, &ad) < 0) break;
        if (((PFN_upp)VT(ad)[0])(ad, (DWORD)&iid_a3, &a3) >= 0 && a3) g_dxad[g_ndxad++] = a3;
        ((PFN_v)VT(ad)[2])(ad);
    }
    ((PFN_v)VT(fac)[2])(fac);
    wsprintfA(b, "Statistik: DXGI-Adapter mit Speicherabfrage: %d", g_ndxad); logw(b);
}
static void stat_tick(void)   /* in Present, before the frame counters are reset */
{
    static DWORD nd, nt, nf; DWORD now;
    if (!g_stat_on) return;
    nd += g_st_draw; nt += g_st_prim; nf++;
    now = GetTickCount();
    if (g_sv_ok && now - g_sv_t < 1000) return;
    g_sv_t = now; g_sv_ok = 1;
    if (nf) { g_sv_draw = nd / nf; g_sv_tri = nt / nf; } nd = nt = nf = 0;
    if (!g_dx_init) dxgi_init();
    {   int i; DXGI_QVMI q; ULONGLONG bu = 0, bb = 0, bs = 0;   /* adapter with the highest usage = the one used by the game */
        for (i = 0; i < g_ndxad; i++)
            if (((PFN_QVMI)VT(g_dxad[i])[14])(g_dxad[i], 0, 0, &q) >= 0 && (q.usage > bu || !bb)) {
                bu = q.usage; bb = q.budget;
                bs = ((PFN_QVMI)VT(g_dxad[i])[14])(g_dxad[i], 0, 1, &q) >= 0 ? q.usage : 0; }
        g_sv_used = (DWORD)(bu >> 20); g_sv_budget = (DWORD)(bb >> 20); g_sv_shared = (DWORD)(bs >> 20);
    }
    g_sv_free = g_dev3d ? (DWORD)((PFN_v)VT(g_dev3d)[4])(g_dev3d) >> 20 : 0;   /* GetAvailableTextureMem */
    if (g_gpmi) { PMC_EX pm; memset(&pm, 0, sizeof(pm)); pm.cb = sizeof(pm); if (g_gpmi((HANDLE)-1, &pm, sizeof(pm))) g_sv_ram = pm.priv >> 20; }
    if (g_gmsx) { MEMSTATEX ms; memset(&ms, 0, sizeof(ms)); ms.len = sizeof(ms);
        if (g_gmsx(&ms)) { g_sv_vamax = (DWORD)(ms.tvirt >> 20); g_sv_va = (DWORD)((ms.tvirt - ms.avirt) >> 20); } }
}

static void stat_draw(int s, int y)   /* default top left; draggable with the mouse while the menu is open (ui, g_drag 0x80000) */
{
    char l[6][80]; int i, n = 0, w = 0, pad = 3 * s, lh = 9 * s, x = 4 * s, bw, bh;
    if (g_ndxad) {
        wsprintfA(l[n++], "VRAM %u / %u MB", g_sv_used, g_sv_budget);
        if (g_sv_shared) wsprintfA(l[n - 1] + slen(l[n - 1]), TR("  + GETEILT %u MB", "  + SHARED %u MB"), g_sv_shared);
    } else wsprintfA(l[n++], TR("VRAM FREI CA. %u MB", "VRAM FREE APPROX. %u MB"), g_sv_free);
    wsprintfA(l[n++], TR("RAM %u MB", "RAM %u MB"), g_sv_ram);
    if (g_sv_vamax) wsprintfA(l[n++], TR("ADRESSRAUM %u / %u MB", "ADDRESS SPACE %u / %u MB"), g_sv_va, g_sv_vamax);   /* v0.92 */
    wsprintfA(l[n++], TR("TEXTUREN %d  (%u MB)", "TEXTURES %d  (%u MB)"), g_rt_cnt[1], (DWORD)(g_rt_b[1] >> 20));
    wsprintfA(l[n++], TR("PUFFER %d VB / %d IB  (%u MB)", "BUFFERS %d VB / %d IB  (%u MB)"), g_rt_cnt[2], g_rt_cnt[3], (DWORD)((g_rt_b[2] + g_rt_b[3]) >> 20));
    wsprintfA(l[n++], TR("DRAWS %u  DREIECKE %u", "DRAWS %u  TRIANGLES %u"), g_sv_draw, g_sv_tri);
    for (i = 0; i < n; i++) { int k = slen(l[i]) * 6 * s; if (k > w) w = k; }
    bw = w + 2 * pad; bh = n * lh + 2 * pad - 2 * s;
    if (g_stat_x >= 0 && g_stat_y >= 0) { x = g_stat_x; y = g_stat_y; }
    if (x > g_bbw - bw) x = g_bbw - bw; if (x < 0) x = 0;
    if (y > g_bbh - bh) y = g_bbh - bh; if (y < 0) y = 0;
    g_stat_box[0] = x; g_stat_box[1] = y; g_stat_box[2] = bw; g_stat_box[3] = bh;
    rect((float)x, (float)y, (float)bw, (float)bh, g_drag == 0x80000 ? 0xD0605020 : 0x90000000);
    for (i = 0; i < n; i++) text(x + pad, y + pad + i * lh, l[i], i == 0 ? 0xFFFFFFFF : 0xFFE0C080);
}

/* v1.02: the menus and the panel interface moved to EmberSight (embersight.dll, embersight.h).
   The menu (gfx_panel) and the game graphics settings (gfx_game_panel) are EmberSight panels; EmberSight
   draws frame, header, tabs, footer, tooltips and the cursor and owns the overlay mouse. DG_Register
   stays as a forwarder for mods written for 1.01. Without embersight.dll there is no menu. */
static ES_REGISTER g_es_reg; static ES_GETSTATE g_es_get; static ES_RENDER g_es_render; static int g_es_tried;
static ES_SHOW g_es_show; static int g_es_single;   /* v1.08: EmberSight single mode: the menu key opens the window (ES_Show) */
static int g_main_seen_n;   /* v1.21: main window drawn (single mode: graphics settings close with it) */

static char g_gm_title[40] = "GRAFIK-EINSTELLUNGEN DES SPIELS";
static int __stdcall gfx_panel(ES_UI *u, void *user);
static int __stdcall gfx_game_panel(ES_UI *u, void *user);
static const ES_PANEL g_es_main = { sizeof(ES_PANEL), "dragongfx", "DRAGON GFX", GFX_VNUM, gfx_panel, 0, ESF_HUB, 50, 0, 1000, 200 };   /* v1.03: window of the EmberSight hub; v1.19: 50 wide, tabs in two rows */
static const ES_PANEL g_es_game = { sizeof(ES_PANEL), "gfxgame", g_gm_title, 0, gfx_game_panel, 0, ESF_HUB | ESF_CHILD | ESF_CLOSE, 46, 0, 0, 200 };
static const ES_PANEL g_es_photo;   /* v1.06: photo mode panel, defined below */

__declspec(dllexport) int __stdcall DG_Register(const ES_PANEL *p)
{
    HMODULE m = GetModuleHandleA("embersight.dll");
    ES_REGISTER r = m ? (ES_REGISTER)GetProcAddress(m, "ES_Register") : 0;
    if (!r) { logw("DG_Register: embersight.dll fehlt - Panel wird nicht angezeigt"); return 0; }
    return r(p);
}
/* v1.25: other mods (ScaleUp buff/bounty display) ask whether the game HUD is hidden (HUD key, photo mode) */
__declspec(dllexport) int __stdcall DG_HudHidden(void) { return HUD_HIDDEN ? 1 : 0; }
static void es_init(void)
{
    HMODULE m;
    if (g_es_tried) return;
    g_es_tried = 1;
    if ((m = GetModuleHandleA("embersight.dll"))) {
        g_es_reg = (ES_REGISTER)GetProcAddress(m, "ES_Register"); g_es_get = (ES_GETSTATE)GetProcAddress(m, "ES_GetState");
        g_es_render = (ES_RENDER)GetProcAddress(m, "ES_Render"); g_es_show = (ES_SHOW)GetProcAddress(m, "ES_Show");
        g_es_pass = (ES_DRAWPASS)GetProcAddress(m, "ES_DrawPass"); g_es_keep = (ES_KEEPHUD)GetProcAddress(m, "ES_KeepHud"); }
    if (!g_es_reg || !g_es_get || !g_es_render) { g_es_reg = 0; g_es_get = 0; g_es_render = 0;
        logw("EmberSight (embersight.dll) nicht geladen: kein Menue (Mod Patcher: EmberSight einschalten)"); return; }
    g_es_reg(&g_es_main); g_es_reg(&g_es_game); g_es_reg(&g_es_photo);
    logw("EmberSight: Menue angemeldet");
}
static void es_lang(int en) { if (en != g_lang) { g_lang = en; g_keyname[0] = g_hudkeyname[0] = g_fckeyname[0] = g_phkeyname[0] = g_shkeyname[0] = 0; } }
static void es_poll(void)   /* once per frame: overlay mouse and language of EmberSight */
{
    ES_STATE st;
    es_init();
    if (!g_es_get) { g_mousemode = 0; g_es_hub = 0; return; }
    memset(&st, 0, sizeof st); st.size = sizeof st; g_es_get(&st);
    g_mousemode = st.mouse; g_cx = st.mx; g_cy = st.my; g_btn = st.btn; g_esmouse = st.mousedev; g_es_over = st.over;
    /* v1.13: with the hub open EmberSight reports "over" everywhere (dimmed screen) - then only own panels and the start bar block the HUD drags */
    g_es_inpan = g_es_inpan_n; g_es_inpan_n = 0;
    if (st.hub && st.mouse) g_es_over = g_es_inpan || st.my < (int)(18 * g_es_us * g_es_k + 0.5f);
    /* v1.06: hub closed -> game graphics settings closed too (they are shown alone, ESP_SOLO);
       v1.21: in single mode there is no hub (st.hub always 0) - there they close with the main window */
    g_es_hub = st.hub;
    {   int mainw = g_main_seen_n; g_main_seen_n = 0;   /* main window drawn last frame */
        if (st.hubmode ? !st.hub : !mainw) g_gmenu = 0; }
    es_lang(st.en);
    cfg.visible = g_es_seen; g_es_seen = 0;   /* v1.03: the menu is open while EmberSight draws its window */
    g_es_single = g_es_show && !st.hubmode;   /* v1.08 (hubmode exists from EmberSight 0.07 on, like ES_Show) */
}
/* inside a panel callback: mouse, scale and drag in EmberSight UI coordinates */
static void es_enter(ES_UI *u, int *sv)
{
    sv[0] = g_cx; sv[1] = g_cy; sv[2] = g_btn; sv[3] = g_mousemode; sv[4] = g_s;
    g_es_us = u->s; if (u->mx != -32768) { g_es_inpan_n = 1; if (u->mx > 20) g_es_k = (float)g_cx / u->mx; }   /* v1.13 */
    g_esui = u; g_cx = u->mx; g_cy = u->my; g_btn = u->btn; g_mousemode = u->mx != -32768; g_s = u->s; g_drag = u->drag; g_block = 0; g_es_bot = u->top;
    es_lang(u->en);
}
static void es_leave(ES_UI *u, int *sv)
{
    u->drag = g_drag; g_esui = 0;
    g_cx = sv[0]; g_cy = sv[1]; g_btn = sv[2]; g_mousemode = sv[3]; g_s = sv[4];
}
/* v1.09: fixed window height - the tallest content seen so far (in rows, kept in [Overlay]) is the height of every page,
   so the window no longer grows and shrinks when tabs or rows change */
static void es_fixh(ES_UI *u, int k, const char *key)
{
    static int hw[2], ld[2]; int r = 10 * u->s, b = u->y > g_es_bot ? u->y : g_es_bot, rows = (b - u->top + r - 1) / r;   /* v1.12: EmberSight also counts what was drawn below the cursor */
    if (!ld[k]) { hw[k] = GetPrivateProfileIntA("Overlay", key, 0, g_ini); if (hw[k] < 0 || hw[k] > 200) hw[k] = 0; ld[k] = 1; }
    if (rows > hw[k]) { hw[k] = rows; save_ini_int("Overlay", key, rows); }
    else u->y = u->top + hw[k] * r;
}
static int __stdcall gfx_panel(ES_UI *u, void *user)
{
    int sv[5];
    g_es_seen = 1; g_main_seen_n = 1;   /* v1.21 */
    es_enter(u, sv); ui(u->s); if (g_sub != 6) es_fixh(u, 0, "MenuRows3"); es_leave(u, sv);   /* debug page (DBG) keeps its own height */
    return ESP_SHOW | ESP_MOUSE;
}
static int __stdcall gfx_game_panel(ES_UI *u, void *user)
{
    int sv[5];
    if (!cfg.visible || !g_gmenu) return 0;
    if (u->close) { g_gmenu = 0; return 0; }
    g_es_seen = 1;   /* v1.06: shown alone (ESP_SOLO), the main window is hidden meanwhile but counts as open */
    scpy(g_gm_title, TR("GRAFIK-EINSTELLUNGEN DES SPIELS", "GAME GRAPHICS SETTINGS"));
    es_enter(u, sv);
    g_click = u->click && !g_drag;
    gfx_menu(u->s);
    if (!g_btn && g_drag) g_drag = 0;
    es_leave(u, sv);
    return ESP_SHOW | ESP_MOUSE | ESP_SOLO;   /* v1.06: EmberSight hides dimming, start bar and other windows */
}

/* ---- v1.06/v1.07: photo mode panel (EmberSight widget while photo mode is on, X hides it until the next photo mode):
 * time of day and day speed, colour correction with soft focus/tilt-shift, game speed, time-lapse.
 * Time object W = [App+0xA8]: +0x58 time of day (double s, day = 86400), +0x28 DayTimeSpeed (double);
 * G = [App+0x5C]: time speed of the main loop = [G+0x45D8] step x [G+0x392C] TimeSpeed (as in the trainer roar 0.51-0.58).
 * Entering photo mode saves time of day and DayTimeSpeed; while it is on DayTimeSpeed = saved x day factor (STOP holds
 * the time); leaving restores DayTimeSpeed, the time of day (switch RESTORE TIME) and game speed 100 %. ---- */
#define PDBL(p, o) (*(double *)((BYTE *)(p) + (o)))
static const short ph_dsp[] = { 0, 5, 10, 20, 50, 100, 250, 500, 1000, 2000, 5000, 10000 };   /* day factor x0.1 (like the trainer), 0 = STOP */
#define NDSP ((int)(sizeof(ph_dsp) / sizeof(ph_dsp[0])))
static int g_ph_hide, g_ph_dsp = 10, g_ph_gsp, g_ph_gheld, g_ph_save, g_ph_was, g_ph_reset = 1;
static double g_ph_t0, g_ph_ds0, g_ph_hold;   /* saved time / DayTimeSpeed, STOP time (v1.20: day speed measurement removed) */
static BYTE *g_ph_w0;
static char g_ph_title[24] = "FOTOMODUS";
static BYTE *ph_app(int off, int need)   /* [[0x65AF70]+off], readable for need bytes */
{
    BYTE *a, *p;
    if (!rd_ok((void *)0x65AF70, 4) || !(a = *(BYTE **)0x65AF70) || !rd_ok(a + off, 4) || !(p = *(BYTE **)(a + off)) || !rd_ok(p, need)) return 0;
    return p;
}
/* v1.26: network game guard ([Network] Guard, default 1, same as in the trainer and ScaleUp). The clock and the game speed
   would change on this PC only, which splits the worlds of the players, so photo mode and time-lapse leave them alone in a
   network game; camera, colors, effects and recording stay on. Session = holder [App+0x18]: +0 server, or +4 client that
   is connected (+0x84). Same test as IsNetGame 0x46A3C0 without its "world is running" part. */
static void net_tick(void)
{
    static int last; BYTE *h = g_guard ? ph_app(0x18, 8) : 0, *c; int n = 0;
    if (h) {
        if (*(DWORD *)h) n = 1;
        else if ((c = *(BYTE **)(h + 4)) && rd_ok(c + 0x84, 4) && *(DWORD *)(c + 0x84)) n = 2;
    }
    if (n != last) logw(n == 1 ? "Netzspiel (Host): Uhr und Spieltempo gesperrt" : n ? "Netzspiel (Client): Uhr und Spieltempo gesperrt" : "Netzspiel beendet: Uhr und Spieltempo wieder frei");
    g_netlock = last = n;
}
/* v1.22: time-lapse settings: recording time (real seconds), start time of day (0 = current, 1..48 = 00:00..23:30) and
   day/night speed (0 = STOP, -1 = NORMAL as the game, else real seconds per game day - the mod moves the clock itself,
   the game clock may stand still in photo mode) */
static const short tl_rec[] = { 10, 30, 60, 120, 300, 600 };
#define NTLR ((int)(sizeof(tl_rec) / sizeof(tl_rec[0])))
static const short tl_dayd[] = { 0, -1, 1440, 720, 300, 120, 60, 30, 15 };
#define NTLD ((int)(sizeof(tl_dayd) / sizeof(tl_dayd[0])))
static int g_tl_st, g_tl_dd = 5;
static const short tl_clip[] = { 5, 10, 15, 20, 30 };   /* clip length in seconds (20 frames/s GIF only, 30 frames/s with MP4) */
static const short tl_wid[] = { 320, 480, 640, 800, 960 };
static const short tl_vwid[] = { 640, 960, 1280, 1920, 2560, 0 };   /* v1.09: MP4 width, 0 = like the game window */
/* v1.09: output: bit 1 = GIF, bit 2 = MP4, bit 4 = H.265 (falls back to H.264 if Windows has no encoder) */
static const struct { const char *name; BYTE f; } tl_fmt[] = { { "GIF", 1 }, { "MP4 H.264", 2 }, { "MP4 H.265", 6 }, { "GIF + MP4 H.264", 3 }, { "GIF + MP4 H.265", 7 } };
#define NTLF ((int)(sizeof(tl_fmt) / sizeof(tl_fmt[0])))
#define TL_FPS (tl_fmt[g_tl_fi].f & 2 ? 30 : 20)
static int g_tl_on, g_tl_pre = 2, g_tl_ci = 1, g_tl_wi = 2, g_tl_png, g_tl_n, g_tl_total; static DWORD g_tl_t0, g_tl_ms; static char g_tl_name[64];
static int g_tl_fi = 1, g_tl_vi = 3, g_tl_init, g_tl_mp4, g_tl_fps = 20;   /* v1.09: format, MP4 width, files opened, MP4 open (2 = H.265), frames/s of this recording */
static void tl_finish(void);   /* GIF/MP4 writer, below shot_save */
static int g_tl_due, g_tl_bbfail;   /* v1.21: frame due for bb_grab in draw_overlay; back buffer grab failed (MSAA) -> prepared screenshot frames */
static int g_tl_day; static double g_tl_gt0;   /* v1.18: DAY/NIGHT recording; v1.20: time of day = g_tl_gt0 + one day * progress */
static int tl_dur_ms(int p) { return tl_rec[p] * 1000; }   /* real recording time in ms */
/* v1.27: camera path (functions above fc_tick). Points = x y z yaw pitch; g_cp_on: 1 path, 2 circle; g_cp_mode: 0 through the points,
   1 / 2 circle around the dragon to the left / right; g_cp_tl: runs together with the time-lapse */
#define CPMAX 12
static float g_cp[CPMAX][5]; static int g_cpn, g_cp_on, g_cp_mode, g_cp_du = 4, g_cp_loop, g_cp_ease = 1, g_cp_tl = 1, g_cp_key = 0x50 /*P*/;
static DWORD g_cp_el, g_cp_ms;
static const short cp_durs[] = { 5, 10, 15, 20, 30, 45, 60, 90, 120, 180, 300, 600 };
#define NCPD ((int)(sizeof(cp_durs) / sizeof(cp_durs[0])))
static void cp_load(void); static void cp_add(void); static void cp_del(int all); static void cp_start(DWORD ms); static void cp_stop(void);

/* v1.27: rainbow. The sky (Game+0x10) keeps the game's own rainbow at +0x60 (console command Cmd_Rainbow 0x58E270), drawn opposite the sun.
   Object: +0x10 alpha << 24, +0x20 age, +0x28 life (30 s: fades in 5 s, out 10 s). While it is switched on the age is held in the middle;
   strength = double at 0x6297A8 (17.85 = 7 % of 255), read only by the rainbow update 0x58E000. Stays until the free cam ends. */
static int g_rb; static const BYTE rb_pct[] = { 0, 7, 15, 25, 40, 60 };
#define NRB ((int)(sizeof(rb_pct) / sizeof(rb_pct[0])))
static void rb_strength(int pct)
{
    static int cur = 7; double *k = (double *)0x6297A8; DWORD op;
    if (pct == cur || !rd_ok(k, 8) || (cur == 7 && !(*k > 17.8 && *k < 17.9))) return;
    VirtualProtect(k, 8, 0x04, &op); *k = 2.55 * pct; VirtualProtect(k, 8, op, &op); cur = pct;
}
static void rb_tick(void)   /* every frame, main thread */
{
    static int was; int want = g_fc ? g_rb : 0; BYTE *sky, *o;
    if (!want && !was) return;
    sky = ph_app(0x44, 0x14); sky = sky ? *(BYTE **)(sky + 0x10) : 0;
    if (!sky || !rd_ok(sky + 0x60, 4)) { was = 0; rb_strength(7); return; }
    o = *(BYTE **)(sky + 0x60);
    if (want) {
        if (!o && rd_ok((void *)0x58E270, 4) && *(DWORD *)0x58E270 == 0x65AF70A1) { ((void (__cdecl *)(void))0x58E270)(); o = *(BYTE **)(sky + 0x60); logw("Regenbogen an"); }
        rb_strength(rb_pct[want]);
        if (o && rd_ok(o, 0x30)) { PDBL(o, 0x20) = 15.0; *(DWORD *)(o + 0x10) = (DWORD)(rb_pct[want] * 255 / 100) << 24; was = 1; }
    } else {
        if (o && rd_ok(o, 0x30)) { PDBL(o, 0x20) = PDBL(o, 0x28) + 1.0; *(DWORD *)(o + 0x10) = 0; }   /* older than its life: the game removes it */
        rb_strength(7); was = 0;
    }
}
static void tl_start(void)
{
    int d = tl_dur_ms(g_tl_pre); WORD t[8]; char b[120]; BYTE *w = ph_app(0xA8, 0x68);
    if (!w) { g_fcmsg = TR("ZEITRAFFER: NUR IM SPIEL", "TIME-LAPSE: IN GAME ONLY"); g_fcmsgt = 180; return; }
    if (g_tl_st && !g_netlock) { double tt = PDBL(w, 0x58); int day = (int)(tt / 86400.0); PDBL(w, 0x58) = (double)day * 86400.0 + (g_tl_st - 1) * 1800.0; }   /* v1.22: start time */
    g_tl_gt0 = g_ph_hold = PDBL(w, 0x58);
    g_tl_day = tl_dayd[g_tl_dd] > 0 && !g_netlock;   /* v1.22: the mod moves the clock (ph_tick); v1.26: not in a network game */
    g_ph_dsp = tl_dayd[g_tl_dd] < 0 || g_netlock ? 10 : 0;  /* NORMAL = game speed x1, STOP and mod-driven = hold */
    g_tl_fps = TL_FPS; g_tl_total = tl_clip[g_tl_ci] * g_tl_fps; g_tl_ms = (DWORD)d; g_tl_n = 0; g_tl_init = 0; g_tl_mp4 = 0; g_tl_t0 = GetTickCount();
    GetLocalTime(t);
    wsprintfA(g_tl_name, "timelapse_%04d%02d%02d_%02d%02d%02d", t[0], t[1], t[3], t[4], t[5], t[6]);
    g_tl_on = 1; g_tl_due = 0; g_tl_bbfail = 0;   /* v1.21 */
    wsprintfA(b, "Zeitraffer gestartet: %s, %d Bilder in %d s", g_tl_name, g_tl_total, d / 1000); logw(b);
    if (g_cp_tl && !g_cp_on && (g_cp_mode || g_cpn >= 2)) cp_start((DWORD)d);   /* v1.27: camera path over the whole recording */
}
static void ph_tick(void)   /* every frame */
{
    BYTE *w = ph_app(0xA8, 0x68), *G = ph_app(0x5C, 0x45DC); DWORD now = GetTickCount();
    {   static int pp, pf, pz;   /* v1.17: photo mode on/off or photo FOV/zoom changed -> projection again */
        if (pp != g_photo || (g_photo && (pf != g_ph_fov || pz != g_ph_zoom))) { pp = g_photo; pf = g_ph_fov; pz = g_ph_zoom; reapply_projection(); } }
    int dsok = g_ph_ds0 >= 0 && g_ph_ds0 < 1e6;
    { static int ld; if (!ld) { ld = 1; cp_load(); } }   /* v1.27 */
    net_tick();   /* v1.26 */
    if (g_photo && !g_ph_was) {   /* photo mode started: save */
        g_ph_w0 = w; g_ph_was = 1;
        if (w) { g_ph_t0 = g_ph_hold = PDBL(w, 0x58); g_ph_ds0 = PDBL(w, 0x28); }
    } else if (!g_photo && g_ph_was) {   /* photo mode ended: restore */
        if (g_tl_on) tl_finish();
        if (w && w == g_ph_w0) { if (dsok) PDBL(w, 0x28) = g_ph_ds0; if (g_ph_reset) PDBL(w, 0x58) = g_ph_t0; }
        g_ph_was = 0; g_ph_dsp = 10; g_ph_gsp = 0; g_ph_hide = 0;
    }
    if (g_netlock) { g_ph_w0 = 0; g_ph_dsp = 10; g_ph_gsp = 0; g_tl_day = 0; }   /* v1.26: nothing held, nothing restored: the game's own values stay */
    if (g_tl_on && g_tl_day && g_photo && w) {   /* v1.20/v1.22: the mod moves the time of day (one game day per tl_dayd real seconds) */
        g_ph_dsp = 0; g_ph_hold = g_tl_gt0 + (double)(now - g_tl_t0) / 1000.0 * 86400.0 / tl_dayd[g_tl_dd]; PDBL(w, 0x58) = g_ph_hold;
    }
    if (g_photo && w && w == g_ph_w0 && dsok) {
        PDBL(w, 0x28) = g_ph_ds0 * g_ph_dsp / 10.0;
        if (!g_ph_dsp) PDBL(w, 0x58) = g_ph_hold; else g_ph_hold = PDBL(w, 0x58);
    }
    if (G) { float ts = *(float *)(G + 0x392C);
        if (ts > 0.01f && ts < 100.0f) {
            if (g_photo && g_ph_gsp) { *(float *)(G + 0x45D8) = g_ph_gsp < 0 ? 0.0f : (float)g_ph_gsp / 100.0f / ts; g_ph_gheld = 1; }   /* 0 % = frozen like the game pause */
            else if (g_ph_gheld) { *(float *)(G + 0x45D8) = 1.0f / ts; g_ph_gheld = 0; }
        } }
    if (g_tl_on) {   /* next time-lapse frame due: prepared screenshot frames (overlays hidden), grabbed after Present (tl_frame) */
        if (!g_photo || g_tl_n >= g_tl_total) tl_finish();
        else if (!g_shot && !g_tl_due && now - g_tl_t0 >= (DWORD)((double)g_tl_ms * g_tl_n / g_tl_total)) { if (g_tl_bbfail) { g_shot = 2; g_shot_tl = 1; } else g_tl_due = 1; }   /* v1.21 */
    }
    if (!g_photo) g_ph_hide = 0;
}
/* v1.16: spirit level for tilt-shift: camera pitch in degrees (+ = looking down), from the view vector cam+0x54
   or the Free Cam pitch; 0 = no camera */
static BYTE *fc_cam(void); static float fc_atan2(float y, float x); static float g_fcpit;
static int ph_pitch(int *deg)
{
    BYTE *c; float dx, dy, dz, h, a;
    if (g_fc) a = -g_fcpit;
    else {
        if (!(c = fc_cam())) return 0;
        dx = *(float *)(c + 0x54); dy = *(float *)(c + 0x58); dz = *(float *)(c + 0x5C); h = fsqrt(dx * dx + dy * dy);
        if (!(h + (dz < 0 ? -dz : dz) > 0.0001f)) return 0;
        a = -fc_atan2(dz, h);
    }
    a *= 57.29578f; *deg = (int)(a < 0 ? a - 0.5f : a + 0.5f);
    return 1;
}
static void ph_level(ES_UI *u)   /* bar -30..90 degrees, green zone 30..60, marker = current pitch */
{
    char l[80]; int d, s = u->s, x = u->x, w = u->w, y, bh = 8 * s, i, mx, ok;
    if (!ph_pitch(&d)) { u->line(u, TR("WASSERWAAGE: KEINE KAMERA", "SPIRIT LEVEL: NO CAMERA"), 0xFF909090); return; }
    ok = d >= 30 && d <= 60;
    if (d > 0) wsprintfA(l, TR("BLICKWINKEL: %d GRAD NACH UNTEN", "VIEW ANGLE: %d DEGREES DOWN"), d);
    else if (d < 0) wsprintfA(l, TR("BLICKWINKEL: %d GRAD NACH OBEN", "VIEW ANGLE: %d DEGREES UP"), -d);
    else wsprintfA(l, TR("BLICKWINKEL: WAAGERECHT", "VIEW ANGLE: LEVEL"));
    if (ok) scat(l, "  - IDEAL");
    u->line(u, l, ok ? 0xFF60FF60 : 0xFFFFD060);
    y = u->y + s;
    u->rect(u, x, y, w, bh, 0xC0202020);
    u->rect(u, x + w * 60 / 120, y, w * 30 / 120, bh, 0xA0208030);                      /* 30..60 degrees */
    for (i = -30; i <= 90; i += 30) { int tx = x + w * (i + 30) / 120; char t[8];
        u->rect(u, tx - s / 2, y - s, s ? s : 1, bh + 2 * s, i ? 0xFF808080 : 0xFFE0E0E0);
        int tn = wsprintfA(t, "%d", i); u->text(u, tx - (i == 90 ? tn * 6 * s : i == -30 ? 0 : tn * 3 * s), y + bh + 2 * s, t, 0xFF909090); }
    mx = d < -30 ? -30 : d > 90 ? 90 : d; mx = x + w * (mx + 30) / 120;
    u->rect(u, mx - 3 * s, y - 2 * s, 6 * s, bh + 4 * s, ok ? 0xFF60FF60 : 0xFFFFB040);   /* the bubble */
    u->y = y + bh + 11 * s;
}
static int __stdcall gfx_photo_panel(ES_UI *u, void *user)
{
    static const short sp[] = { 0, -1, 10, 25, 50, 75, 100, 150, 200, 300, 500 };
    enum { NSP = (int)(sizeof(sp) / sizeof(sp[0])) };
    char l[96]; BYTE *w; int i, k, y0;
    if (!g_photo || g_ph_hide || (g_shot > 0 && !g_shot_menu)) return 0;
    if (u->close) { g_ph_hide = 1; return 0; }
    es_lang(u->en);
    scpy(g_ph_title, TR("FOTOMODUS", "PHOTO MODE"));
    {   /* v1.10: tabs, so the fixed panel height stays small */
        static const char *const tn[6] = { "SZENE", "FARBE", "TILT-SHIFT", "EFFEKTE", "ZEITRAFFER", "FAHRT" }, *const te[6] = { "SCENE", "COLOR", "TILT-SHIFT", "EFFECTS", "TIME-LAPSE", "PATH" };
        static const char *const hn[6] = { "TAGESZEIT, SPIELTEMPO, KAMERA UND REGENBOGEN", "FARBKORREKTUR, WEICHZEICHNER, FARBSTIL", "MINIATUR-EFFEKT: SCHARFER STREIFEN, DARUEBER UND DARUNTER UNSCHARF",
                                           "LEUCHTEN, FARBSAUM, FILMKORN, BILDFORMAT", "BILDFOLGE ALS GIF ODER MP4 AUFNEHMEN", "KAMERAFAHRT DURCH GESETZTE PUNKTE ODER IM KREIS UM DEN DRACHEN" };
        static const char *const he[6] = { "TIME OF DAY, GAME SPEED, CAMERA AND RAINBOW", "COLOR CORRECTION, SOFT FOCUS, COLOR STYLE", "MINIATURE EFFECT: SHARP BAND, BLURRED ABOVE AND BELOW",
                                           "GLOW, COLOR FRINGE, FILM GRAIN, FRAME FORMAT", "RECORD A FRAME SEQUENCE AS GIF OR MP4", "CAMERA MOVES THROUGH POINTS YOU SET OR IN A CIRCLE AROUND THE DRAGON" };
        g_ph_tab = u->tabs(u, u->en ? te : tn, u->en ? he : hn, 6, g_ph_tab);
        if (g_ph_tab < 0 || g_ph_tab > 5) g_ph_tab = 0;
    }
#define PHHELP(de, en) if (u->tooltip && u->mouse && u->hit(u, u->x, y0, u->w, u->y - y0)) u->tooltip(u, TR(de, en));
/* v1.26: shown instead of the clock and speed rows in a network game (g_netlock) */
#define PHNET { y0 = u->y; u->line(u, TR("NETZSPIEL: UHR UND TEMPO GESPERRT", "NETWORK GAME: CLOCK, SPEED LOCKED"), 0xFFFFC040); \
    PHHELP("UHRZEIT UND SPIELTEMPO GELTEN NUR AUF DIESEM PC, DIE WELTEN DER SPIELER WUERDEN AUSEINANDERLAUFEN. KAMERA, FARBEN, EFFEKTE UND AUFNAHME GEHEN WEITER.", \
           "TIME OF DAY AND GAME SPEED CHANGE ON THIS PC ONLY AND WOULD SPLIT THE WORLDS OF THE PLAYERS. CAMERA, COLORS, EFFECTS AND RECORDING STILL WORK.") }
#define PHCC(var, bit, fde, fen, val, n) wsprintfA(l, TR(fde, fen), (val)); y0 = u->y; i = u->slider(u, l, var, n); if (i != var) { var = i; g_ph_save |= bit; }
  if (g_ph_tab == 0) {
    u->section(u, TR("TAGESZEIT", "TIME OF DAY"));
    if (g_netlock) PHNET   /* v1.26 */
    else if ((w = ph_app(0xA8, 0x68))) {
        double t = PDBL(w, 0x58); int day = (int)(t / 86400.0), sec = (int)(t - (double)day * 86400.0);
        wsprintfA(l, TR("UHRZEIT %02d:%02d", "TIME %02d:%02d"), sec / 3600, sec / 60 % 60);
        k = sec / 1800; i = u->slider(u, l, k, 48);
        if (i != k) { PDBL(w, 0x58) = (double)day * 86400.0 + i * 1800.0; g_ph_hold = PDBL(w, 0x58); }
        for (k = 0, i = 0; i < NDSP; i++) if (ph_dsp[i] == g_ph_dsp) k = i;
        if (!g_ph_dsp) scpy(l, TR("TAGTEMPO: STOP", "DAY SPEED: STOP"));
        else if (g_ph_dsp % 10) wsprintfA(l, TR("TAGTEMPO: X%d.%d", "DAY SPEED: X%d.%d"), g_ph_dsp / 10, g_ph_dsp % 10);
        else wsprintfA(l, TR("TAGTEMPO: X%d", "DAY SPEED: X%d"), g_ph_dsp / 10);
        i = u->slider(u, l, k, NDSP);
        if (i != k && !g_tl_on) g_ph_dsp = ph_dsp[i];
        g_ph_reset = u->toggle(u, TR("UHRZEIT DANACH ZURUECK", "RESTORE TIME AFTERWARDS"), g_ph_reset);
    } else u->line(u, TR("NUR IM SPIEL", "IN GAME ONLY"), 0xFF909090);
    if (!g_netlock) {   /* v1.26 */
    u->section(u, TR("SPIELTEMPO", "GAME SPEED"));
    for (k = 0, i = 0; i < NSP; i++) if (sp[i] == g_ph_gsp) k = i;
    if (g_ph_gsp < 0) scpy(l, TR("TEMPO: 0 % (STOP)", "SPEED: 0 % (FROZEN)"));
    else if (g_ph_gsp) wsprintfA(l, TR("TEMPO: %d %%", "SPEED: %d %%"), g_ph_gsp);
    else scpy(l, TR("TEMPO: WIE IM SPIEL", "SPEED: AS IN GAME"));
    i = u->slider(u, l, k, NSP);
    if (i != k) g_ph_gsp = sp[i];
    }
    u->section(u, TR("KAMERA", "CAMERA"));   /* v1.17 */
    PHCC(g_ph_fov, 16384, "SICHTFELD (FOV): %d %%", "FIELD OF VIEW: %d %%", ph_fovp[g_ph_fov], NPHFOV)
    PHHELP("SICHTFELD NUR IM FOTOMODUS: KLEIN = ENGER AUSSCHNITT, GROSS = WEITWINKEL (STARKE PERSPEKTIVE). 100 % = WIE IM SPIEL OHNE FOV-REGLER.",
           "FIELD OF VIEW IN PHOTO MODE ONLY: SMALL = NARROW, LARGE = WIDE ANGLE (STRONG PERSPECTIVE). 100 % = GAME DEFAULT.")
    if (ph_zoom10[g_ph_zoom] % 10) wsprintfA(l, "ZOOM: X%d.%d", ph_zoom10[g_ph_zoom] / 10, ph_zoom10[g_ph_zoom] % 10); else wsprintfA(l, "ZOOM: X%d", ph_zoom10[g_ph_zoom] / 10);
    y0 = u->y; i = u->slider(u, l, g_ph_zoom, NPHZOOM); if (i != g_ph_zoom) { g_ph_zoom = i; g_ph_save |= 32768; }
    PHHELP("VERGROESSERT WIE EIN TELEOBJEKTIV (X1 = AUS). MIT ABSTAND UND ZOOM WIRKT DIE PERSPEKTIVE FLACHER - GUT FUER PORTRAITS DES DRACHEN.",
           "MAGNIFIES LIKE A TELE LENS (X1 = OFF). FROM A DISTANCE WITH ZOOM THE PERSPECTIVE LOOKS FLATTER - GOOD FOR DRAGON PORTRAITS.")
    if (g_ph_fov != 6 || g_ph_zoom) { y0 = u->y; if (u->button(u, TR("KAMERA ZURUECKSETZEN", "RESET CAMERA"))) { g_ph_fov = 6; g_ph_zoom = 0; g_ph_save |= 16384 | 32768; } }
    if (!cfg.horplus) u->line(u, TR("BRAUCHT BREITBILD-KORREKTUR (HOR+) AN", "NEEDS WIDESCREEN FIX (HOR+) ON"), 0xFFFF8060);
    u->section(u, TR("HIMMEL", "SKY"));   /* v1.27 */
    if (!g_rb) scpy(l, TR("REGENBOGEN: AUS", "RAINBOW: OFF")); else wsprintfA(l, TR("REGENBOGEN: %d %%", "RAINBOW: %d %%"), rb_pct[g_rb]);
    y0 = u->y; g_rb = u->slider(u, l, g_rb, NRB);
    PHHELP("DER REGENBOGEN DES SPIELS. ER STEHT IMMER GEGENUEBER DER SONNE - KAMERA MIT DER SONNE IM RUECKEN AUSRICHTEN. 7 % = SO BLASS WIE IM SPIEL. BLEIBT, BIS DIE FREE CAM ENDET. BRAUCHT DEN HIMMEL AN (GRAFIK-EINSTELLUNGEN).",
           "THE GAME'S OWN RAINBOW. IT IS ALWAYS OPPOSITE THE SUN - TURN THE CAMERA SO THAT THE SUN IS BEHIND YOU. 7 % = AS FAINT AS IN THE GAME. STAYS UNTIL FREE CAM ENDS. NEEDS THE SKY ON (GRAPHICS SETTINGS).")
  } else if (g_ph_tab == 1) {
    u->section(u, TR("FARBKORREKTUR", "COLOR CORRECTION"));
    i = u->toggle(u, TR("FARBKORREKTUR", "COLOR CORRECTION"), g_cc_on);
    if (i != g_cc_on) { g_cc_on = i; save_ini_int("Color", "Enabled", g_cc_on); }
    PHCC(g_cc_b, 1, "HELLIGKEIT: %d%%", "BRIGHTNESS: %d%%", (g_cc_b - 5) * 10, 11)
    PHCC(g_cc_c, 2, "KONTRAST: %d%%", "CONTRAST: %d%%", 50 + g_cc_c * 10, 11)
    PHCC(g_cc_w, 4, "FARBWAERME: %d", "WARMTH: %d", g_cc_w - 5, 11)
    PHCC(g_cc_v, 8, "VIGNETTE: %d%%", "VIGNETTE: %d%%", g_cc_v * 10, 11)
    PHCC(g_fx_blur, 16, "WEICHZEICHNER: %d", "SOFT FOCUS: %d", g_fx_blur, 11)
    PHHELP("ZEICHNET DAS GANZE BILD WEICH. WIRKT NUR MIT FARBKORREKTUR AN.", "SOFTENS THE WHOLE IMAGE. NEEDS COLOR CORRECTION ON.")
    u->section(u, TR("FARBSTIL", "COLOR STYLE"));
    PHCC(g_ph_style, 512, "STIL: %s", "STYLE: %s", TR(ph_sty[g_ph_style].de_, ph_sty[g_ph_style].en), NPHSTY)
    PHHELP("FERTIGER FARBLOOK FUER DAS FOTO: SCHWARZWEISS, SEPIA, KRAEFTIG, VERBLASST, KUEHL ODER GOLDEN. WIRKT AUCH OHNE FARBKORREKTUR.",
           "READY-MADE COLOR LOOK: BLACK + WHITE, SEPIA, VIVID, FADED, COOL OR GOLDEN. WORKS WITHOUT COLOR CORRECTION TOO.")
  } else if (g_ph_tab == 2) {
    static const struct { BYTE p, w, s, m; const char *de, *en; } tsp[] = { { 0, 0, 0, 0, "EIGENE", "CUSTOM" },
        { 6, 2, 7, 6, "MODELLBAU", "MODEL KIT" }, { 5, 3, 6, 5, "STADT VON OBEN", "CITY FROM ABOVE" }, { 8, 2, 6, 4, "VORDERGRUND", "FOREGROUND" },
        { 3, 2, 5, 4, "HORIZONT", "HORIZON" }, { 5, 5, 3, 2, "SANFT", "SOFT" }, { 6, 1, 10, 9, "EXTREM", "EXTREME" } };
    enum { NTSP = (int)(sizeof(tsp) / sizeof(tsp[0])) };
    u->section(u, TR("TILT-SHIFT (MINIATUR)", "TILT-SHIFT (MINIATURE)"));
    y0 = u->y; i = u->toggle(u, "TILT-SHIFT", g_fx_tilt);
    if (i != g_fx_tilt) { g_fx_tilt = i; save_ini_int("Color", "TiltShift", g_fx_tilt); if (i && !g_cc_on) { g_cc_on = 1; save_ini_int("Color", "Enabled", 1); } }
    PHHELP("LAESST DIE SZENE WIE EINE MODELLLANDSCHAFT WIRKEN: NUR EIN STREIFEN BLEIBT SCHARF.", "MAKES THE SCENE LOOK LIKE A MODEL: ONLY ONE BAND STAYS SHARP.")
    for (k = 0, i = 1; i < NTSP; i++) if (tsp[i].p == g_fx_tpos && tsp[i].w == g_fx_tw && tsp[i].s == g_fx_ts && tsp[i].m == g_fx_mini) k = i;
    wsprintfA(l, TR("VORLAGE: %s", "PRESET: %s"), TR(tsp[k].de, tsp[k].en));
    y0 = u->y; i = u->slider(u, l, k, NTSP);
    if (i != k && i) {
        g_fx_tpos = tsp[i].p; g_fx_tw = tsp[i].w; g_fx_ts = tsp[i].s; g_fx_mini = tsp[i].m; g_ph_save |= 32 | 64 | 128 | 256;
        if (!g_fx_tilt) { g_fx_tilt = 1; save_ini_int("Color", "TiltShift", 1); }
        if (!g_cc_on) { g_cc_on = 1; save_ini_int("Color", "Enabled", 1); }
    }
    PHHELP("FERTIGE EINSTELLUNGEN (SCHALTET TILT-SHIFT EIN). MODELLBAU = KLASSISCH, VORDERGRUND = MOTIV UNTEN, HORIZONT = MOTIV OBEN. DANACH MIT DEN REGLERN FEIN EINSTELLEN.",
           "READY-MADE SETTINGS (TURNS TILT-SHIFT ON). MODEL KIT = CLASSIC, FOREGROUND = SUBJECT LOW, HORIZON = SUBJECT HIGH. FINE-TUNE WITH THE SLIDERS AFTERWARDS.")
    if (g_fx_tilt) {
        PHCC(g_fx_tpos, 32, "FOKUS: %d%%", "FOCUS: %d%%", g_fx_tpos * 10, 11)
        PHHELP("HOEHE DES SCHARFEN STREIFENS (0% = OBEN, 100% = UNTEN). AUF DAS MOTIV LEGEN. DER STREIFEN WIRD 2 SEKUNDEN ORANGE ANGEZEIGT.",
               "HEIGHT OF THE SHARP BAND (0% = TOP, 100% = BOTTOM). PUT IT ON THE SUBJECT. THE BAND IS SHOWN IN ORANGE FOR 2 SECONDS.")
        PHCC(g_fx_tw, 64, "BREITE: %d", "WIDTH: %d", g_fx_tw, 11)
        PHHELP("WIE BREIT DER SCHARFE STREIFEN IST. SCHMAL = STAERKERER MINIATUR-EFFEKT.", "WIDTH OF THE SHARP BAND. NARROW = STRONGER MINIATURE EFFECT.")
        PHCC(g_fx_ts, 128, "STAERKE: %d", "STRENGTH: %d", g_fx_ts, 11)
        PHHELP("WIE STARK OBEN UND UNTEN VERWISCHT WIRD.", "HOW STRONG THE BLUR ABOVE AND BELOW IS.")
        PHCC(g_fx_mini, 256, "MINIATUR-LOOK: %d", "MINIATURE LOOK: %d", g_fx_mini, 11)
        PHHELP("KRAEFTIGERE FARBEN, MEHR KONTRAST UND DUNKLE RAENDER WIE BEI EINEM MODELLFOTO.", "STRONGER COLORS, MORE CONTRAST AND DARK EDGES LIKE A MODEL PHOTO.")
        if (!g_cc_on) u->line(u, TR("FARBKORREKTUR IST AUS - KEIN EFFEKT", "COLOR CORRECTION IS OFF - NO EFFECT"), 0xFFFF8060);
    }
    u->gap(u);
    y0 = u->y; ph_level(u);   /* v1.16 */
    PHHELP("WASSERWAAGE: ZEIGT, WIE STEIL DIE KAMERA NACH UNTEN SCHAUT (0 = WAAGERECHT, 90 = SENKRECHT VON OBEN). IM GRUENEN BEREICH (30-60 GRAD) WIRKT DER MINIATUR-EFFEKT AM BESTEN.",
           "SPIRIT LEVEL: SHOWS HOW STEEPLY THE CAMERA LOOKS DOWN (0 = LEVEL, 90 = STRAIGHT DOWN). IN THE GREEN ZONE (30-60 DEGREES) THE MINIATURE EFFECT WORKS BEST.")
    y0 = u->y; u->line(u, TR("? TIPPS FUER GUTE AUFNAHMEN", "? TIPS FOR GOOD SHOTS"), 0xFFE0A040);
    PHHELP("1. KAMERA HOCH UND SCHRAEG VON OBEN (30-60 GRAD), WENIG HIMMEL IM BILD. 2. FOKUS AUF DAS MOTIV LEGEN. 3. HELLES TAGESLICHT WIRKT AM BESTEN. "
           "4. VIDEO: ZEITRAFFER ODER SPIELTEMPO 200-500% - SCHNELLE KLEINE BEWEGUNGEN WIRKEN WIE SPIELZEUG. 5. NICHT MIT MSAA (KANTENGLAETTUNG).",
           "1. CAMERA HIGH, LOOKING DOWN AT 30-60 DEGREES, LITTLE SKY. 2. PUT THE FOCUS ON THE SUBJECT. 3. BRIGHT DAYLIGHT WORKS BEST. "
           "4. VIDEO: TIME-LAPSE OR GAME SPEED 200-500% - FAST SMALL MOVES LOOK LIKE TOYS. 5. NOT WITH MSAA (ANTI-ALIASING).")
  } else if (g_ph_tab == 3) {
    u->section(u, TR("EFFEKTE", "EFFECTS"));
    PHCC(g_ph_glow, 1024, "LEUCHTEN: %d", "GLOW: %d", g_ph_glow, 11)
    PHHELP("HELLE STELLEN (SONNE, FEUER, LICHTER) STRAHLEN WEICH AUS.", "BRIGHT AREAS (SUN, FIRE, LIGHTS) GLOW SOFTLY.")
    PHCC(g_ph_ca, 2048, "FARBSAUM: %d", "COLOR FRINGE: %d", g_ph_ca, 11)
    PHHELP("ROTE UND BLAUE SAEUME ZUM RAND HIN WIE BEI EINEM ALTEN OBJEKTIV.", "RED AND BLUE FRINGES TOWARDS THE EDGES LIKE AN OLD LENS.")
    PHCC(g_ph_grain, 4096, "FILMKORN: %d", "FILM GRAIN: %d", g_ph_grain, 11)
    PHHELP("BEWEGTES KORN WIE BEI ANALOGEM FILM.", "MOVING GRAIN LIKE ANALOG FILM.")
    PHCC(g_ph_bars, 8192, "BILDFORMAT: %s", "FRAME FORMAT: %s", g_ph_bars ? ph_fmt[g_ph_bars].name : TR("VOLLBILD", "FULL SCREEN"), NPHFMT)
    PHHELP("SCHWARZE BALKEN FUER EIN ANDERES SEITENVERHAELTNIS: KINO 2.39:1, QUADRAT 1:1, HOCHKANT 4:5 ODER 9:16. AUCH IN SCREENSHOTS UND ZEITRAFFER.",
           "BLACK BARS FOR ANOTHER ASPECT RATIO: CINEMA 2.39:1, SQUARE 1:1, PORTRAIT 4:5 OR 9:16. ALSO IN SCREENSHOTS AND TIME-LAPSES.")
    if (g_fx_fail && (g_ph_glow || g_ph_ca || g_ph_style)) u->line(u, TR("LEUCHTEN/FARBSAUM/FARBSTIL: NICHT MIT MSAA", "GLOW/FRINGE/STYLE: NOT WITH MSAA"), 0xFFFF8060);
  }
#undef PHCC
    if (g_fx_fail && g_ph_tab == 1) u->line(u, TR("WEICHZEICHNER/STIL: NICHT MIT MSAA", "SOFT FOCUS/STYLE: NOT WITH MSAA"), 0xFFFF8060);
    if (g_ph_save && !u->btn) {   /* store after the slider is released */
        if (g_ph_save & 1) save_ini_int("Color", "Brightness", (g_cc_b - 5) * 10);
        if (g_ph_save & 2) save_ini_int("Color", "Contrast", 50 + g_cc_c * 10);
        if (g_ph_save & 4) save_ini_int("Color", "Warmth", g_cc_w - 5);
        if (g_ph_save & 8) save_ini_int("Color", "Vignette", g_cc_v * 10);
        if (g_ph_save & 16) save_ini_int("Color", "Blur", g_fx_blur);
        if (g_ph_save & 32) save_ini_int("Color", "TiltFocus", g_fx_tpos);
        if (g_ph_save & 64) save_ini_int("Color", "TiltWidth", g_fx_tw);
        if (g_ph_save & 128) save_ini_int("Color", "TiltStrength", g_fx_ts);
        if (g_ph_save & 256) save_ini_int("Color", "Miniature", g_fx_mini);
        if (g_ph_save & 512) save_ini_int("Photo", "Style", g_ph_style);   /* v1.10 */
        if (g_ph_save & 1024) save_ini_int("Photo", "Glow", g_ph_glow);
        if (g_ph_save & 2048) save_ini_int("Photo", "Fringe", g_ph_ca);
        if (g_ph_save & 4096) save_ini_int("Photo", "Grain", g_ph_grain);
        if (g_ph_save & 8192) save_ini_int("Photo", "Format", g_ph_bars);
        if (g_ph_save & 16384) save_ini_int("Photo", "Fov", ph_fovp[g_ph_fov]);   /* v1.17 */
        if (g_ph_save & 32768) save_ini_int("Photo", "Zoom", ph_zoom10[g_ph_zoom]);
        if (g_ph_save & 65536) { save_ini_int("CamPath", "Mode", g_cp_mode); save_ini_int("CamPath", "Seconds", cp_durs[g_cp_du]); }   /* v1.27 */
        g_ph_save = 0;
    }
  if (g_ph_tab == 4) {
    if (!g_tl_on) {
        /* v1.24: grouped into numbered sections; the calculator now includes the video length */
        int rec = tl_rec[g_tl_pre], clip = tl_clip[g_tl_ci], f10; BYTE *w = ph_app(0xA8, 0x68);
        u->section(u, TR("1. AUFNAHME", "1. RECORDING"));
        if (rec < 60) wsprintfA(l, TR("AUFNAHMEDAUER: %d S ECHTZEIT", "RECORDING TIME: %d S REAL TIME"), rec);
        else wsprintfA(l, TR("AUFNAHMEDAUER: %d MIN ECHTZEIT", "RECORDING TIME: %d MIN REAL TIME"), rec / 60);
        y0 = u->y; g_tl_pre = u->slider(u, l, g_tl_pre, NTLR);
        PHHELP("WIE LANGE DU ECHT AUFNIMMST. SO LANGE LAEUFT DIE AUFNAHME, DANACH WIRD GESPEICHERT.", "HOW LONG YOU RECORD IN REAL TIME. AFTER THAT IT IS SAVED.")
        wsprintfA(l, TR("VIDEOLAENGE: %d S (%d BILDER)", "VIDEO LENGTH: %d S (%d FRAMES)"), clip, clip * TL_FPS);
        y0 = u->y; g_tl_ci = u->slider(u, l, g_tl_ci, (int)(sizeof(tl_clip) / sizeof(tl_clip[0])));
        PHHELP("WIE LANG DAS FERTIGE VIDEO IST. DIE AUFNAHME WIRD AUF DIESE LAENGE GERAFFT.", "HOW LONG THE FINISHED VIDEO IS. THE RECORDING IS SQUEEZED INTO THIS LENGTH.")
        rec = tl_rec[g_tl_pre]; clip = tl_clip[g_tl_ci]; f10 = rec * 10 / clip;
        if (f10 >= 10) wsprintfA(l, TR("= %d.%d-FACH SCHNELLER ALS ECHT", "= %d.%dX FASTER THAN REAL"), f10 / 10, f10 % 10);
        else scpy(l, TR("= ZEITLUPE (VIDEO LAENGER)", "= SLOW MOTION (VIDEO LONGER)"));
        u->line(u, l, 0xFF90C0FF);
        y0 = u->y; i = u->toggle(u, TR("MIT KAMERAFAHRT", "WITH CAMERA PATH"), g_cp_tl);   /* v1.27 */
        if (i != g_cp_tl) { g_cp_tl = i; save_ini_int("CamPath", "WithTimelapse", i); }
        PHHELP("DIE KAMERAFAHRT AUS DEM REITER FAHRT LAEUFT WAEHREND DER AUFNAHME MIT UND DAUERT GENAU SO LANGE. OHNE GESETZTE PUNKTE BLEIBT DIE KAMERA STEHEN.",
               "THE CAMERA PATH OF THE PATH TAB RUNS DURING THE RECORDING AND TAKES EXACTLY AS LONG. WITHOUT POINTS THE CAMERA STAYS WHERE IT IS.")

        if (g_netlock) {   /* v1.26 */
            u->section(u, TR("2./3. TAGESZEIT UND SPIEL", "2./3. TIME OF DAY AND GAME"));
            PHNET
        } else {
        u->section(u, TR("2. TAGESZEIT", "2. TIME OF DAY"));
        if (!g_tl_st) scpy(l, TR("STARTZEIT: AKTUELLE UHRZEIT", "START TIME: CURRENT TIME")); else wsprintfA(l, TR("STARTZEIT: %02d:%02d UHR", "START TIME: %02d:%02d"), (g_tl_st - 1) / 2, (g_tl_st - 1) % 2 * 30);
        y0 = u->y; g_tl_st = u->slider(u, l, g_tl_st, 49);
        PHHELP("UHRZEIT IM SPIEL, BEI DER DIE AUFNAHME BEGINNT. GANZ LINKS = SO WIE GERADE.", "GAME TIME AT WHICH THE RECORDING STARTS. FAR LEFT = AS IT IS NOW.")
        k = tl_dayd[g_tl_dd];
        if (!k) scpy(l, TR("TAG/NACHT: STOP (LICHT BLEIBT)", "DAY/NIGHT: STOP (LIGHT STAYS)"));
        else if (k < 0) scpy(l, TR("TAG/NACHT: NORMAL (WIE IM SPIEL)", "DAY/NIGHT: NORMAL (AS IN GAME)"));
        else if (k < 60) wsprintfA(l, TR("TAG/NACHT: 1 SPIELTAG IN %d S", "DAY/NIGHT: 1 GAME DAY IN %d S"), k);
        else wsprintfA(l, TR("TAG/NACHT: 1 SPIELTAG IN %d MIN", "DAY/NIGHT: 1 GAME DAY IN %d MIN"), k / 60);
        y0 = u->y; g_tl_dd = u->slider(u, l, g_tl_dd, NTLD);
        PHHELP("WIE SCHNELL DIE UHR WAEHREND DER AUFNAHME LAEUFT: WIE LANGE EIN GANZER SPIELTAG IN ECHTZEIT DAUERT. STOP = LICHT BLEIBT GLEICH, NORMAL = WIE IM SPIEL.",
               "HOW FAST THE CLOCK RUNS WHILE RECORDING: HOW LONG A WHOLE GAME DAY TAKES IN REAL TIME. STOP = LIGHT STAYS, NORMAL = AS IN GAME.")
        k = tl_dayd[g_tl_dd];
        if (k > 0) {
            int mins = (int)((double)rec * 1440.0 / k), s0 = -1;   /* game minutes covered by the whole recording */
            if (g_tl_st) s0 = (g_tl_st - 1) * 30; else if (w) s0 = (int)(PDBL(w, 0x58) / 60.0) % 1440;
            if (mins >= 1440) wsprintfA(l, TR("IM VIDEO: %d.%d SPIELTAGE", "IN THE VIDEO: %d.%d GAME DAYS"), mins / 1440, mins % 1440 * 10 / 1440);
            else if (s0 >= 0) { int e = (s0 + mins) % 1440;
                wsprintfA(l, TR("IM VIDEO: %02d:%02d BIS %02d:%02d UHR", "IN THE VIDEO: %02d:%02d TO %02d:%02d"), s0 / 60, s0 % 60, e / 60, e % 60); }
            else wsprintfA(l, TR("IM VIDEO: %d:%02d SPIELSTUNDEN", "IN THE VIDEO: %d:%02d GAME HOURS"), mins / 60, mins % 60);
            u->line(u, l, 0xFF90C0FF);
            if (mins > 0) { f10 = clip * 600 / mins;   /* video seconds per game hour, x10 */
                wsprintfA(l, TR("= 1 SPIELSTUNDE = %d.%d S VIDEO", "= 1 GAME HOUR = %d.%d S OF VIDEO"), f10 / 10, f10 % 10);
                u->line(u, l, 0xFF909090); }
        } else u->line(u, k ? TR("UHR LAEUFT NORMAL (KAUM SICHTBAR)", "CLOCK AS IN GAME (BARELY VISIBLE)") : TR("UHR STEHT, LICHT BLEIBT GLEICH", "CLOCK STOPPED, LIGHT STAYS"), 0xFF909090);

        u->section(u, TR("3. SPIEL", "3. GAME"));
        for (k = 0, i = 0; i < NSP; i++) if (sp[i] == g_ph_gsp) k = i;   /* v1.18: game speed here too (same value as SCENE) */
        if (g_ph_gsp < 0) scpy(l, TR("SPIELTEMPO: 0 % (STOP)", "GAME SPEED: 0 % (FROZEN)"));
        else if (g_ph_gsp) wsprintfA(l, TR("SPIELTEMPO: %d %%", "GAME SPEED: %d %%"), g_ph_gsp);
        else scpy(l, TR("SPIELTEMPO: WIE IM SPIEL", "GAME SPEED: AS IN GAME"));
        y0 = u->y; i = u->slider(u, l, k, NSP);
        if (i != k) g_ph_gsp = sp[i];
        PHHELP("WIE SCHNELL SICH FIGUREN, WASSER UND WOLKEN BEWEGEN. HAT MIT DER UHRZEIT NICHTS ZU TUN. GILT AUCH IM REITER SZENE.",
               "HOW FAST CHARACTERS, WATER AND CLOUDS MOVE. NOT RELATED TO THE CLOCK. SAME AS IN THE SCENE TAB.")
        }

        u->section(u, TR("4. DATEI", "4. FILE"));
        wsprintfA(l, TR("FORMAT: %s", "FORMAT: %s"), tl_fmt[g_tl_fi].name);   /* v1.09 */
        g_tl_fi = u->slider(u, l, g_tl_fi, NTLF);
        if (tl_fmt[g_tl_fi].f & 2) {
            if (tl_vwid[g_tl_vi]) wsprintfA(l, TR("MP4-BREITE: %d PIXEL", "MP4 WIDTH: %d PIXELS"), tl_vwid[g_tl_vi]);
            else scpy(l, TR("MP4-BREITE: WIE SPIELFENSTER", "MP4 WIDTH: LIKE GAME WINDOW"));
            g_tl_vi = u->slider(u, l, g_tl_vi, (int)(sizeof(tl_vwid) / sizeof(tl_vwid[0])));
        }
        if (tl_fmt[g_tl_fi].f & 1) {
            wsprintfA(l, TR("GIF-BREITE: %d PIXEL", "GIF WIDTH: %d PIXELS"), tl_wid[g_tl_wi]);
            g_tl_wi = u->slider(u, l, g_tl_wi, (int)(sizeof(tl_wid) / sizeof(tl_wid[0])));
        }
        g_tl_png = u->toggle(u, TR("AUCH PNG-EINZELBILDER (GROSS)", "ALSO PNG FRAMES (LARGE)"), g_tl_png);
        if (u->button(u, TR("ZEITRAFFER STARTEN", "START TIME-LAPSE"))) tl_start();
    } else {
        u->section(u, TR("ZEITRAFFER", "TIME-LAPSE"));
        DWORD el = GetTickCount() - g_tl_t0; int rest = el < g_tl_ms ? (int)(g_tl_ms - el) / 1000 : 0;
        if (rest < 0) wsprintfA(l, TR("AUFNAHME %d/%d", "RECORDING %d/%d"), g_tl_n, g_tl_total);
        else wsprintfA(l, TR("AUFNAHME %d/%d - NOCH %d:%02d", "RECORDING %d/%d - %d:%02d LEFT"), g_tl_n, g_tl_total, rest / 60, rest % 60);
        u->line(u, l, 0xFFFF7040);
        if (g_tl_init) { wsprintfA(l, "%s%s%s", tl_fmt[g_tl_fi].f & 1 ? "GIF" : "", (tl_fmt[g_tl_fi].f & 1) && g_tl_mp4 ? " + " : "",
                                   g_tl_mp4 == 2 ? "MP4 H.265" : g_tl_mp4 ? "MP4 H.264" : ""); u->line(u, l, 0xFF909090); }   /* v1.09: what is really written */
        if (u->button(u, TR("ZEITRAFFER BEENDEN + SPEICHERN", "STOP + SAVE TIME-LAPSE"))) tl_finish();
    }
  }
  if (g_ph_tab == 5) {   /* v1.27: camera path */
    static const char *const mn[2][3] = { { "DURCH DIE PUNKTE", "KREIS UM DRACHEN LINKS", "KREIS UM DRACHEN RECHTS" }, { "THROUGH THE POINTS", "CIRCLE DRAGON LEFT", "CIRCLE DRAGON RIGHT" } };
    char kn[24];
    u->section(u, TR("KAMERAFAHRT", "CAMERA PATH"));
    if (g_cp_on) {
        wsprintfA(l, TR("FAHRT LAEUFT: %d VON %d S", "RUNNING: %d OF %d S"), (int)(g_cp_el / 1000), (int)(g_cp_ms / 1000)); u->line(u, l, 0xFFFF7040);
        if (u->button(u, TR("FAHRT BEENDEN (ENTER)", "STOP (ENTER)"))) cp_stop();
    } else {
        wsprintfA(l, TR("ART: %s", "KIND: %s"), mn[u->en ? 1 : 0][g_cp_mode]);
        y0 = u->y; i = u->slider(u, l, g_cp_mode, 3); if (i != g_cp_mode) { g_cp_mode = i; g_ph_save |= 65536; }
        PHHELP("DURCH DIE PUNKTE: WEICHE FAHRT DURCH DIE UNTEN GESETZTEN KAMERAPUNKTE. KREIS: EINMAL UM DEN DRACHEN HERUM, ABSTAND UND HOEHE WIE DIE KAMERA GERADE STEHT.",
               "THROUGH THE POINTS: SMOOTH MOVE THROUGH THE CAMERA POINTS SET BELOW. CIRCLE: ONCE AROUND THE DRAGON, DISTANCE AND HEIGHT AS THE CAMERA IS NOW.")
        k = cp_durs[g_cp_du];
        if (k < 60) wsprintfA(l, TR("DAUER: %d S", "DURATION: %d S"), k); else wsprintfA(l, TR("DAUER: %d:%02d MIN", "DURATION: %d:%02d MIN"), k / 60, k % 60);
        y0 = u->y; i = u->slider(u, l, g_cp_du, NCPD); if (i != g_cp_du) { g_cp_du = i; g_ph_save |= 65536; }
        PHHELP("WIE LANGE EINE FAHRT DAUERT. MIT ZEITRAFFER GILT STATTDESSEN DIE AUFNAHMEDAUER.", "HOW LONG ONE RUN TAKES. WITH A TIME-LAPSE THE RECORDING TIME APPLIES INSTEAD.")
        y0 = u->y; i = u->toggle(u, TR("ENDLOS WIEDERHOLEN", "REPEAT ENDLESSLY"), g_cp_loop); if (i != g_cp_loop) { g_cp_loop = i; save_ini_int("CamPath", "Loop", i); }
        PHHELP("FAEHRT VOM LETZTEN PUNKT WIEDER ZUM ERSTEN UND IMMER WEITER, BIS DU ENTER DRUECKST.", "RETURNS FROM THE LAST POINT TO THE FIRST AND GOES ON UNTIL YOU PRESS ENTER.")
        y0 = u->y; i = u->toggle(u, TR("WEICH ANFAHREN + BREMSEN", "SOFT START AND STOP"), g_cp_ease); if (i != g_cp_ease) { g_cp_ease = i; save_ini_int("CamPath", "Soft", i); }
        PHHELP("DIE KAMERA WIRD AM ANFANG LANGSAM SCHNELLER UND AM ENDE LANGSAM LANGSAMER. NICHT BEI ENDLOS.", "THE CAMERA SPEEDS UP SLOWLY AT THE START AND SLOWS DOWN AT THE END. NOT WITH REPEAT.")
        if (!g_cp_mode) {
            vk_name(g_cp_key, kn, sizeof(kn));
            wsprintfA(l, TR("PUNKTE: %d VON %d", "POINTS: %d OF %d"), g_cpn, CPMAX); u->section(u, l);
            wsprintfA(l, TR("PUNKT HIER SETZEN (%s)", "SET POINT HERE (%s)"), kn);
            y0 = u->y; if (u->button(u, l)) cp_add();
            PHHELP("MERKT SICH ORT UND BLICKRICHTUNG DER KAMERA. AM EINFACHSTEN IN DER FREE CAM: HINFLIEGEN, TASTE DRUECKEN, WEITERFLIEGEN. GILT FUER DIE KARTE, AUF DER DU BIST, UND BLEIBT IN DER INI.",
                   "REMEMBERS PLACE AND VIEW OF THE CAMERA. EASIEST IN FREE CAM: FLY THERE, PRESS THE KEY, FLY ON. BELONGS TO THE MAP YOU ARE ON AND STAYS IN THE INI.")
            if (g_cpn && u->button(u, TR("LETZTEN PUNKT LOESCHEN", "REMOVE LAST POINT"))) cp_del(0);
            if (g_cpn && u->button(u, TR("ALLE PUNKTE LOESCHEN", "REMOVE ALL POINTS"))) cp_del(1);
        }
        u->gap(u);
        if (!g_cp_mode && g_cpn < 2) u->line(u, TR("MINDESTENS 2 PUNKTE NOETIG", "AT LEAST 2 POINTS NEEDED"), 0xFFFF8060);
        else { y0 = u->y; if (u->button(u, TR("FAHRT STARTEN (ENTER)", "START (ENTER)"))) cp_start(0);
            PHHELP("DIESES FENSTER VERSCHWINDET WAEHREND DER FAHRT. ENTER STARTET UND BEENDET SIE AUCH DIREKT IN DER FREE CAM. FUER EIN VIDEO: REITER ZEITRAFFER, MIT KAMERAFAHRT.",
                   "THIS WINDOW DISAPPEARS DURING THE RUN. ENTER ALSO STARTS AND STOPS IT DIRECTLY IN FREE CAM. FOR A VIDEO: TIME-LAPSE TAB, WITH CAMERA PATH.") }
    }
  }
#undef PHNET
#undef PHHELP
    es_fixh(u, 1, "PhotoRows2");  /* v1.09; v1.10 new key (tabs, smaller) */
    u->footer(u, TR("NUR IM FOTOMODUS AKTIV. X BLENDET AUS.", "ACTIVE IN PHOTO MODE ONLY. X HIDES."), 0);
    return ESP_SHOW | ESP_MOUSE;
}
static const ES_PANEL g_es_photo = { sizeof(ES_PANEL), "gfxphoto", g_ph_title, GFX_VNUM, gfx_photo_panel, 0, ESF_CLOSE, 34, 0, 0, 500 };

static char g_keyname[24];
/* v0.72: fixed English names for non-character keys (GetKeyNameText uses the Windows language,
   e.g. "Bild-nach-oben"); sc = scan code, ext = extended-key flag. 0 = use GetKeyNameText. */
static const char *key_en(int sc, int ext)
{
    static const struct { unsigned char sc, ext; const char *n; } t[] = {
        {0x01,0,"ESC"}, {0x0E,0,"BACKSPACE"}, {0x0F,0,"TAB"}, {0x1C,0,"ENTER"}, {0x1C,1,"NUM ENTER"},
        {0x1D,0,"CTRL"}, {0x1D,1,"RIGHT CTRL"}, {0x2A,0,"SHIFT"}, {0x36,0,"RIGHT SHIFT"}, {0x38,0,"ALT"},
        {0x38,1,"ALT GR"}, {0x39,0,"SPACE"}, {0x3A,0,"CAPS LOCK"}, {0x3B,0,"F1"}, {0x3C,0,"F2"}, {0x3D,0,"F3"},
        {0x3E,0,"F4"}, {0x3F,0,"F5"}, {0x40,0,"F6"}, {0x41,0,"F7"}, {0x42,0,"F8"}, {0x43,0,"F9"}, {0x44,0,"F10"},
        {0x57,0,"F11"}, {0x58,0,"F12"}, {0x45,0,"NUM LOCK"}, {0x45,1,"PAUSE"}, {0x46,0,"SCROLL LOCK"},
        {0x37,0,"NUM *"}, {0x37,1,"PRINT"}, {0x35,1,"NUM /"}, {0x4A,0,"NUM -"}, {0x4E,0,"NUM +"},
        {0x47,0,"NUM 7"}, {0x48,0,"NUM 8"}, {0x49,0,"NUM 9"}, {0x4B,0,"NUM 4"}, {0x4C,0,"NUM 5"}, {0x4D,0,"NUM 6"},
        {0x4F,0,"NUM 1"}, {0x50,0,"NUM 2"}, {0x51,0,"NUM 3"}, {0x52,0,"NUM 0"}, {0x53,0,"NUM DEL"},
        {0x47,1,"HOME"}, {0x48,1,"UP"}, {0x49,1,"PAGE UP"}, {0x4B,1,"LEFT"}, {0x4D,1,"RIGHT"}, {0x4F,1,"END"},
        {0x50,1,"DOWN"}, {0x51,1,"PAGE DOWN"}, {0x52,1,"INSERT"}, {0x53,1,"DELETE"},
        {0x5B,1,"LEFT WIN"}, {0x5C,1,"RIGHT WIN"}, {0x5D,1,"MENU"} };
    int i;
    for (i = 0; i < (int)(sizeof(t) / sizeof(t[0])); i++) if (t[i].sc == sc && t[i].ext == ext) return t[i].n;
    return 0;
}
static void key_text(int vk, char *out, int n)   /* v0.72: key name, English table when the menu is English */
{
    UINT sc = MapVirtualKeyA(vk, 0); long lp = (long)(sc << 16); const char *en; int ext = 0;
    if ((vk >= 0x21 && vk <= 0x28) || vk == 0x2D || vk == 0x2E || vk == 0x6F || vk == 0x5B || vk == 0x5C || vk == 0x5D) ext = 1;   /* extended keys */
    if (vk == 0x13) { sc = 0x45; ext = 1; }   /* Pause */
    if (ext) lp |= 1 << 24;
    if (g_lang && sc && (en = key_en((int)sc, ext))) { scpy(out, en); return; }   /* names <= 11 chars, buffers 24 */
    if (!sc || GetKeyNameTextA(lp, out, n) <= 0) wsprintfA(out, "VK %d", vk);
}
static void info_bar(int s)   /* top centre: mod active, key, FPS, ms/frame */
{
    char l[96]; int pad = 3 * s, w, x;
    if (!g_keyname[0]) key_text(cfg.key, g_keyname, sizeof(g_keyname));
    wsprintfA(l, TR("DRAGON GFX AKTIV   %s = MENUE   FPS %d.%d   %d.%d MS", "DRAGON GFX ACTIVE   %s = MENU   FPS %d.%d   %d.%d MS"), g_keyname, g_fps10 / 10, g_fps10 % 10, g_ms10 / 10, g_ms10 % 10);
    w = slen(l) * 6 * s + 2 * pad; x = (g_bbw - w) / 2;
    rect((float)x, 0, (float)w, (float)(7 * s + 2 * pad), 0x90000000);
    text(x + pad, pad, l, 0xFFE0C080);
}
static void vk_name(int vk, char *out, int n)   /* v0.48: key name (upper case) */
{
    int k;
    key_text(vk, out, n);
    for (k = 0; out[k]; k++) if (out[k] >= 'a' && out[k] <= 'z') out[k] -= 32;
}
static void ftg_draw(int s, int y)   /* v0.48: frame time graph at the top centre, 0-50 ms, lines at 8.3 / 16.7 / 33.3 ms */
{
    int i, bw = s > 1 ? s / 2 + 1 : 1, w = FTG_N * bw, h = 30 * s, x = (g_bbw - w) / 2, pad = 3 * s;
    float mx = 0, sum = 0; char l[64];
    rect((float)(x - pad), (float)y, (float)(w + 2 * pad), (float)(h + 2 * pad + 9 * s), 0x90000000);
    y += pad;
    rect((float)x, (float)(y + h - h * 8.33f / 50), (float)w, 1, 0x6040C040);
    rect((float)x, (float)(y + h - h * 16.7f / 50), (float)w, 1, 0x60C0C040);
    rect((float)x, (float)(y + h - h * 33.3f / 50), (float)w, 1, 0x60C04040);
    for (i = 0; i < FTG_N; i++) {
        float v = g_ftg[(g_ftg_i + i) % FTG_N], bh = v > 50 ? 50 : v; DWORD c = v < 17.5f ? 0xFF40C040 : v < 34 ? 0xFFE0C040 : 0xFFE04040;
        if (v > mx) mx = v; sum += v;
        if (bh > 0) rect((float)(x + i * bw), (float)(y + h - h * bh / 50), (float)bw, h * bh / 50, c);
    }
    wsprintfA(l, TR("BILDZEIT  AVG %d.%d MS  MAX %d.%d MS  (LINIEN 8 / 17 / 33 MS)", "FRAME TIME  AVG %d.%d MS  MAX %d.%d MS  (LINES 8 / 17 / 33 MS)"),
              (int)(sum / FTG_N), (int)(sum / FTG_N * 10) % 10, (int)mx, (int)(mx * 10) % 10);
    text(x, y + h + 2 * s, l, 0xFFC0C0C0);
}
static void mouse_catch(void)   /* keep the mouse cursor inside the game window while it is in the foreground */
{
    static int clipped; DWORD pid = 0; long r[4];
    HWND fg = GetForegroundWindow();
    GetWindowThreadProcessId(fg, &pid);
    if (cfg.mcatch && g_hwnd && pid == GetCurrentProcessId() && GetClientRect(g_hwnd, r)) {
        ClientToScreen(g_hwnd, r); ClientToScreen(g_hwnd, r + 2);
        ClipCursor(r); clipped = 1;
    } else if (clipped) { ClipCursor(0); clipped = 0; }
}

/* ---- v0.59: Free Cam (from trainer v0.53/v0.54). Camera cam = [App+0x34] (0x46C382, size 0x798): +0x48 pos, +0x54 view vector,
 * +0x18..+0x40 inputs/turn rates, +0x90..+0x98 speed, +0x660 Collision, +0x662 AbsolutelyFree (switch 0x43B720 -> free path 0x4369F0,
 * view there from angles +0x9C pitch (+ = down) / +0xA0 yaw, 0x4AEBC0). The mod keeps its own pos/angles and writes them every frame;
 * game keyboard and mouse are blocked meanwhile via the DInput hooks (g_fc). Axes: Z up, right = (sin yaw, -cos yaw, 0). ---- */
static float fc_sin(float x) { float r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static float fc_cos(float x) { float r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
static float fc_atan2(float y, float x) { float r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static BYTE *g_fccam; static int g_fccol, g_fcfree, g_fchud; static float g_fcp[3], g_fcyaw, g_fcpit, g_fclen = 1.0f, g_fcspd = 60.0f; static DWORD g_fct;
static const char *g_fcmsg; static int g_fcmsgt;
static BYTE *fc_cam(void)
{
    BYTE *a, *c;
    if (!rd_ok((void *)0x65AF70, 4) || !(a = *(BYTE **)0x65AF70) || !rd_ok(a + 0x34, 4) || !(c = *(BYTE **)(a + 0x34)) || !rd_ok(c, 0x798)) return 0;
    return c;
}
static void fc_set(int on)
{
    BYTE *c = fc_cam(); float pp[3];
    if (on && !g_fc) {
        float dx, dy, dz, l; int i;
        di_outer();   /* v0.61 */
        if (!c || !player_pos(pp)) { g_fcmsg = TR("FREE CAM: NUR IM SPIEL", "FREE CAM: IN GAME ONLY"); g_fcmsgt = 180; return; }
        for (i = 0; i < 3; i++) g_fcp[i] = *(float *)(c + 0x48 + 4 * i);
        dx = *(float *)(c + 0x54); dy = *(float *)(c + 0x58); dz = *(float *)(c + 0x5C); l = fsqrt(dx * dx + dy * dy + dz * dz);
        if (!(l > 0.001f && l < 100000.0f)) { dx = 1; dy = dz = 0; l = 1; }
        g_fclen = l; dx /= l; dy /= l; dz /= l;
        g_fcyaw = fc_atan2(dy, dx); g_fcpit = fc_atan2(dz, fsqrt(dx * dx + dy * dy));
        g_fccam = c; g_fccol = c[0x660]; g_fcfree = c[0x662];
        c[0x662] = 1; c[0x660] = 0;
        if (g_mouse) { int vi = vt_idx(g_mouse); DIMOUSE ms; if (vi >= 0) { ((PFN_v)VT(g_mouse)[7])(g_mouse); g_divt[vi].st(g_mouse, sizeof(ms), &ms); } }
        g_fc = 1; g_fct = GetTickCount(); g_fchud = 400; logw("Free Cam an");
    } else if (!on && g_fc) {
        if (c && c == g_fccam) { c[0x662] = (BYTE)g_fcfree; c[0x660] = (BYTE)g_fccol; }
        g_fc = 0; g_fccam = 0; g_fchud = 0; g_photo = 0; g_cp_on = 0; logw("Free Cam aus");
    }
}
/* v0.82: position memory. [FreeCam] Pos1..Pos3 = "x y z yaw pitch" as integers (pos * 100, angles * 100000),
   so the same view can be restored after a game restart (screenshot comparisons). */

static const char *fc_num(const char *p, int *v)
{
    int neg = 0, n = 0, any = 0;
    while (*p == ' ') p++;
    if (*p == '-') { neg = 1; p++; }
    while (*p >= '0' && *p <= '9') { n = n * 10 + (*p++ - '0'); any = 1; }
    *v = neg ? -n : n;
    return any ? p : 0;
}
static int fc_slot_read(int slot, int v[5])
{
    char key[8], buf[96]; const char *p = buf; int i;
    wsprintfA(key, "Pos%d", slot);
    GetPrivateProfileStringA("FreeCam", key, "", buf, sizeof(buf), g_ini);
    for (i = 0; i < 5; i++) if (!(p = fc_num(p, &v[i]))) return 0;
    return 1;
}
static void fc_slot_save(int slot)
{
    char key[8], buf[96];
    if (!g_fc) { g_fcmsg = TR("ERST FREE CAM EINSCHALTEN", "TURN ON FREE CAM FIRST"); g_fcmsgt = 180; return; }
    wsprintfA(key, "Pos%d", slot);
    wsprintfA(buf, "%d %d %d %d %d", (int)(g_fcp[0] * 100.0f), (int)(g_fcp[1] * 100.0f), (int)(g_fcp[2] * 100.0f),
              (int)(g_fcyaw * 100000.0f), (int)(g_fcpit * 100000.0f));
    WritePrivateProfileStringA("FreeCam", key, buf, g_ini);
    g_fcmsg = TR("POSITION GESPEICHERT", "POSITION SAVED"); g_fcmsgt = 120; logw("Free Cam Position gespeichert");
}
static void fc_slot_load(int slot)
{
    int v[5], i;
    if (!fc_slot_read(slot, v)) { g_fcmsg = TR("POSITION IST LEER", "POSITION IS EMPTY"); g_fcmsgt = 120; return; }
    if (!g_fc) fc_set(1);   /* turns Free Cam on (in game only) */
    if (!g_fc || g_cp_on) return;
    for (i = 0; i < 3; i++) g_fcp[i] = (float)v[i] / 100.0f;
    g_fcyaw = (float)v[3] / 100000.0f; g_fcpit = (float)v[4] / 100000.0f;
    g_fchud = 0; g_fcmsg = TR("POSITION GELADEN", "POSITION LOADED"); g_fcmsgt = 120;
}
static int fc_k(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

/* ---- v1.27: camera path: the free cam moves by itself, either smoothly through up to 12 points (cubic Hermite curve, time in proportion to
   distance and turning) or in a circle around the dragon. cp_step writes g_fcp/g_fcyaw/g_fcpit every frame (photo mode is on meanwhile, so
   HUD and input rest). Points: [CamPath] P1..P12, same format as [FreeCam] Pos1. Free cam keys: P = set point, Backspace = remove, Enter = run/stop. ---- */
static float g_cp_c[5], g_cp_m[3]; static int g_cp_tlrun, g_cp_fc, g_cp_hide0; static char g_cpmsg[64];   /* circle: radius, height, angle, yaw and pitch offset; centre */
static void cp_say(const char *s) { scpy(g_cpmsg, s); g_fcmsg = g_cpmsg; g_fcmsgt = 120; }
static float cp_wrap(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
static void cp_load(void)
{
    char key[8], buf[96]; int v[5], i, k, n = GetPrivateProfileIntA("CamPath", "Points", 0, g_ini), d = GetPrivateProfileIntA("CamPath", "Seconds", 30, g_ini);
    g_cp_mode = GetPrivateProfileIntA("CamPath", "Mode", 0, g_ini); if (g_cp_mode < 0 || g_cp_mode > 2) g_cp_mode = 0;
    for (i = 0; i < NCPD; i++) if (cp_durs[i] == d) g_cp_du = i;
    g_cp_loop = GetPrivateProfileIntA("CamPath", "Loop", 0, g_ini) ? 1 : 0; g_cp_ease = GetPrivateProfileIntA("CamPath", "Soft", 1, g_ini) ? 1 : 0;
    g_cp_tl = GetPrivateProfileIntA("CamPath", "WithTimelapse", 1, g_ini) ? 1 : 0; g_cp_key = GetPrivateProfileIntA("CamPath", "PointKey", 0x50 /*P*/, g_ini);
    for (g_cpn = 0; g_cpn < n && g_cpn < CPMAX; g_cpn++) {
        const char *p = buf;
        wsprintfA(key, "P%d", g_cpn + 1); GetPrivateProfileStringA("CamPath", key, "", buf, sizeof(buf), g_ini);
        for (i = 0; i < 5 && p; i++) p = fc_num(p, &v[i]);
        if (!p) break;
        for (k = 0; k < 5; k++) g_cp[g_cpn][k] = (float)v[k] / (k < 3 ? 100.0f : 100000.0f);
    }
}
static void cp_add(void)
{
    char key[8], buf[96]; float *p;
    if (g_cp_on) return;
    if (!g_fc) { cp_say(TR("ERST FREE CAM EINSCHALTEN", "TURN ON FREE CAM FIRST")); return; }
    if (g_cpn >= CPMAX) { cp_say(TR("KAMERAFAHRT: ALLE PUNKTE BELEGT", "CAMERA PATH: ALL POINTS USED")); return; }
    p = g_cp[g_cpn++]; p[0] = g_fcp[0]; p[1] = g_fcp[1]; p[2] = g_fcp[2]; p[3] = g_fcyaw; p[4] = g_fcpit;
    wsprintfA(key, "P%d", g_cpn);
    wsprintfA(buf, "%d %d %d %d %d", (int)(p[0] * 100.0f), (int)(p[1] * 100.0f), (int)(p[2] * 100.0f), (int)(p[3] * 100000.0f), (int)(p[4] * 100000.0f));
    WritePrivateProfileStringA("CamPath", key, buf, g_ini); save_ini_int("CamPath", "Points", g_cpn);
    wsprintfA(buf, TR("KAMERAFAHRT: PUNKT %d GESETZT", "CAMERA PATH: POINT %d SET"), g_cpn); cp_say(buf);
}
static void cp_del(int all)
{
    char key[8], buf[64];
    if (g_cp_on || !g_cpn) return;
    do { wsprintfA(key, "P%d", g_cpn); WritePrivateProfileStringA("CamPath", key, 0, g_ini); g_cpn--; } while (all && g_cpn);
    save_ini_int("CamPath", "Points", g_cpn);
    wsprintfA(buf, TR("KAMERAFAHRT: NOCH %d PUNKTE", "CAMERA PATH: %d POINTS LEFT"), g_cpn); cp_say(buf);
}
static void cp_start(DWORD ms)   /* ms = 0: duration of the slider, else running with the time-lapse */
{
    float pp[3];
    if (g_cp_on) return;
    if (!g_fc || !player_pos(pp)) { cp_say(TR("ERST FREE CAM EINSCHALTEN", "TURN ON FREE CAM FIRST")); return; }
    if (!g_cp_mode && g_cpn < 2) { cp_say(TR("KAMERAFAHRT: ERST 2 PUNKTE SETZEN", "CAMERA PATH: SET 2 POINTS FIRST")); return; }
    if (g_cp_mode) {
        float dx = g_fcp[0] - pp[0], dy = g_fcp[1] - pp[1], r = fsqrt(dx * dx + dy * dy);
        if (r < 5.0f) { r = 5.0f; dx = -fc_cos(g_fcyaw); dy = -fc_sin(g_fcyaw); }   /* camera above the dragon */
        g_cp_c[0] = r; g_cp_c[1] = g_fcp[2] - pp[2]; g_cp_c[2] = fc_atan2(dy, dx);
        g_cp_c[3] = cp_wrap(g_fcyaw - fc_atan2(-dy, -dx)); g_cp_c[4] = g_fcpit - fc_atan2(-g_cp_c[1], r);
        if (g_cp_c[3] > 0.6f || g_cp_c[3] < -0.6f || g_cp_c[4] > 0.6f || g_cp_c[4] < -0.6f) g_cp_c[3] = g_cp_c[4] = 0;   /* dragon not in view: aim at it */
        memcpy(g_cp_m, pp, 12);
    }
    g_cp_ms = ms ? ms : (DWORD)cp_durs[g_cp_du] * 1000; g_cp_el = 0; g_cp_tlrun = ms != 0;
    g_cp_fc = !g_photo; g_cp_hide0 = g_ph_hide; g_photo = 1; if (!ms) g_ph_hide = 1;   /* clean picture: photo mode, panel hidden */
    g_cp_on = g_cp_mode ? 2 : 1; g_fchud = 0; g_fcmsgt = 0;
    logw(g_cp_mode ? "Kamerafahrt: Kreis gestartet" : "Kamerafahrt gestartet");
}
static void cp_stop(void)
{
    if (!g_cp_on) return;
    g_cp_on = 0; g_ph_hide = g_cp_hide0; if (g_cp_fc) g_photo = 0;
    logw("Kamerafahrt beendet");
}
static float cp_soft(float t)   /* constant speed with ramps of 15 % at both ends, 0..1 -> 0..1 */
{
    const float r = 0.15f, v = 1.0f / (1.0f - 0.15f);
    if (t < r) return v * t * t / (2 * r);
    if (t > 1 - r) { t = 1 - t; return 1 - v * t * t / (2 * r); }
    return v * (t - r * 0.5f);
}
static void cp_path(float t)   /* t = 0..1 over the whole path */
{
    float p[CPMAX + 1][5], d[CPMAX][5], w[CPMAX], o[5], sum = 0, u, u2, u3; int n = g_cpn, ns = g_cp_loop ? n : n - 1, i, k, a, b;
    for (i = 0; i <= ns; i++) for (k = 0; k < 5; k++) p[i][k] = g_cp[i % n][k];
    for (i = 1; i <= ns; i++) p[i][3] = p[i - 1][3] + cp_wrap(p[i][3] - p[i - 1][3]);   /* turn the shorter way */
    for (i = 0; i < ns; i++) {
        float q = 0, r;
        for (k = 0; k < 3; k++) { r = p[i + 1][k] - p[i][k]; q += r * r; }
        r = p[i + 1][3] - p[i][3]; u = p[i + 1][4] - p[i][4];
        w[i] = fsqrt(q) + 40.0f * fsqrt(r * r + u * u) + 0.01f; sum += w[i];
        for (k = 0; k < 5; k++) d[i][k] = (p[i + 1][k] - p[i][k]) / w[i];
    }
    t *= sum;
    for (i = 0; i < ns - 1 && t > w[i]; i++) t -= w[i];
    u = t / w[i]; if (u < 0) u = 0; if (u > 1) u = 1; u2 = u * u; u3 = u2 * u;
    a = i > 0 ? i - 1 : g_cp_loop ? ns - 1 : -1; b = i < ns - 1 ? i + 1 : g_cp_loop ? 0 : -1;   /* neighbour segments */
    for (k = 0; k < 5; k++) {
        float m0 = a < 0 ? d[i][k] : (d[a][k] * w[i] + d[i][k] * w[a]) / (w[a] + w[i]), m1 = b < 0 ? d[i][k] : (d[i][k] * w[b] + d[b][k] * w[i]) / (w[i] + w[b]);
        o[k] = (2 * u3 - 3 * u2 + 1) * p[i][k] + (u3 - 2 * u2 + u) * w[i] * m0 + (3 * u2 - 2 * u3) * p[i + 1][k] + (u3 - u2) * w[i] * m1;
    }
    g_fcp[0] = o[0]; g_fcp[1] = o[1]; g_fcp[2] = o[2]; g_fcyaw = cp_wrap(o[3]); g_fcpit = o[4] > 1.55f ? 1.55f : o[4] < -1.55f ? -1.55f : o[4];
}
static void cp_step(DWORD ms, const float *pp)   /* from fc_tick, every frame while running */
{
    float t; int end = 0, i;
    if (!g_photo || (g_cp_tlrun && !g_tl_on)) { cp_stop(); return; }   /* photo key pressed, time-lapse finished */
    if (g_cp_tlrun) g_cp_el = GetTickCount() - g_tl_t0; else if (!g_es_hub) g_cp_el += ms;   /* rests while the hub is open */
    if (g_cp_el >= g_cp_ms) { if (g_cp_loop && !g_cp_tlrun) g_cp_el %= g_cp_ms; else { g_cp_el = g_cp_ms; end = !g_cp_tlrun; } }
    t = (float)((double)g_cp_el / (double)g_cp_ms);
    if (g_cp_ease && !g_cp_loop) t = cp_soft(t);
    if (g_cp_on == 1) { if (g_cpn < 2) { cp_stop(); return; } cp_path(t); }
    else {
        float k = (float)ms * 0.005f, a = g_cp_c[2] + (g_cp_mode == 2 ? 6.2831853f : -6.2831853f) * t, dx, dy;
        if (k > 1) k = 1;
        for (i = 0; i < 3; i++) g_cp_m[i] += (pp[i] - g_cp_m[i]) * k;   /* follows the dragon softly */
        dx = g_cp_c[0] * fc_cos(a); dy = g_cp_c[0] * fc_sin(a);
        g_fcp[0] = g_cp_m[0] + dx; g_fcp[1] = g_cp_m[1] + dy; g_fcp[2] = g_cp_m[2] + g_cp_c[1];
        g_fcyaw = cp_wrap(fc_atan2(-dy, -dx) + g_cp_c[3]); g_fcpit = fc_atan2(-g_cp_c[1], g_cp_c[0]) + g_cp_c[4];
        if (g_fcpit > 1.55f) g_fcpit = 1.55f; if (g_fcpit < -1.55f) g_fcpit = -1.55f;
    }
    if (end) cp_stop();
}
static void cp_keys(int on)   /* free cam keys: set point, remove point, run/stop */
{
    static BYTE kd[3]; int i;
    for (i = 0; i < 3; i++) {
        int vk = i == 0 ? g_cp_key : i == 1 ? 0x08 : 0x0D, d = vk > 0 && fc_k(vk);
        if (on && d && !kd[i] && vk != g_photokey && vk != g_fckey && vk != g_hudkey && vk != g_shotkey && vk != cfg.key) {
            if (i == 0) cp_add(); else if (i == 1) cp_del(0); else if (g_cp_on) cp_stop(); else cp_start(0); }
        kd[i] = (BYTE)d;
    }
}
static void fc_tick(void)
{
    BYTE *c; DWORD t = GetTickCount(), pid = 0; float dt = (float)(t - g_fct) / 1000.0f, cy, sy, cp, sp, f[3], mv[3] = { 0, 0, 0 }, sp2, pp[3]; int i, vi, fg;
    DWORD ms = t - g_fct;
    if (g_fcmsgt > 0) g_fcmsgt--;
    if (!g_fc) return;
    g_fct = t; if (dt > 0.1f) dt = 0.1f; if (dt < 0) dt = 0;
    c = fc_cam();
    if (!c || c != g_fccam || !player_pos(pp)) { fc_set(0); return; }
    GetWindowThreadProcessId(GetForegroundWindow(), &pid); fg = pid == GetCurrentProcessId();
    cp_keys(fg && !cfg.visible && !g_keycap && !g_es_hub);   /* v1.27 */
    if (g_cp_on) cp_step(ms, pp);
    if ((g_photo || g_es_hub || g_mousemode) && g_mouse && (vi = vt_idx(g_mouse)) >= 0) {   /* v0.79: photo mode -> camera frozen, discard mouse movement; v1.06: also while EmberSight has the mouse (hub, trainer) */
        DIMOUSE ms; ((PFN_v)VT(g_mouse)[7])(g_mouse); g_divt[vi].st(g_mouse, sizeof(ms), &ms); }
    if (fg && !cfg.visible && !g_keycap && !g_photo && !g_es_hub && !g_mousemode) {
        if (g_mouse && (vi = vt_idx(g_mouse)) >= 0) { DIMOUSE ms; float k = 0.0025f;
            ((PFN_v)VT(g_mouse)[7])(g_mouse);
            if (g_divt[vi].st(g_mouse, sizeof(ms), &ms) >= 0) {
                g_fcyaw -= (float)ms.x * k; g_fcpit -= (float)ms.y * k;
                if (ms.z) { g_fcspd = ms.z > 0 ? g_fcspd * 1.25f : g_fcspd / 1.25f; if (g_fcspd < 2.0f) g_fcspd = 2.0f; if (g_fcspd > 5000.0f) g_fcspd = 5000.0f; g_fchud = 120; }
            } }
        if (g_fcpit > 1.55f) g_fcpit = 1.55f; if (g_fcpit < -1.55f) g_fcpit = -1.55f;
        if (g_fcyaw > 3.14159265f) g_fcyaw -= 6.2831853f; if (g_fcyaw < -3.14159265f) g_fcyaw += 6.2831853f;
        cy = fc_cos(g_fcyaw); sy = fc_sin(g_fcyaw); cp = fc_cos(g_fcpit); sp = fc_sin(g_fcpit);
        f[0] = cp * cy; f[1] = cp * sy; f[2] = sp;
        { float fw = (float)(fc_k('W') - fc_k('S')), rt = (float)(fc_k('D') - fc_k('A')), up = (float)((fc_k('E') | fc_k(0x20)) - (fc_k('Q') | fc_k(0x11)));
          for (i = 0; i < 3; i++) mv[i] = f[i] * fw; mv[0] += sy * rt; mv[1] -= cy * rt; mv[2] += up; }
        sp2 = g_fcspd * dt * (fc_k(0x10) ? 4.0f : 1.0f);
        for (i = 0; i < 3; i++) g_fcp[i] += mv[i] * sp2;
    } else { cy = fc_cos(g_fcyaw); sy = fc_sin(g_fcyaw); cp = fc_cos(g_fcpit); sp = fc_sin(g_fcpit); f[0] = cp * cy; f[1] = cp * sy; f[2] = sp; }
    for (i = 0; i < 3; i++) { *(float *)(c + 0x48 + 4 * i) = g_fcp[i]; *(float *)(c + 0x54 + 4 * i) = f[i] * g_fclen; *(float *)(c + 0x90 + 4 * i) = 0; }
    for (i = 0x18; i <= 0x40; i += 4) *(float *)(c + i) = 0;   /* inputs + turn rates */
    *(float *)(c + 0x9C) = -g_fcpit; *(float *)(c + 0xA0) = g_fcyaw;
    if (g_fchud > 0) g_fchud--;
}
static void fc_hud(int s)   /* short hint at the top (menu closed) */
{
    char l[112]; int w, n;
    if (g_fc && g_fchud > 0 && g_fchelp && !(g_fcmsgt > 0 && g_fcmsg)) {   /* v1.27: second line, camera path */
        char k[24]; vk_name(g_cp_key, k, sizeof(k));
        wsprintfA(l, TR("KAMERAFAHRT  %s: PUNKT SETZEN (%d)  RUECKTASTE: LOESCHEN  ENTER: START", "CAMERA PATH  %s: SET POINT (%d)  BACKSPACE: REMOVE  ENTER: RUN"), k, g_cpn);
        w = slen(l) * 6 * s + 8 * s; rect((float)((g_bbw - w) / 2), (float)(18 * s), (float)w, (float)(12 * s), 0xA0000000);
        text((g_bbw - w) / 2 + 4 * s, 20 * s, l, 0xFFC0C0C0);
    }
    if (g_fcmsgt > 0 && g_fcmsg == g_cpmsg) wsprintfA(l, "%s", g_fcmsg);   /* v1.27: message of the camera path before the hint */
    else if (g_fc && g_fchud > 0 && g_fchelp) { if (!g_fckeyname[0]) vk_name(g_fckey, g_fckeyname, sizeof(g_fckeyname));
        wsprintfA(l, TR("FREE CAM  WASD/QE/MAUS  SHIFT x4  RAD: TEMPO %d  %s: ENDE", "FREE CAM  WASD/QE/MOUSE  SHIFT x4  WHEEL: SPEED %d  %s: EXIT"), (int)g_fcspd, g_fckeyname); }
    else if (g_fcmsgt > 0 && g_fcmsg) wsprintfA(l, "%s", g_fcmsg);
    else return;
    for (n = 0; l[n]; n++) ;
    w = n * 6 * s + 8 * s;
    rect((float)((g_bbw - w) / 2), (float)(6 * s), (float)w, (float)(12 * s), 0xA0000000);
    text((g_bbw - w) / 2 + 4 * s, 8 * s, l, 0xFFFFE0A0);
}

/* v0.79: colour correction without shaders - full-screen quads with blend modes over the finished image.
   D3DBLEND ZERO 1, ONE 2, SRCCOLOR 3, DESTCOLOR 9; BLENDOP ADD 1, REVSUBTRACT 3 (dest - src). */
static DWORD cc_grey(int v) { if (v < 0) v = 0; if (v > 255) v = 255; return 0xFF000000 | (v << 16) | (v << 8) | v; }
static void cc_quad(DWORD src, DWORD dst, DWORD op, DWORD col)
{
    PFN_uu srs = (PFN_uu)VT(g_dev)[D_SetRenderState];
    flush(); srs(g_dev, 19, src); srs(g_dev, 20, dst); srs(g_dev, 171, op);
    rect(0, 0, (float)g_bbw + 1, (float)g_bbh + 1, col); flush();
}
static void cc_gquad(float x0, float y0, float x1, float y1, DWORD c00, DWORD c10, DWORD c01, DWORD c11)   /* gradient quad */
{
    VTX *v; int i;
    if (g_nv + 6 > MAXV) flush();
    v = &g_v[g_nv]; g_nv += 6;
    v[0].x = x0; v[0].y = y0; v[0].col = c00; v[1].x = x1; v[1].y = y0; v[1].col = c10; v[2].x = x0; v[2].y = y1; v[2].col = c01;
    v[3].x = x1; v[3].y = y0; v[3].col = c10; v[4].x = x1; v[4].y = y1; v[4].col = c11; v[5].x = x0; v[5].y = y1; v[5].col = c01;
    for (i = 0; i < 6; i++) { v[i].z = 0; v[i].rhw = 1; }
}
#define FX_MINI() (g_fx_tilt && g_fx_ts && g_fx_mini && g_cc_on && !g_fx_fail)   /* v1.09 */
static void cc_draw(void)
{
    int b = (g_cc_b - 5) * 10, c = 50 + g_cc_c * 10, w = g_cc_w - 5, vg = g_cc_v * 10;
    if (FX_MINI()) { c += g_fx_mini * 3; if (vg < g_fx_mini * 5) vg = g_fx_mini * 5; }   /* v1.09: miniature look */
    PFN_uu srs = (PFN_uu)VT(g_dev)[D_SetRenderState];
    if (c < 100) { cc_quad(1, 3, 1, cc_grey(c * 255 / 100)); cc_quad(2, 2, 1, cc_grey((100 - c) * 255 / 200)); }   /* dest*c + (1-c)/2 */
    else if (c > 100) { cc_quad(9, 3, 1, cc_grey(c * 255 / 200)); cc_quad(2, 2, 3, cc_grey((c - 100) * 255 / 200)); }   /* dest*c - (c-1)/2 */
    if (b > 0) cc_quad(9, 3, 1, cc_grey((100 + b) * 255 / 200));          /* dest * (1 + b) */
    else if (b < 0) cc_quad(1, 3, 1, cc_grey((100 + b) * 255 / 100));     /* dest * (1 + b) */
    if (w) { int a = w < 0 ? -w : w, k1 = 255 - 14 * a, k2 = 255 - 5 * a;   /* warm = less blue, cool = less red */
        cc_quad(1, 3, 1, w > 0 ? (0xFF000000 | (255 << 16) | (k2 << 8) | k1) : (0xFF000000 | (k1 << 16) | (k2 << 8) | 255)); }
    flush(); srs(g_dev, 19, 5); srs(g_dev, 20, 6); srs(g_dev, 171, 1);   /* back to normal alpha blending */
    if (vg > 0) {   /* vignette: dark edges, 3x3 grid, inner rectangle transparent */
        float W = (float)g_bbw, H = (float)g_bbh, xs[4], ys[4]; int i, j; DWORD on = (DWORD)(vg * 220 / 100) << 24, al[4][4];
        xs[0] = 0; xs[1] = W * 0.3f; xs[2] = W * 0.7f; xs[3] = W; ys[0] = 0; ys[1] = H * 0.3f; ys[2] = H * 0.7f; ys[3] = H;
        for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) al[i][j] = (i == 0 || i == 3 || j == 0 || j == 3) ? on : 0;
        for (i = 0; i < 3; i++) for (j = 0; j < 3; j++) if (i != 1 || j != 1)
            cc_gquad(xs[i], ys[j], xs[i + 1], ys[j + 1], al[i][j], al[i + 1][j], al[i][j + 1], al[i + 1][j + 1]);
        flush();
    }
}
/* ---- v1.07: soft focus and tilt-shift. Before the overlay scene the current render target is copied into a
   render-target texture (CopyRects, not possible with MSAA), then drawn over the image several times with small offsets
   and falling alpha (running average of the samples = blur). Tilt-shift: alpha per row is 0 in the sharp band and rises
   towards top and bottom. The texture is released on Reset. ---- */
typedef struct { float x, y, z, rhw; DWORD col; float u, v; } TVTX;
static void *g_fx_tex; static DWORD g_fx_w, g_fx_h, g_fx_fmt; static int g_fx_ok, g_fx_fail;
#define PH_FX() (EF(style) || EF(glow) || EF(ca))   /* v1.10: photo effects that need the copied image */
#define FX_WANT() (g_menu_a < 0.5f && !g_fx_fail && ((g_cc_on && (g_fx_blur || g_fx_tilt)) || PH_FX()))
static void *g_gr_tex; static int g_gr_amp = -1;   /* v1.10: film grain noise texture */
static void fx_release(void) { if (g_fx_tex) ((PFN_v)VT(g_fx_tex)[2])(g_fx_tex); g_fx_tex = 0; g_fx_ok = 0; if (g_gr_tex) ((PFN_v)VT(g_gr_tex)[2])(g_gr_tex); g_gr_tex = 0; g_gr_amp = -1; }
static void fx_copy(void *dev)   /* outside BeginScene/EndScene */
{
    void *rt = 0, *s = 0; DWORD d[8]; HRESULT hr;
    g_fx_ok = 0;
    if (((PFN_vp)VT(dev)[32])(dev, &rt) < 0 || !rt) return;                         /* GetRenderTarget */
    memset(d, 0, sizeof d); ((PFN_vp)VT(rt)[8])(rt, d);                              /* GetDesc */
    if (d[5]) { logw("Weichzeichner/Tilt-Shift: Kantenglaettung (MSAA) aktiv - Effekt aus"); g_fx_fail = 1; ((PFN_v)VT(rt)[2])(rt); return; }
    if (!g_fx_tex || g_fx_w != d[6] || g_fx_h != d[7] || g_fx_fmt != d[0]) {
        fx_release();
        hr = ((HRESULT (WINAPI *)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **))VT(dev)[20])(dev, d[6], d[7], 1, 1 /*RENDERTARGET*/, d[0], 0 /*DEFAULT*/, &g_fx_tex);
        if (hr < 0 || !g_fx_tex) { char b[80]; wsprintfA(b, "Weichzeichner: CreateTexture hr=0x%08X - Effekt aus", hr); logw(b); g_fx_tex = 0; g_fx_fail = 1; ((PFN_v)VT(rt)[2])(rt); return; }
        g_fx_w = d[6]; g_fx_h = d[7]; g_fx_fmt = d[0];
    }
    if (((PFN_upp)VT(g_fx_tex)[15])(g_fx_tex, 0, &s) >= 0 && s) {                     /* GetSurfaceLevel */
        hr = ((HRESULT (WINAPI *)(void *, void *, const void *, UINT, void *, const void *))VT(dev)[28])(dev, rt, 0, 0, s, 0);   /* CopyRects */
        if (hr >= 0) g_fx_ok = 1;
        else { char b[80]; wsprintfA(b, "Weichzeichner: CopyRects hr=0x%08X - Effekt aus", hr); logw(b); g_fx_fail = 1; }
        ((PFN_v)VT(s)[2])(s);
    }
    ((PFN_v)VT(rt)[2])(rt);
}
static void fx_passes(const float *ys, const float *m, int nrow, float r)   /* 16 samples on two rings of radius r and r/2; up to 8 rows */
{
    static const float ca[8] = { 1, 0.7071f, 0, -0.7071f, -1, -0.7071f, 0, 0.7071f }, sa[8] = { 0, 0.7071f, 1, 0.7071f, 0, -0.7071f, -1, -0.7071f };
    TVTX v[6 * 7]; float W = (float)g_fx_w, H = (float)g_fx_h; int i, j, k, n;
    PFN_DPUP dp = o_DPUP ? o_DPUP : (PFN_DPUP)VT(g_dev)[D_DrawPrimitiveUP];
    for (i = 0; i < 16; i++) {
        float rr = i < 8 ? r : r * 0.5f, ox = ca[i & 7] * rr, oy = sa[i & 7] * rr, a = 255.0f / (i + 2);   /* sample i+1 of the average (the image is sample 0) */
        if (i >= 8) { ox = ca[(i + 1) & 7] * rr; oy = sa[(i + 1) & 7] * rr; }   /* inner ring turned by 45 degrees */
        for (j = 0, n = 0; j < nrow - 1 && j < 7; j++) {
            float y0 = ys[j], y1 = ys[j + 1]; DWORD c0 = (DWORD)(a * m[j]) << 24 | 0xFFFFFF, c1 = (DWORD)(a * m[j + 1]) << 24 | 0xFFFFFF;
            float px[6] = { 0, W, 0, W, W, 0 }, py[6] = { y0, y0, y1, y0, y1, y1 }; DWORD pc[6] = { c0, c0, c1, c0, c1, c1 };
            if (y1 <= y0 || (!m[j] && !m[j + 1])) continue;
            for (k = 0; k < 6; k++, n++) { v[n].x = px[k] - 0.5f; v[n].y = py[k] - 0.5f; v[n].z = 0; v[n].rhw = 1; v[n].col = pc[k];
                v[n].u = (px[k] + ox) / W; v[n].v = (py[k] + oy) / H; }
        }
        if (n) dp(g_dev, 4 /*TRIANGLELIST*/, n / 3, v, sizeof(TVTX));
    }
}
static void fx_quad(DWORD col)   /* the copied image once over the whole screen */
{
    TVTX v[6]; float W = (float)g_fx_w, H = (float)g_fx_h, px[6] = { 0, 1, 0, 1, 1, 0 }, py[6] = { 0, 0, 1, 0, 1, 1 }; int k;
    PFN_DPUP dp = o_DPUP ? o_DPUP : (PFN_DPUP)VT(g_dev)[D_DrawPrimitiveUP];
    for (k = 0; k < 6; k++) { v[k].x = px[k] * W - 0.5f; v[k].y = py[k] * H - 0.5f; v[k].z = 0; v[k].rhw = 1; v[k].col = col; v[k].u = px[k]; v[k].v = py[k]; }
    dp(g_dev, 4, 2, v, sizeof(TVTX));
}
/* v1.09: copy the current image into g_fx_tex again inside the overlay scene (EndScene, CopyRects, BeginScene; states stay set),
   so the next blur step works on the already blurred image (blur steps with growing radius = wide, smooth blur) */
static int fx_recopy(void *dev)
{
    void *rt = 0, *s = 0; int ok = 0;
    flush();
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, 0);
    ((PFN_v)VT(dev)[D_EndScene])(dev);
    if (((PFN_vp)VT(dev)[32])(dev, &rt) >= 0 && rt) {
        if (((PFN_upp)VT(g_fx_tex)[15])(g_fx_tex, 0, &s) >= 0 && s) {
            ok = ((HRESULT (WINAPI *)(void *, void *, const void *, UINT, void *, const void *))VT(dev)[28])(dev, rt, 0, 0, s, 0) >= 0;
            ((PFN_v)VT(s)[2])(s);
        }
        ((PFN_v)VT(rt)[2])(rt);
    }
    ((PFN_v)VT(dev)[D_BeginScene])(dev);
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, g_fx_tex);
    return ok;
}
/* v1.09: miniature look, more saturation: dest = C - k*L, then + k*C  (C = image in g_fx_tex, L = luminance, k = kk/255).
   L in the fixed pipeline: stage 0 C' = 0.5 + 0.5*C (MULTIPLYADD with TFACTOR grey), stage 1 DOTPRODUCT3(C', weights in the
   vertex colour) = 0.30R + 0.59G + 0.11B, stage 2 times k (TFACTOR alpha); subtracted with BLENDOP REVSUBTRACT. */
static void fx_sat(void *dev, int kk, int de)   /* v1.10: de = 1 desaturates instead: dest = C - k*C, then + k*L */
{
    static const BYTE st[17] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3 }, id[17] = { 1, 2, 3, 4, 5, 26, 1, 2, 3, 4, 5, 1, 2, 3, 4, 5, 1 };
    PFN_uu srs = (PFN_uu)VT(dev)[D_SetRenderState]; PFN_uuu sts = (PFN_uuu)VT(dev)[D_SetTSS]; DWORD old[17], tf = 0; int i;
    for (i = 0; i < 17; i++) ((PFN_uup)VT(dev)[D_GetTSS])(dev, st[i], id[i], &old[i]);
    ((PFN_up)VT(dev)[D_GetRenderState])(dev, 60 /*TEXTUREFACTOR*/, &tf);
    srs(dev, 60, (DWORD)kk << 24 | 0x808080);
    sts(dev, 0, 1, 25 /*MULTIPLYADD*/); sts(dev, 0, 26, 3 /*TFACTOR*/); sts(dev, 0, 2, 2 /*TEXTURE*/); sts(dev, 0, 3, 3); sts(dev, 0, 4, 2); sts(dev, 0, 5, 3);
    sts(dev, 1, 1, 24 /*DOTPRODUCT3*/); sts(dev, 1, 2, 1 /*CURRENT*/); sts(dev, 1, 3, 0 /*DIFFUSE*/); sts(dev, 1, 4, 2); sts(dev, 1, 5, 1);
    sts(dev, 2, 1, 4 /*MODULATE*/); sts(dev, 2, 2, 1); sts(dev, 2, 3, 3 | 0x20 /*TFACTOR alpha*/); sts(dev, 2, 4, 2); sts(dev, 2, 5, 1);
    sts(dev, 3, 1, 1 /*DISABLE*/);
    srs(dev, 19, 2); srs(dev, 20, 2);
    if (de) {   /* k*C first (subtracted, no clamping), then + k*L */
        DWORD t0[3], t1; ((PFN_uup)VT(dev)[D_GetTSS])(dev, 0, 1, &t0[0]); ((PFN_uup)VT(dev)[D_GetTSS])(dev, 0, 3, &t0[2]); ((PFN_uup)VT(dev)[D_GetTSS])(dev, 1, 1, &t1);
        sts(dev, 0, 1, 4); sts(dev, 0, 3, 3 | 0x20); sts(dev, 1, 1, 1); srs(dev, 171, 3);
        fx_quad(0xFFFFFFFF);
        sts(dev, 0, 1, t0[0]); sts(dev, 0, 3, t0[2]); sts(dev, 1, 1, t1); srs(dev, 171, 1);
        fx_quad(0xFFA6CB8F);
    } else {
        srs(dev, 171, 3 /*REVSUBTRACT*/);
        fx_quad(0xFFA6CB8F);   /* 0.5 + weights/2 */
        sts(dev, 0, 1, 4 /*MODULATE*/); sts(dev, 0, 2, 2); sts(dev, 0, 3, 3 | 0x20); sts(dev, 1, 1, 1 /*DISABLE*/);
        srs(dev, 171, 1 /*ADD*/);
        fx_quad(0xFFFFFFFF);
    }
    for (i = 0; i < 17; i++) sts(dev, st[i], id[i], old[i]);
    srs(dev, 60, tf); srs(dev, 19, 5); srs(dev, 20, 6); srs(dev, 171, 1);
}
/* ---- v1.10: photo mode effects (only while photo mode is on). Colour styles: fx_sat (de)saturation on the copied image, then a
   colour tint (dest * 2 * tint) and for FADED lifted blacks. Glow: the bright part of the image (C - threshold) added 16 times with
   offsets on two rings. Colour fringe: red and blue channel of the copy drawn slightly larger / smaller around the centre.
   Film grain: noise texture (managed) multiplied in (2 * dest * noise), new offset every frame. Frame format: black bars. ---- */
static void fx_oquad(DWORD col, float s)   /* the copied image over the whole screen, scaled by 1/s around the centre */
{
    TVTX v[6]; float W = (float)g_fx_w, H = (float)g_fx_h, px[6] = { 0, 1, 0, 1, 1, 0 }, py[6] = { 0, 0, 1, 0, 1, 1 }; int k;
    PFN_DPUP dp = o_DPUP ? o_DPUP : (PFN_DPUP)VT(g_dev)[D_DrawPrimitiveUP];
    for (k = 0; k < 6; k++) { v[k].x = px[k] * W - 0.5f; v[k].y = py[k] * H - 0.5f; v[k].z = 0; v[k].rhw = 1; v[k].col = col;
        v[k].u = 0.5f + (px[k] - 0.5f) * s; v[k].v = 0.5f + (py[k] - 0.5f) * s; }
    dp(g_dev, 4, 2, v, sizeof(TVTX));
}
static void fx_glow(void *dev, int g, float r)
{
    static const float ca[8] = { 1, 0.7071f, 0, -0.7071f, -1, -0.7071f, 0, 0.7071f }, sa[8] = { 0, 0.7071f, 1, 0.7071f, 0, -0.7071f, -1, -0.7071f };
    PFN_uu srs = (PFN_uu)VT(dev)[D_SetRenderState]; PFN_uuu sts = (PFN_uuu)VT(dev)[D_SetTSS]; PFN_DPUP dp = o_DPUP ? o_DPUP : (PFN_DPUP)VT(dev)[D_DrawPrimitiveUP];
    DWORD o[9], tf = 0, w = (DWORD)(g * 255 / 80); static const BYTE st[9] = { 0, 0, 0, 1, 1, 1, 1, 1, 2 }, id[9] = { 1, 2, 3, 1, 2, 3, 4, 5, 1 };
    float W = (float)g_fx_w, H = (float)g_fx_h; int i, k;
    for (i = 0; i < 9; i++) ((PFN_uup)VT(dev)[D_GetTSS])(dev, st[i], id[i], &o[i]);
    ((PFN_up)VT(dev)[D_GetRenderState])(dev, 60, &tf);
    srs(dev, 60, 0xFF8C8C8C);   /* threshold 0.55 */
    sts(dev, 0, 1, 10 /*SUBTRACT*/); sts(dev, 0, 2, 2 /*TEXTURE*/); sts(dev, 0, 3, 3 /*TFACTOR*/);
    sts(dev, 1, 1, 4 /*MODULATE*/); sts(dev, 1, 2, 1 /*CURRENT*/); sts(dev, 1, 3, 0 /*DIFFUSE*/); sts(dev, 1, 4, 2); sts(dev, 1, 5, 1); sts(dev, 2, 1, 1);
    srs(dev, 19, 2); srs(dev, 20, 2); srs(dev, 171, 1);
    for (i = 0; i < 16; i++) {
        float rr = i < 8 ? r : r * 2.2f, ox = ca[i & 7] * rr / W, oy = sa[(i + (i >= 8)) & 7] * rr / H; TVTX v[6];
        float px[6] = { 0, 1, 0, 1, 1, 0 }, py[6] = { 0, 0, 1, 0, 1, 1 };
        if (i >= 8) ox = ca[(i + 1) & 7] * rr / W;
        for (k = 0; k < 6; k++) { v[k].x = px[k] * W - 0.5f; v[k].y = py[k] * H - 0.5f; v[k].z = 0; v[k].rhw = 1; v[k].col = 0xFF000000 | w * 0x010101;
            v[k].u = px[k] + ox; v[k].v = py[k] + oy; }
        dp(dev, 4, 2, v, sizeof(TVTX));
    }
    for (i = 0; i < 9; i++) sts(dev, st[i], id[i], o[i]);
    srs(dev, 60, tf); srs(dev, 19, 5); srs(dev, 20, 6); srs(dev, 171, 1);
}
static void fx_fringe(void *dev, int g)
{
    PFN_uu srs = (PFN_uu)VT(dev)[D_SetRenderState]; PFN_uuu sts = (PFN_uuu)VT(dev)[D_SetTSS]; DWORD o[3]; float e = g * 0.0012f; int i;
    for (i = 0; i < 3; i++) ((PFN_uup)VT(dev)[D_GetTSS])(dev, 0, i + 1, &o[i]);
    sts(dev, 0, 1, 3 /*SELECTARG2*/); sts(dev, 0, 3, 0 /*DIFFUSE*/);
    srs(dev, 19, 1 /*ZERO*/); srs(dev, 20, 3 /*SRCCOLOR*/); srs(dev, 171, 1);
    fx_oquad(0xFF00FF00, 1);   /* keep only green */
    sts(dev, 0, 1, 4 /*MODULATE*/); sts(dev, 0, 2, 2); srs(dev, 19, 2); srs(dev, 20, 2);
    fx_oquad(0xFFFF0000, 1.0f - e); fx_oquad(0xFF0000FF, 1.0f + e);   /* red larger, blue smaller */
    for (i = 0; i < 3; i++) sts(dev, 0, i + 1, o[i]);
    srs(dev, 19, 5); srs(dev, 20, 6);
}
static void ph_tint(void)   /* after fx_draw, before the colour correction */
{
    const PH_STY *p = &ph_sty[EF(style)]; PFN_uu srs = (PFN_uu)VT(g_dev)[D_SetRenderState];
    if (p->tint) cc_quad(9, 3, 1, 0xFF000000 | p->tint);   /* dest * 2 * tint */
    if (p->lift) { cc_quad(1, 3, 1, cc_grey(255 - p->lift)); cc_quad(2, 2, 1, cc_grey(p->lift)); }
    flush(); srs(g_dev, 19, 5); srs(g_dev, 20, 6); srs(g_dev, 171, 1);
}
static void ph_grain(void)
{
    void *dev = g_dev; static DWORD seed = 12345; static const BYTE id[6] = { 2, 13, 14, 16, 17, 18 }; DWORD o[6];
    PFN_uu srs = (PFN_uu)VT(dev)[D_SetRenderState]; PFN_uuu sts = (PFN_uuu)VT(dev)[D_SetTSS]; PFN_DPUP dp = o_DPUP ? o_DPUP : (PFN_DPUP)VT(dev)[D_DrawPrimitiveUP];
    int amp = EF(grain) * 6, i, x, y; float W = (float)g_bbw, H = (float)g_bbh, ts = g_bbh / 1080.0f * 1.3f, du, dv; TVTX v[6];
    float px[6] = { 0, 1, 0, 1, 1, 0 }, py[6] = { 0, 0, 1, 0, 1, 1 };
    if (!g_gr_tex && ((HRESULT (WINAPI *)(void *, UINT, UINT, UINT, DWORD, DWORD, DWORD, void **))VT(dev)[20])(dev, 256, 256, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &g_gr_tex) < 0) { g_gr_tex = 0; return; }
    if (!g_gr_tex) return;
    if (amp != g_gr_amp) {   /* fill: grey 128 +- amp, triangular distribution */
        struct { int pitch; BYTE *bits; } lr;
        if (((HRESULT (WINAPI *)(void *, UINT, void *, const void *, DWORD))VT(g_gr_tex)[16])(g_gr_tex, 0, &lr, 0, 0) < 0) return;
        for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) {
            int n; seed = seed * 1103515245 + 12345; n = (int)((seed >> 16) & 255) + (int)((seed >> 8) & 255) - 255;
            n = 128 + n * amp / 255; ((DWORD *)(lr.bits + y * lr.pitch))[x] = 0xFF000000 | (DWORD)n * 0x010101;
        }
        ((HRESULT (WINAPI *)(void *, UINT))VT(g_gr_tex)[17])(g_gr_tex, 0);
        g_gr_amp = amp;
    }
    if (ts < 1) ts = 1;
    seed = seed * 1103515245 + 12345; du = (float)((seed >> 8) & 255) / 256.0f; dv = (float)((seed >> 16) & 255) / 256.0f;
    flush();
    for (i = 0; i < 6; i++) ((PFN_uup)VT(dev)[D_GetTSS])(dev, 0, id[i], &o[i]);
    sts(dev, 0, 2, 2); sts(dev, 0, 13, 1 /*WRAP*/); sts(dev, 0, 14, 1); sts(dev, 0, 16, 2); sts(dev, 0, 17, 2); sts(dev, 0, 18, 0);
    srs(dev, 19, 9 /*DESTCOLOR*/); srs(dev, 20, 3 /*SRCCOLOR*/); srs(dev, 171, 1);
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, g_gr_tex);
    ((PFN_u)VT(dev)[D_SetVertexShader])(dev, 0x144);
    for (i = 0; i < 6; i++) { v[i].x = px[i] * W - 0.5f; v[i].y = py[i] * H - 0.5f; v[i].z = 0; v[i].rhw = 1; v[i].col = 0xFFFFFFFF;
        v[i].u = du + px[i] * W / (256.0f * ts); v[i].v = dv + py[i] * H / (256.0f * ts); }
    dp(dev, 4, 2, v, sizeof(TVTX));
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, 0);
    ((PFN_u)VT(dev)[D_SetVertexShader])(dev, 0x44);
    for (i = 0; i < 6; i++) sts(dev, 0, id[i], o[i]);
    srs(dev, 19, 5); srs(dev, 20, 6);
}
static void ph_post(void)   /* after the colour correction: film grain, frame bars */
{
    int fm = EF(bars);
    if (EF(grain)) ph_grain();
    if (fm > 0 && fm < NPHFMT) {
        float W = (float)g_bbw, H = (float)g_bbh, a = ph_fmt[fm].a, d;
        if (W / H > a) { d = (W - H * a) * 0.5f; if (d >= 1) { rect(0, 0, d, H + 1, 0xFF000000); rect(W - d, 0, d + 1, H + 1, 0xFF000000); } }
        else { d = (H - W / a) * 0.5f; if (d >= 1) { rect(0, 0, W + 1, d, 0xFF000000); rect(0, H - d, W + 1, d + 1, 0xFF000000); } }
        flush();
    }
}
static void fx_band(float *c, float *hb, float *tz)   /* tilt-shift: centre, half sharp band, transition zone (pixels) */
{
    float H = (float)g_fx_h;
    *c = H * g_fx_tpos / 10.0f; *hb = H * (0.02f + g_fx_tw * 0.03f); *tz = H * 0.14f;
}
static void fx_draw(void)
{
    void *dev = g_dev; DWORD old[7]; static const DWORD ids[7] = { 2, 5, 13, 14, 16, 17, 18 }; int i, k, need = 0; float sc = g_fx_h / 1080.0f, H = (float)g_fx_h;
    static int lp = -1, lw = -1, ls = -1;
    PFN_uu srs = (PFN_uu)VT(dev)[D_SetRenderState]; PFN_uuu sts = (PFN_uuu)VT(dev)[D_SetTSS];
    if (!g_fx_ok || !g_fx_tex || (int)g_fx_w != g_bbw || (int)g_fx_h != g_bbh) return;
    if (g_fx_tpos != lp || g_fx_tw != lw || g_fx_ts != ls) { if (lp >= 0) g_fx_markt = GetTickCount() + 2000; lp = g_fx_tpos; lw = g_fx_tw; ls = g_fx_ts; }   /* show the focus band */
    if (sc < 0.5f) sc = 0.5f;
    flush();
    for (i = 0; i < 7; i++) ((PFN_uup)VT(dev)[D_GetTSS])(dev, 0, ids[i], &old[i]);
    sts(dev, 0, 2, 2 /*TEXTURE*/); sts(dev, 0, 5, 0 /*DIFFUSE*/);   /* colour = texture, alpha = vertex alpha */
    sts(dev, 0, 13, 3); sts(dev, 0, 14, 3); sts(dev, 0, 16, 2); sts(dev, 0, 17, 2); sts(dev, 0, 18, 0);   /* clamp, linear, no mip */
    srs(dev, 19, 5); srs(dev, 20, 6); srs(dev, 171, 1);
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, g_fx_tex);
    ((PFN_u)VT(dev)[D_SetVertexShader])(dev, 0x144 /*XYZRHW|DIFFUSE|TEX1*/);
    if (ph_sty[EF(style)].k) { fx_sat(dev, ph_sty[EF(style)].k, ph_sty[EF(style)].de); need = 1; }   /* v1.10: colour style */
    if (FX_MINI() && (!need || fx_recopy(dev))) { fx_sat(dev, g_fx_mini * 16, 0); need = 1; }   /* v1.09: saturation first, the blur steps copy the result */
    if (g_fx_blur && g_cc_on) {   /* soft focus over the whole image; strong settings in two steps */
        float ys[2] = { 0, H }, m[2] = { 1, 1 }, r = (0.8f + g_fx_blur * 0.6f) * sc;
        if (!need || fx_recopy(dev)) { fx_passes(ys, m, 2, r); need = 1; if (g_fx_blur > 5 && fx_recopy(dev)) fx_passes(ys, m, 2, r * 2.5f); }
    }
    if (g_fx_tilt && g_fx_ts && g_cc_on) {   /* v1.09: three blur steps (radius x1, x2.5, x6); each step starts further away from the sharp band,
                                     so the blur grows with the distance; rows: top, transition, sharp band, transition, bottom */
        static const float rm[3] = { 1.0f, 2.5f, 6.0f };
        float c, hb, tz, r0 = (1.0f + g_fx_ts * 0.5f) * sc;
        fx_band(&c, &hb, &tz);
        for (k = 0; k < 3; k++) {
            float e0 = hb + tz * k * 0.5f, e1 = e0 + tz, ys[6], m[6] = { 1, 1, 0, 0, 1, 1 };
            if (need && !fx_recopy(dev)) break;
            ys[1] = c - e1; ys[2] = c - e0; ys[3] = c + e0; ys[4] = c + e1;
            ys[0] = ys[1] < 0 ? ys[1] : 0; ys[5] = ys[4] > H ? ys[4] : H;
            fx_passes(ys, m, 6, r0 * rm[k]); need = 1;
        }
    }
    if (EF(glow) && (!need || fx_recopy(dev))) { fx_glow(dev, EF(glow), (5.0f + EF(glow) * 1.5f) * sc); need = 1; }   /* v1.10 */
    if (EF(ca) && (!need || fx_recopy(dev))) { fx_fringe(dev, EF(ca)); need = 1; }
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, 0);
    ((PFN_u)VT(dev)[D_SetVertexShader])(dev, 0x44);
    for (i = 0; i < 7; i++) sts(dev, 0, ids[i], old[i]);
    sts(dev, 0, 2, 0);   /* overlay state: COLORARG1 = DIFFUSE */
}
static void fx_mark(void)   /* v1.09: for 2 s after a tilt-shift setting changed: sharp band (orange) and end of the transition (faint) */
{
    float c, hb, tz, W = (float)g_bbw, l = (float)(g_bbh >= 1000 ? 2 : 1);
    fx_band(&c, &hb, &tz);
    rect(0, c - hb, W, 2 * hb, 0x18FF8040);
    rect(0, c - hb - l, W, l, 0xE0FF8040); rect(0, c + hb, W, l, 0xE0FF8040);
    rect(0, c - hb - tz - l, W, l, 0x60FFFFFF); rect(0, c + hb + tz, W, l, 0x60FFFFFF);
    flush();
}
/* ---- v0.81: screenshot. The front buffer (what is on screen, also with MSAA) is read after Present, cut to the
   game window and saved as PNG (uncompressed deflate blocks, no library needed). ---- */
static const char *gs_val(const char *name)   /* current value of a graphics setting as text */
{
    int i; if (!g_gloaded) gset_load();
    for (i = 0; i < NGSET; i++) if (seq(gset[i].name, name)) return g_gcur[i] < 0 ? "STD" : gset[i].opt[(int)g_gcur[i]];
    return "?";
}
static void shot_label(void)   /* settings at the bottom left (or the dragged position), drawn into the image */
{
    char l[4][128], hud[32]; int n = 0, i, s = (g_bbh >= 1000 ? 2 : 1) * g_shotlabel, lh = 9 * s, w = 0, x0 = 4 * s, y0, k, bw, bh;
    if (g_scale_on && (g_gw != g_bbw || g_gh != g_bbh)) wsprintfA(hud, "HUD %d%% (%dX%d)", cfg.uipct, g_gw, g_gh); else wsprintfA(hud, "HUD 100%%");   /* v0.86 */
    wsprintfA(l[n++], "DRAGON GFX V" GFX_VNUM "  %dX%d  %s  FOV %d%%  FPS %d", g_bbw, g_bbh, hud, fov_steps[cfg.fovstep], g_fps10 / 10);
    wsprintfA(l[n++], TR("SICHTWEITE %s  OBJEKTE %s  LOD-FAKTOR %s  GEOMETRIE %s  NEBEL %s", "VIEW DIST %s  OBJECTS %s  LOD FACTOR %s  GEOMETRY %s  FOG %s"),
              gs_val("FarPlane"), gs_val("ObjectsFarPlane"), gs_val("LODMultiplier"), gs_val("GeometryQuality"), g_fog_off ? TR("AUS", "OFF") : TR("AN", "ON"));
    wsprintfA(l[n++], TR("EFFEKTE %s  WOLKEN %s  STAT. SCHATTEN %s  SCHATTEN-AUFL. %s  SCHATTEN-DIST. %s  MSAA %sX", "EFFECTS %s  CLOUDS %s  STATIC SHADOWS %s  SHADOW RES %s  SHADOW DIST %s  MSAA %sX"),
              gs_val("EffectsQuality"), gs_val("CloudsQuality"), gs_val("StaticShadowsQuality"), gs_val("TextureSize"), gs_val("FastShadowDistance"), gs_val("MultiSampling"));   /* v0.89: shadow texture size */
    if (g_cc_on) wsprintfA(l[n++], TR("FARBE: HELLIGKEIT %d  KONTRAST %d%%  WAERME %d  VIGNETTE %d%%", "COLOR: BRIGHTNESS %d  CONTRAST %d%%  WARMTH %d  VIGNETTE %d%%"),
              (g_cc_b - 5) * 10, 50 + g_cc_c * 10, g_cc_w - 5, g_cc_v * 10);
    for (i = 0; i < n; i++) { k = slen(l[i]) * 6 * s; if (k > w) w = k; }
    y0 = g_bbh - n * lh - 6 * s;
    bw = w + 6 * s; bh = n * lh + 4 * s;
    if (g_shl_x >= 0 && g_shl_y >= 0) {   /* v0.86: dragged position = top left of the box, kept on screen */
        x0 = g_shl_x + 3 * s; y0 = g_shl_y + 3 * s;
        if (x0 - 3 * s + bw > g_bbw) x0 = g_bbw - bw + 3 * s; if (y0 - 3 * s + bh > g_bbh) y0 = g_bbh - bh + 3 * s;
        if (x0 < 3 * s) x0 = 3 * s; if (y0 < 3 * s) y0 = 3 * s;
    }
    g_shl_box[0] = x0 - 3 * s; g_shl_box[1] = y0 - 3 * s; g_shl_box[2] = bw; g_shl_box[3] = bh;
    { int so = g_s; g_s = s;
      rect((float)(x0 - 3 * s), (float)(y0 - 3 * s), (float)(w + 6 * s), (float)(n * lh + 4 * s), 0x90000000);
      for (i = 0; i < n; i++) text(x0, y0 + i * lh, l[i], 0xFFF0F0F0);
      g_s = so; }
}
static DWORD g_crct[256];
static DWORD png_crc(DWORD c, const BYTE *p, DWORD n)
{
    if (!g_crct[1]) { DWORD i, k, v; for (i = 0; i < 256; i++) { v = i; for (k = 0; k < 8; k++) v = (v & 1) ? 0xEDB88320 ^ (v >> 1) : v >> 1; g_crct[i] = v; } }
    while (n--) c = g_crct[(c ^ *p++) & 0xFF] ^ (c >> 8);
    return c;
}
static void be32(BYTE *p, DWORD v) { p[0] = (BYTE)(v >> 24); p[1] = (BYTE)(v >> 16); p[2] = (BYTE)(v >> 8); p[3] = (BYTE)v; }
static void png_chunk(HANDLE h, const char *type, const BYTE *d, DWORD n)
{
    BYTE b[8]; DWORD wr, c;
    be32(b, n); memcpy(b + 4, type, 4); WriteFile(h, b, 8, &wr, 0);
    c = png_crc(0xFFFFFFFF, (const BYTE *)type, 4);
    if (n) { WriteFile(h, d, n, &wr, 0); c = png_crc(c, d, n); }
    be32(b, c ^ 0xFFFFFFFF); WriteFile(h, b, 4, &wr, 0);
}
static int png_write(const char *path, const BYTE *rgb, int w, int h)   /* rgb: rows of 1 filter byte + w*3 bytes */
{
    DWORD raw = (DWORD)h * (w * 3 + 1), nb = raw / 65535 + 1, zl = 2 + raw + nb * 5 + 4, pos = 2, left = raw, a = 1, bb = 0, i;
    BYTE *z = VirtualAlloc(0, zl, 0x3000, 0x04), hdr[13]; HANDLE f; const BYTE *p = rgb;
    static const BYTE sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    if (!z) return 0;
    z[0] = 0x78; z[1] = 0x01;
    while (left) {   /* stored deflate blocks */
        DWORD n = left > 65535 ? 65535 : left;
        z[pos++] = left == n; z[pos++] = (BYTE)n; z[pos++] = (BYTE)(n >> 8); z[pos++] = (BYTE)~n; z[pos++] = (BYTE)(~n >> 8);
        memcpy(z + pos, p, n);
        for (i = 0; i < n; i++) { a = (a + p[i]) % 65521; bb = (bb + a) % 65521; }
        pos += n; p += n; left -= n;
    }
    be32(z + pos, (bb << 16) | a); pos += 4;
    f = CreateFileA(path, 0x40000000, 0, 0, 2 /*CREATE_ALWAYS*/, 0x80, 0);
    if (f == (HANDLE)-1) { VirtualFree(z, 0, 0x8000); return 0; }
    { DWORD wr; WriteFile(f, sig, 8, &wr, 0); }
    be32(hdr, (DWORD)w); be32(hdr + 4, (DWORD)h); hdr[8] = 8; hdr[9] = 2; hdr[10] = hdr[11] = hdr[12] = 0;   /* 8 bit RGB */
    png_chunk(f, "IHDR", hdr, 13); png_chunk(f, "IDAT", z, pos); png_chunk(f, "IEND", 0, 0);
    CloseHandle(f); VirtualFree(z, 0, 0x8000);
    return 1;
}
static BYTE *fb_grab(void *dev, int *pw, int *ph)   /* v1.07 (from shot_save): front buffer cut to the game window as PNG rows (filter byte + RGB), VirtualFree */
{
    DWORD dm[4]; void *surf = 0; DWORD lr[2]; long rc[4] = { 0, 0, 0, 0 }, pt[2] = { 0, 0 }; int x0 = 0, y0 = 0, w, h, x, y;
    struct { DWORD cb; long mon[4], work[4]; DWORD fl; } mi; BYTE *rgb;
    if (((HRESULT (WINAPI *)(void *, DWORD *))VT(dev)[8])(dev, dm) < 0) { logw("Screenshot: GetDisplayMode fehlgeschlagen"); return 0; }
    if (((HRESULT (WINAPI *)(void *, UINT, UINT, DWORD, void **))VT(dev)[27])(dev, dm[0], dm[1], 21 /*A8R8G8B8*/, &surf) < 0 || !surf) { logw("Screenshot: CreateImageSurface fehlgeschlagen"); return 0; }
    if (((HRESULT (WINAPI *)(void *, void *))VT(dev)[30])(dev, surf) < 0) { logw("Screenshot: GetFrontBuffer fehlgeschlagen"); ((PFN_v)VT(surf)[2])(surf); return 0; }
    w = dm[0]; h = dm[1];
    if (g_hwnd && GetClientRect(g_hwnd, rc) && ClientToScreen(g_hwnd, pt)) {   /* cut to the game window (screen -> monitor coordinates) */
        mi.cb = sizeof(mi);
        if (GetMonitorInfoA(MonitorFromWindow(g_hwnd, 2), &mi)) { pt[0] -= mi.mon[0]; pt[1] -= mi.mon[1]; }
        x0 = pt[0]; y0 = pt[1]; w = rc[2]; h = rc[3];
        if (x0 < 0) { w += x0; x0 = 0; } if (y0 < 0) { h += y0; y0 = 0; }
        if (x0 + w > (int)dm[0]) w = dm[0] - x0; if (y0 + h > (int)dm[1]) h = dm[1] - y0;
    }
    if (w <= 0 || h <= 0 || ((HRESULT (WINAPI *)(void *, DWORD *, void *, DWORD))VT(surf)[9])(surf, lr, 0, 0x10 /*READONLY*/) < 0) { logw("Screenshot: LockRect fehlgeschlagen"); ((PFN_v)VT(surf)[2])(surf); return 0; }
    rgb = VirtualAlloc(0, (DWORD)h * (w * 3 + 1), 0x3000, 0x04);
    if (rgb) for (y = 0; y < h; y++) {
        const BYTE *s = (const BYTE *)lr[1] + (y0 + y) * (int)lr[0] + x0 * 4; BYTE *d = rgb + y * (w * 3 + 1);
        *d++ = 0; for (x = 0; x < w; x++, s += 4) { *d++ = s[2]; *d++ = s[1]; *d++ = s[0]; }
    }
    ((HRESULT (WINAPI *)(void *))VT(surf)[10])(surf); ((PFN_v)VT(surf)[2])(surf);
    *pw = w; *ph = h;
    return rgb;
}
/* v1.21: time-lapse frame from the back buffer in the middle of the frame (before menus and mod displays are drawn), so the
   menus no longer have to be hidden for every frame. Not with MSAA (CopyRects of a multisampled target fails) -> 0. */
static BYTE *bb_grab(void *dev, int *pw, int *ph)
{
    void *rt = 0, *surf = 0; DWORD d[8], lr[2]; BYTE *rgb = 0; int w = 0, h = 0, x, y;
    flush();
    ((PFN_v)VT(dev)[D_EndScene])(dev);
    if (((PFN_vp)VT(dev)[32])(dev, &rt) >= 0 && rt) {
        if (((HRESULT (WINAPI *)(void *, DWORD *))VT(rt)[8])(rt, d) >= 0 && (d[0] == 21 || d[0] == 22) && !d[5]
            && ((HRESULT (WINAPI *)(void *, UINT, UINT, DWORD, void **))VT(dev)[27])(dev, d[6], d[7], d[0], &surf) >= 0 && surf) {
            if (((HRESULT (WINAPI *)(void *, void *, const void *, UINT, void *, const void *))VT(dev)[28])(dev, rt, 0, 0, surf, 0) >= 0
                && ((HRESULT (WINAPI *)(void *, DWORD *, void *, DWORD))VT(surf)[9])(surf, lr, 0, 0x10 /*READONLY*/) >= 0) {
                w = d[6]; h = d[7];
                rgb = VirtualAlloc(0, (DWORD)h * (w * 3 + 1), 0x3000, 0x04);
                if (rgb) for (y = 0; y < h; y++) {
                    const BYTE *s = (const BYTE *)lr[1] + y * (int)lr[0]; BYTE *o = rgb + y * (w * 3 + 1);
                    *o++ = 0; for (x = 0; x < w; x++, s += 4) { *o++ = s[2]; *o++ = s[1]; *o++ = s[0]; }
                }
                ((HRESULT (WINAPI *)(void *))VT(surf)[10])(surf);
            }
            ((PFN_v)VT(surf)[2])(surf);
        }
        ((PFN_v)VT(rt)[2])(rt);
    }
    ((PFN_v)VT(dev)[D_BeginScene])(dev);
    *pw = w; *ph = h;
    return rgb;
}
static void shot_save(void *dev)
{
    int w, h; BYTE *rgb = fb_grab(dev, &w, &h); char path[300], b[200]; WORD t[8];
    if (!rgb) return;
    wsprintfA(path, "%s" MODDIR "screenshots", g_dir); CreateDirectoryA(path, 0);
    GetLocalTime(t);
    wsprintfA(path, "%s" MODDIR "screenshots\\shot_%04d%02d%02d_%02d%02d%02d_%03d.png", g_dir, t[0], t[1], t[3], t[4], t[5], t[6], t[7]);
    if (png_write(path, rgb, w, h)) { wsprintfA(b, "Screenshot %dx%d: %s", w, h, path); logw(b); g_fcmsg = TR("SCREENSHOT GESPEICHERT", "SCREENSHOT SAVED"); }
    else { logw("Screenshot: Datei nicht schreibbar"); g_fcmsg = TR("SCREENSHOT FEHLGESCHLAGEN", "SCREENSHOT FAILED"); }
    g_fcmsgt = 90;
    VirtualFree(rgb, 0, 0x8000);
}

/* ---- v1.07: time-lapse as animated GIF (own writer, no library): fixed palette 6x7x6 colours with 4x4 ordered
   dithering, LZW as in the classic GIF encoder (hash 5003, codes up to 12 bits, clear code when the table is full),
   20 frames per second, endless loop. Frames are downscaled while grabbing and appended at once (no frame buffer list).
   Optional: every frame also as PNG in screenshots\<name>\. ---- */
#define GIF_HS 5003
static HANDLE g_gif = INVALID_HANDLE_VALUE; static BYTE *g_gifpx; static int g_gifw, g_gifh;
static BYTE g_gb[256]; static int g_gbn, g_gaccn, g_gbits, g_gmax, g_gnext, g_gclr; static DWORD g_gacc;
static int g_ghtab[GIF_HS]; static unsigned short g_gctab[GIF_HS];
static void gif_wr(const void *p, DWORD n) { DWORD wr; WriteFile(g_gif, p, n, &wr, 0); }
static void gif_byte(int b) { g_gb[1 + g_gbn++] = (BYTE)b; if (g_gbn == 255) { g_gb[0] = 255; gif_wr(g_gb, 256); g_gbn = 0; } }
static void gif_out(int code)
{
    g_gacc |= (DWORD)code << g_gaccn; g_gaccn += g_gbits;
    while (g_gaccn >= 8) { gif_byte(g_gacc & 255); g_gacc >>= 8; g_gaccn -= 8; }
    if (g_gclr) { g_gbits = 9; g_gmax = 511; g_gclr = 0; }
    else if (g_gnext > g_gmax) { g_gbits++; g_gmax = g_gbits == 12 ? 4096 : (1 << g_gbits) - 1; }
}
static void gif_lzw(const BYTE *px, int n)
{
    int i, ent, c, h, disp; long fc; BYTE m = 8;
    gif_wr(&m, 1);
    g_gbn = 0; g_gacc = 0; g_gaccn = 0; g_gbits = 9; g_gmax = 511; g_gnext = 258; g_gclr = 0;
    memset(g_ghtab, 0xFF, sizeof g_ghtab);
    gif_out(256);
    ent = px[0];
    for (i = 1; i < n; i++) {
        c = px[i]; fc = ((long)c << 12) + ent; h = (c << 4) ^ ent;
        if (g_ghtab[h] == fc) { ent = g_gctab[h]; continue; }
        if (g_ghtab[h] >= 0) {
            disp = h ? GIF_HS - h : 1;
            for (;;) { if ((h -= disp) < 0) h += GIF_HS; if (g_ghtab[h] == fc) break; if (g_ghtab[h] < 0) break; }
            if (g_ghtab[h] == fc) { ent = g_gctab[h]; continue; }
        }
        gif_out(ent); ent = c;
        if (g_gnext < 4096) { g_gctab[h] = (unsigned short)g_gnext++; g_ghtab[h] = fc; }
        else { memset(g_ghtab, 0xFF, sizeof g_ghtab); g_gnext = 258; g_gclr = 1; gif_out(256); }
    }
    gif_out(ent); gif_out(257);
    if (g_gaccn > 0) gif_byte(g_gacc & 255);
    if (g_gbn) { g_gb[0] = (BYTE)g_gbn; gif_wr(g_gb, g_gbn + 1); }
    m = 0; gif_wr(&m, 1);
}
static int gif_open(const char *path, int w, int h)
{
    BYTE hd[13 + 768 + 19]; int i;
    g_gif = CreateFileA(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if (g_gif == INVALID_HANDLE_VALUE) return 0;
    memcpy(hd, "GIF89a", 6); hd[6] = (BYTE)w; hd[7] = (BYTE)(w >> 8); hd[8] = (BYTE)h; hd[9] = (BYTE)(h >> 8); hd[10] = 0xF7; hd[11] = 0; hd[12] = 0;
    for (i = 0; i < 256; i++) { BYTE *p = hd + 13 + i * 3; int r = i / 42, g = i / 6 % 7, b = i % 6;
        if (i >= 252) r = g = b = 0;
        p[0] = (BYTE)(r * 255 / 5); p[1] = (BYTE)(g * 255 / 6); p[2] = (BYTE)(b * 255 / 5); }
    memcpy(hd + 781, "\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00", 19);   /* endless loop */
    gif_wr(hd, sizeof hd);
    return 1;
}
static void gif_frame(void)   /* v1.09: delay in 1/100 s alternates at 30 frames/s (3, 3, 4) so the clip keeps its length */
{
    BYTE ge[8] = { 0x21, 0xF9, 0x04, 0x00, 5, 0, 0, 0 }, id[10] = { 0x2C, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    ge[4] = (BYTE)((g_tl_n + 1) * 100 / g_tl_fps - g_tl_n * 100 / g_tl_fps);
    id[5] = (BYTE)g_gifw; id[6] = (BYTE)(g_gifw >> 8); id[7] = (BYTE)g_gifh; id[8] = (BYTE)(g_gifh >> 8);
    gif_wr(ge, 8); gif_wr(id, 10);
    gif_lzw(g_gifpx, g_gifw * g_gifh);
}
/* ---- v1.09: time-lapse as MP4 video through Windows Media Foundation (mfplat.dll/mfreadwrite.dll, loaded at runtime):
   Sink Writer with RGB32 input (top-down, converted by Windows), H.265 (HEVC) if Windows has an encoder for it, else H.264
   (High profile). Hardware encoders are allowed. One sample per time-lapse frame, written at once (no frame list). ---- */
typedef HRESULT (WINAPI *PFN_MFStartup)(DWORD, DWORD);
typedef HRESULT (WINAPI *PFN_MFp)(void **);
typedef HRESULT (WINAPI *PFN_MFCreateAttributes)(void **, UINT);
typedef HRESULT (WINAPI *PFN_MFCreateMemoryBuffer)(DWORD, void **);
typedef HRESULT (WINAPI *PFN_MFCreateSinkWriterFromURL)(const WORD *, void *, void *, void **);
typedef HRESULT (WINAPI *PFN_CoInit)(void *, DWORD);
typedef HRESULT (WINAPI *PFN_SetGUID)(void *, const GUID *, const GUID *);
typedef HRESULT (WINAPI *PFN_SetU32)(void *, const GUID *, UINT);
typedef HRESULT (WINAPI *PFN_SetU64)(void *, const GUID *, ULONGLONG);
typedef DWORD (WINAPI *PFN_MFRel)(void *);
static const GUID MFG_MAJOR = { 0x48eba18e, 0xf8c9, 0x4687, { 0xbf, 0x11, 0x0a, 0x74, 0xc9, 0xf9, 0x6a, 0x8f } };
static const GUID MFG_SUBTYPE = { 0xf7e34c9a, 0x42e8, 0x4714, { 0xb7, 0x4b, 0xcb, 0x29, 0xd7, 0x2c, 0x35, 0xe5 } };
static const GUID MFG_BITRATE = { 0x20332624, 0xfb0d, 0x4d9e, { 0xbd, 0x0d, 0xcb, 0xf6, 0x78, 0x6c, 0x10, 0x2e } };
static const GUID MFG_INTERLACE = { 0xe2724bb8, 0xe676, 0x4806, { 0xb4, 0xb2, 0xa8, 0xd6, 0xef, 0xb4, 0x4c, 0xcd } };
static const GUID MFG_FSIZE = { 0x1652c33d, 0xd6b2, 0x4012, { 0xb8, 0x34, 0x72, 0x03, 0x08, 0x49, 0xa3, 0x7d } };
static const GUID MFG_FRATE = { 0xc459a2e8, 0x3d2c, 0x4e44, { 0xb1, 0x32, 0xfe, 0xe5, 0x15, 0x6c, 0x7b, 0xb0 } };
static const GUID MFG_PAR = { 0xc6376a1e, 0x8d0a, 0x4027, { 0xbe, 0x45, 0x6d, 0x9a, 0x0a, 0xd3, 0x9b, 0xb6 } };
static const GUID MFG_STRIDE = { 0x644b4e48, 0x1e02, 0x4516, { 0xb0, 0xeb, 0xc0, 0x1c, 0xa9, 0xd4, 0x9a, 0xc6 } };
static const GUID MFG_PROFILE = { 0xad76a80b, 0x2d5c, 0x4e0b, { 0xb3, 0x75, 0x64, 0xe5, 0x20, 0x13, 0x70, 0x36 } };
static const GUID MFG_HWTRANS = { 0xa634a91c, 0x822b, 0x41b9, { 0xa4, 0x94, 0x4d, 0xe4, 0x64, 0x36, 0x12, 0xb0 } };
static const GUID MFG_VIDEO = { 0x73646976, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
static const GUID MFG_RGB32 = { 0x00000016, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
static const GUID MFG_H264 = { 0x34363248, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
static const GUID MFG_HEVC = { 0x43564548, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
static int g_mf_ld; static PFN_MFp mf_type, mf_sample; static PFN_MFCreateAttributes mf_attr; static PFN_MFCreateMemoryBuffer mf_buf; static PFN_MFCreateSinkWriterFromURL mf_writer;
static void *g_mfw; static DWORD g_mfsi; static int g_mfvw, g_mfvh, g_mffps, g_mfn;
#define MFREL(o) ((PFN_MFRel)VT(o)[2])(o)
static int mf_load(void)   /* once: 1 = Media Foundation usable */
{
    HMODULE p, r, o; PFN_MFStartup st;
    if (g_mf_ld) return g_mf_ld > 0;
    g_mf_ld = -1;
    if (!(p = LoadLibraryA("mfplat.dll")) || !(r = LoadLibraryA("mfreadwrite.dll"))) { logw("MP4: Media Foundation fehlt (Windows N?)"); return 0; }
    st = (PFN_MFStartup)GetProcAddress(p, "MFStartup"); mf_type = (PFN_MFp)GetProcAddress(p, "MFCreateMediaType"); mf_sample = (PFN_MFp)GetProcAddress(p, "MFCreateSample");
    mf_attr = (PFN_MFCreateAttributes)GetProcAddress(p, "MFCreateAttributes"); mf_buf = (PFN_MFCreateMemoryBuffer)GetProcAddress(p, "MFCreateMemoryBuffer");
    mf_writer = (PFN_MFCreateSinkWriterFromURL)GetProcAddress(r, "MFCreateSinkWriterFromURL");
    if (!st || !mf_type || !mf_sample || !mf_attr || !mf_buf || !mf_writer) { logw("MP4: Media-Foundation-Funktionen fehlen"); return 0; }
    if ((o = LoadLibraryA("ole32.dll"))) { PFN_CoInit ci = (PFN_CoInit)GetProcAddress(o, "CoInitializeEx"); if (ci) ci(0, 2 /*APARTMENTTHREADED*/); }   /* already set up: ignored */
    if (st(0x00020070 /*MF_VERSION*/, 0) < 0) { logw("MP4: MFStartup fehlgeschlagen"); return 0; }
    g_mf_ld = 1;
    return 1;
}
static void *mf_vtype(const GUID *sub, int w, int h, int fps, UINT br)   /* video media type; br = 0: RGB32 input (top-down) */
{
    void *t = 0;
    if (mf_type(&t) < 0 || !t) return 0;
    ((PFN_SetGUID)VT(t)[24])(t, &MFG_MAJOR, &MFG_VIDEO); ((PFN_SetGUID)VT(t)[24])(t, &MFG_SUBTYPE, sub);
    ((PFN_SetU32)VT(t)[21])(t, &MFG_INTERLACE, 2 /*PROGRESSIVE*/);
    ((PFN_SetU64)VT(t)[22])(t, &MFG_FSIZE, (ULONGLONG)w << 32 | (UINT)h);
    ((PFN_SetU64)VT(t)[22])(t, &MFG_FRATE, (ULONGLONG)fps << 32 | 1);
    ((PFN_SetU64)VT(t)[22])(t, &MFG_PAR, (ULONGLONG)1 << 32 | 1);
    if (br) { ((PFN_SetU32)VT(t)[21])(t, &MFG_BITRATE, br); if (sub == &MFG_H264) ((PFN_SetU32)VT(t)[21])(t, &MFG_PROFILE, 100 /*HIGH*/); }
    else ((PFN_SetU32)VT(t)[21])(t, &MFG_STRIDE, (UINT)(w * 4));
    return t;
}
static int mf_try(const WORD *wp, int hevc, int w, int h, int fps)
{
    void *a = 0, *wr = 0, *to, *ti; HRESULT hr = -1; char b[120];
    double bpp = hevc ? 0.10 : 0.16;   /* bits per pixel and frame */
    if (mf_attr(&a, 1) >= 0 && a) ((PFN_SetU32)VT(a)[21])(a, &MFG_HWTRANS, 1);
    if (mf_writer(wp, 0, a, &wr) < 0 || !wr) { if (a) MFREL(a); logw("MP4: Datei nicht schreibbar"); return 0; }
    if (a) MFREL(a);
    to = mf_vtype(hevc ? &MFG_HEVC : &MFG_H264, w, h, fps, (UINT)(bpp * w * h * fps));
    ti = mf_vtype(&MFG_RGB32, w, h, fps, 0);
    if (to && ti && (hr = ((HRESULT (WINAPI *)(void *, void *, DWORD *))VT(wr)[3])(wr, to, &g_mfsi)) >= 0)          /* AddStream */
        if ((hr = ((HRESULT (WINAPI *)(void *, DWORD, void *, void *))VT(wr)[4])(wr, g_mfsi, ti, 0)) >= 0)          /* SetInputMediaType */
            hr = ((HRESULT (WINAPI *)(void *))VT(wr)[5])(wr);                                                        /* BeginWriting */
    if (to) MFREL(to); if (ti) MFREL(ti);
    if (hr < 0) { wsprintfA(b, "MP4: %s %dx%d nicht moeglich, hr=0x%08X", hevc ? "H.265" : "H.264", w, h, hr); logw(b); MFREL(wr); return 0; }
    g_mfw = wr;
    return 1;
}
static int mf_open(const char *path, int w, int h, int fps, int hevc)   /* w, h even; hevc: try H.265 first; returns 1, 2 = H.265 */
{
    WORD wp[300]; int i;
    if (!mf_load()) return 0;
    for (i = 0; path[i] && i < 299; i++) wp[i] = (BYTE)path[i];
    wp[i] = 0;
    g_mfvw = w; g_mfvh = h; g_mffps = fps; g_mfn = 0;
    if (hevc && mf_try(wp, 1, w, h, fps)) return 2;
    return mf_try(wp, 0, w, h, fps);
}
static BYTE *mf_lock(void **pb)   /* buffer for the next frame (w*h BGRX, top-down) */
{
    void *b = 0; BYTE *p = 0; DWORD mx, cur;
    *pb = 0;
    if (!g_mfw || mf_buf((DWORD)(g_mfvw * g_mfvh * 4), &b) < 0 || !b) return 0;
    if (((HRESULT (WINAPI *)(void *, BYTE **, DWORD *, DWORD *))VT(b)[3])(b, &p, &mx, &cur) < 0 || !p) { MFREL(b); return 0; }
    *pb = b;
    return p;
}
static void mf_write(void *b)   /* after mf_lock + filling: unlock and append as next frame */
{
    void *s = 0; HRESULT hr = -1; LONGLONG d = 10000000LL / g_mffps;
    ((HRESULT (WINAPI *)(void *))VT(b)[4])(b);                                                    /* Unlock */
    ((HRESULT (WINAPI *)(void *, DWORD))VT(b)[6])(b, (DWORD)(g_mfvw * g_mfvh * 4));              /* SetCurrentLength */
    if (mf_sample(&s) >= 0 && s) {
        ((HRESULT (WINAPI *)(void *, void *))VT(s)[42])(s, b);                                    /* AddBuffer */
        ((HRESULT (WINAPI *)(void *, LONGLONG))VT(s)[36])(s, d * g_mfn);                         /* SetSampleTime */
        ((HRESULT (WINAPI *)(void *, LONGLONG))VT(s)[38])(s, d);                                 /* SetSampleDuration */
        hr = ((HRESULT (WINAPI *)(void *, DWORD, void *))VT(g_mfw)[6])(g_mfw, g_mfsi, s);       /* WriteSample */
        MFREL(s);
    }
    MFREL(b);
    if (hr < 0) { char t[80]; wsprintfA(t, "MP4: WriteSample hr=0x%08X", hr); logw(t); }
    g_mfn++;
}
static void mf_close(void)
{
    HRESULT hr;
    if (!g_mfw) return;
    hr = ((HRESULT (WINAPI *)(void *))VT(g_mfw)[11])(g_mfw);                                      /* Finalize */
    if (hr < 0) { char t[80]; wsprintfA(t, "MP4: Finalize hr=0x%08X", hr); logw(t); }
    MFREL(g_mfw); g_mfw = 0;
}
static void tl_finish(void)
{
    char b[160];
    if (!g_tl_on) return;
    g_tl_on = 0;
    if (g_gif != INVALID_HANDLE_VALUE) { BYTE e = 0x3B; gif_wr(&e, 1); CloseHandle(g_gif); g_gif = INVALID_HANDLE_VALUE; }
    if (g_gifpx) { VirtualFree(g_gifpx, 0, 0x8000); g_gifpx = 0; }
    mf_close();   /* v1.09 */
    wsprintfA(b, "Zeitraffer beendet: %s (%s), %d Bilder", g_tl_name, tl_fmt[g_tl_fi].name, g_tl_n); logw(b);
    g_fcmsg = g_tl_n ? TR("ZEITRAFFER GESPEICHERT (SCREENSHOTS)", "TIME-LAPSE SAVED (SCREENSHOTS)") : TR("ZEITRAFFER OHNE BILDER", "TIME-LAPSE WITHOUT FRAMES"); g_fcmsgt = 180;
}
static void tl_init(int w, int h)   /* v1.09: first frame: open GIF and/or MP4 with the size of the grabbed image */
{
    char path[300], b[160]; int f = tl_fmt[g_tl_fi].f, vw, vh;
    g_tl_init = 1;
    wsprintfA(path, "%s" MODDIR "screenshots", g_dir); CreateDirectoryA(path, 0);
    if (f & 1) {
        g_gifw = tl_wid[g_tl_wi]; if (g_gifw > w) g_gifw = w; g_gifh = h * g_gifw / w; if (g_gifh < 1) g_gifh = 1;
        g_gifpx = VirtualAlloc(0, (DWORD)(g_gifw * g_gifh), 0x3000, 0x04);
        wsprintfA(path, "%s" MODDIR "screenshots\%s.gif", g_dir, g_tl_name);
        if (!g_gifpx || !gif_open(path, g_gifw, g_gifh)) { logw("Zeitraffer: GIF nicht schreibbar"); if (g_gifpx) { VirtualFree(g_gifpx, 0, 0x8000); g_gifpx = 0; } }
    }
    if (f & 2) {
        vw = tl_vwid[g_tl_vi]; if (!vw || vw > w) vw = w; vh = (int)((double)h * vw / w);
        vw &= ~1; vh &= ~1;
        wsprintfA(path, "%s" MODDIR "screenshots\%s.mp4", g_dir, g_tl_name);
        if (vw >= 16 && vh >= 16) g_tl_mp4 = mf_open(path, vw, vh, g_tl_fps, (f & 4) != 0);
        wsprintfA(b, "Zeitraffer MP4 %dx%d %d B/s: %s", vw, vh, g_tl_fps, g_tl_mp4 == 2 ? "H.265" : g_tl_mp4 ? "H.264" : "nicht moeglich"); logw(b);
        if ((f & 4) && g_tl_mp4 == 1) { g_fcmsg = TR("KEIN H.265-ENCODER - MP4 WIRD H.264", "NO H.265 ENCODER - MP4 USES H.264"); g_fcmsgt = 240; }
    }
}
static void tl_vframe(const BYTE *rgb, int w, int h)   /* v1.09: PNG rows (filter byte + RGB) -> BGRX in the MP4 size (4-sample average when smaller) */
{
    void *bf; BYTE *p = mf_lock(&bf); int x, y, k, vw = g_mfvw, vh = g_mfvh, st = w * 3 + 1;
    if (!p) return;
    for (y = 0; y < vh; y++) {
        int ya = y * h / vh, yb = ((2 * y + 1) * h) / (2 * vh); const BYTE *ra, *rb; BYTE *d = p + y * vw * 4;
        if (yb >= h) yb = h - 1;
        ra = rgb + ya * st + 1; rb = rgb + yb * st + 1;
        for (x = 0; x < vw; x++, d += 4) {
            int xa = x * w / vw, xb = ((2 * x + 1) * w) / (2 * vw);
            if (xb >= w) xb = w - 1;
            if (vw == w && vh == h) { d[0] = ra[xa * 3 + 2]; d[1] = ra[xa * 3 + 1]; d[2] = ra[xa * 3]; }
            else for (k = 0; k < 3; k++) d[2 - k] = (BYTE)((ra[xa * 3 + k] + ra[xb * 3 + k] + rb[xa * 3 + k] + rb[xb * 3 + k] + 2) >> 2);
            d[3] = 0;
        }
    }
    mf_write(bf);
}
static void tl_frame(void *dev, int inscene)   /* grab (v1.21: inscene = back buffer before the menus, else front buffer after Present of a prepared frame), then GIF (downscale + dither) and/or MP4, optional PNG */
{
    static const BYTE bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    int w, h, x, y, k; BYTE *rgb; char path[300];
    if (!g_tl_on) return;
    if (inscene) { if (!(rgb = bb_grab(dev, &w, &h))) { g_tl_bbfail = 1; logw("Zeitraffer: Backbuffer nicht lesbar (MSAA?), Bilder ueber Screenshot-Frames"); return; } }
    else if (!(rgb = fb_grab(dev, &w, &h))) { tl_finish(); return; }
    if (!g_tl_init) { tl_init(w, h); if (g_gif == INVALID_HANDLE_VALUE && !g_tl_mp4) { VirtualFree(rgb, 0, 0x8000); tl_finish(); return; } }
    if (g_gif != INVALID_HANDLE_VALUE) {
        for (y = 0; y < g_gifh; y++) {
            int ya = y * h / g_gifh, yb = ((2 * y + 1) * h) / (2 * g_gifh); const BYTE *ra, *rb;
            if (yb >= h) yb = h - 1;
            ra = rgb + ya * (w * 3 + 1) + 1; rb = rgb + yb * (w * 3 + 1) + 1;
            for (x = 0; x < g_gifw; x++) {
                int xa = x * w / g_gifw, xb = ((2 * x + 1) * w) / (2 * g_gifw), c[3], q[3], dt = 2 * bay[(y & 3) * 4 + (x & 3)] + 1;
                if (xb >= w) xb = w - 1;
                for (k = 0; k < 3; k++) c[k] = (ra[xa * 3 + k] + ra[xb * 3 + k] + rb[xa * 3 + k] + rb[xb * 3 + k] + 2) >> 2;
                q[0] = (c[0] * 5 * 32 + dt * 255) / (255 * 32); q[1] = (c[1] * 6 * 32 + dt * 255) / (255 * 32); q[2] = (c[2] * 5 * 32 + dt * 255) / (255 * 32);
                if (q[0] > 5) q[0] = 5; if (q[1] > 6) q[1] = 6; if (q[2] > 5) q[2] = 5;
                g_gifpx[y * g_gifw + x] = (BYTE)(q[0] * 42 + q[1] * 6 + q[2]);
            }
        }
        gif_frame();
    }
    if (g_tl_mp4) tl_vframe(rgb, w, h);   /* v1.09 */
    if (g_tl_png) {
        wsprintfA(path, "%s" MODDIR "screenshots\%s", g_dir, g_tl_name); CreateDirectoryA(path, 0);
        wsprintfA(path, "%s" MODDIR "screenshots\%s\frame_%04d.png", g_dir, g_tl_name, g_tl_n);
        png_write(path, rgb, w, h);
    }
    VirtualFree(rgb, 0, 0x8000);
    g_tl_n++;
    if (g_tl_n >= g_tl_total) tl_finish();
}
/* v0.96: g_mm_mid = minimap outline/frame/coordinates already drawn before the mouse cursor this frame */
static void draw_overlay(void *dev, int mid)   /* mid = 1: only the minimap parts, inside the game scene (before the cursor) */
{
    DWORD rs_old[NRS], ts_old[4], ts1c, ts1a, vs, ps = 0; void *tex = 0; unsigned i;

    DWORD vpo[6], vpf[6]; int vpok;
    g_dev = dev;
    if (!mid) { if (FX_WANT()) fx_copy(dev); else g_fx_ok = 0; }   /* v1.07: copy the image before the overlay scene */
    if (!mid && ((PFN_v)VT(dev)[D_BeginScene])(dev) < 0) return;
    fb_sync(dev); g_qs = 1;   /* v1.34 */
    g_in_overlay = 1; if (g_es_pass) g_es_pass(1);   /* v1.05 */
    vpok = o_GVP && o_SVP && o_GVP(dev, vpo) >= 0;
    if (vpok) { vpf[0] = vpf[1] = 0; vpf[2] = g_bbw; vpf[3] = g_bbh; ((float *)vpf)[4] = 0; ((float *)vpf)[5] = 1; o_SVP(dev, vpf); }
    for (i = 0; i < NRS; i++) ((PFN_up)VT(dev)[D_GetRenderState])(dev, rs_ids[i], &rs_old[i]);
    for (i = 0; i < 4; i++) ((PFN_uup)VT(dev)[D_GetTSS])(dev, 0, ts_ids[i], &ts_old[i]);
    ((PFN_uup)VT(dev)[D_GetTSS])(dev, 1, 1, &ts1c); ((PFN_uup)VT(dev)[D_GetTSS])(dev, 1, 4, &ts1a);
    ((PFN_upp)VT(dev)[D_GetTexture])(dev, 0, &tex);
    ((PFN_p)VT(dev)[D_GetVertexShader])(dev, &vs);
    ((PFN_p)VT(dev)[D_GetPixelShader])(dev, &ps);

    for (i = 0; i < NRS; i++) ((PFN_uu)VT(dev)[D_SetRenderState])(dev, rs_ids[i], rs_val[i]);
    for (i = 0; i < 4; i++) ((PFN_uuu)VT(dev)[D_SetTSS])(dev, 0, ts_ids[i], ts_val[i]);
    ((PFN_uuu)VT(dev)[D_SetTSS])(dev, 1, 1, 1); ((PFN_uuu)VT(dev)[D_SetTSS])(dev, 1, 4, 1); /* DISABLE */
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, 0);
    ((PFN_u)VT(dev)[D_SetPixelShader])(dev, 0);
    ((PFN_u)VT(dev)[D_SetVertexShader])(dev, 0x44 /*XYZRHW|DIFFUSE*/);

    g_s = cfg.scale ? cfg.scale : (g_bbh / 480 > 1 ? g_bbh / 480 : 1);
    if (cfg.menubars && cfg.horplus && g_menu_a > 0.5f) {           /* menu: black sides (pillarbox) */
        float cw = g_bbh * g_menu_a, x0 = (g_bbw - cw) * 0.5f;
        if (x0 > 1) { rect(0, 0, x0 + 1, (float)g_bbh + 1, 0xFF000000); rect(x0 + cw, 0, x0 + 1, (float)g_bbh + 1, 0xFF000000); }
    }
    if (!mid && FX_WANT()) fx_draw();   /* v1.07: soft focus / tilt-shift before the colour correction */
    if (!mid && g_menu_a < 0.5f && (ph_sty[EF(style)].tint || ph_sty[EF(style)].lift)) ph_tint();   /* v1.10 */
    if (g_cc_on && g_menu_a < 0.5f && !mid) cc_draw();   /* v0.79: colour correction first, the mod's own displays stay unchanged */
    if (!mid && (g_photo || g_cc_on) && g_menu_a < 0.5f) ph_post();   /* v1.10: film grain, frame bars */
    if (!mid && g_tl_due) { g_tl_due = 0; if (g_tl_on) tl_frame(dev, 1); }   /* v1.21: time-lapse frame before menus and displays */
    if (!mid && g_shot <= 0 && g_fx_ok && FX_WANT() && g_fx_tilt && g_cc_on && (int)(g_fx_markt - GetTickCount()) > 0) fx_mark();   /* v1.09 */
    if (g_mm_seen && g_mm_on && (g_mm_frame || g_mm_kontur) && g_menu_a < 0.5f && !g_photo && (mid || !g_mm_mid)) mm_frame();
    if (g_mm_seen && g_mm_on && g_mm_koord && g_menu_a < 0.5f && !g_photo && (mid || !g_mm_mid)) mm_coords();
    if (mid) goto done;   /* v0.96 */
    if (g_shot > 0 && !g_shot_menu) { if (g_shotlabel && !g_shot_tl) shot_label(); if (g_es_render) g_es_render(dev, 0, 0, ESR_SKIP); }   /* v0.81: screenshot frames: only the settings label, no menu/displays */
    else {   int hide = HUD_HIDDEN && g_menu_a < 0.5f;   /* v0.48: HUD off -> info bar/graph hidden too (menu stays); v0.79: photo mode too */
        if (g_ftg_on && (!hide || cfg.visible)) ftg_draw(g_s, !cfg.visible && cfg.info ? 15 * g_s : 2 * g_s);
        if (g_stat_on && (!hide || cfg.visible)) stat_draw(g_s, 4 * g_s);   /* v0.68 */
        if (cfg.visible && g_sub == 9 && g_shotlabel) shot_label();   /* v0.86: preview while the SCREENSHOTS menu is open (draggable) */
        if (cfg.visible) hud_drags(g_s);   /* v1.02: the menu itself is an EmberSight panel */
        else { if (cfg.info && !hide) info_bar(g_s); fc_hud(g_s); }   /* v0.59 */
        flush();
        if (g_es_render) g_es_render(dev, g_bbw, g_bbh, ESR_INSCENE);   /* v1.02: EmberSight panels (all mods) on top, native resolution */
    }
done:
    flush();

    for (i = 0; i < NRS; i++) ((PFN_uu)VT(dev)[D_SetRenderState])(dev, rs_ids[i], rs_old[i]);
    for (i = 0; i < 4; i++) ((PFN_uuu)VT(dev)[D_SetTSS])(dev, 0, ts_ids[i], ts_old[i]);
    ((PFN_uuu)VT(dev)[D_SetTSS])(dev, 1, 1, ts1c); ((PFN_uuu)VT(dev)[D_SetTSS])(dev, 1, 4, ts1a);
    ((PFN_upv)VT(dev)[D_SetTexture])(dev, 0, tex);
    if (tex) ((PFN_v)VT(tex)[D_Release])(tex);
    ((PFN_u)VT(dev)[D_SetPixelShader])(dev, ps);
    ((PFN_u)VT(dev)[D_SetVertexShader])(dev, vs);
    if (vpok) o_SVP(dev, vpo);
    g_in_overlay = 0; if (g_es_pass) g_es_pass(0);
    fb_sync(dev); fb_unknown();
    if (mid) { if (o_SSS && g_ss_vb) o_SSS(dev, 0, g_ss_vb, g_ss_stride); return; }   /* v0.96: DrawPrimitiveUP reset stream 0 */
    if (g_fog_dirty) fog_apply(dev);   /* v0.60 */
    ((PFN_v)VT(dev)[D_EndScene])(dev);
}

static int g_kd1, g_kd2;
static void poll_keys(void)
{
    DWORD pid = 0; int d1, d2;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId()) { g_kd1 = g_kd2 = 0; return; }
    d1 = (GetAsyncKeyState(cfg.key) & 0x8000) != 0;
    d2 = (GetAsyncKeyState(cfg.mousekey) & 0x8000) != 0;
    { static int kd3; int d3 = (GetAsyncKeyState(cfg.capkey) & 0x8000) != 0; if (g_dbg_frame && d3 && !kd3) g_capreq = 1; kd3 = d3; }
    (void)d2;   /* v31: only one key now: menu open = overlay mouse active, closed = game mouse */
    if (g_keycap) {   /* v0.46: first wait until all keys are released, then take the first newly pressed key */
        static int armed; int vk, down = 0;
        if (!cfg.visible) { g_keycap = armed = 0; }
        else {
            for (vk = 8; vk < 0xFF && !down; vk++) {
                if (vk == 0x10 || vk == 0x11 || vk == 0x12) continue;   /* generic Shift/Ctrl/Alt (the L/R variant comes separately) */
                if (GetAsyncKeyState(vk) & 0x8000) down = vk;
            }
            if (!armed) { if (!down) armed = 1; }
            else if (down) {
                int was = g_keycap; armed = 0; g_keycap = 0;
                if (down != 0x1B && down != cfg.capkey && down != 0x21) {
                    if (was == 5 && down != cfg.key && down != g_hudkey && down != g_fckey && down != g_photokey) {   /* v0.81: screenshot key */
                        g_shotkey = down; g_shkeyname[0] = 0; save_ini_int("Overlay", "ShotKey", down); g_kdsh = 1;
                        { char b[64]; wsprintfA(b, "Screenshot-Taste neu: VK 0x%02X", down); logw(b); }
                    } else if (was == 4 && down != cfg.key && down != g_hudkey && down != g_fckey && down != g_shotkey) {   /* v0.79: photo mode key */
                        g_photokey = down; g_phkeyname[0] = 0; save_ini_int("Overlay", "PhotoKey", down); g_kdph = 1;
                        { char b[64]; wsprintfA(b, "Fotomodus-Taste neu: VK 0x%02X", down); logw(b); }
                    } else if (was == 3 && down != cfg.key && down != g_hudkey && down != g_photokey && down != g_shotkey) {   /* v0.59: Free Cam key */
                        g_fckey = down; g_fckeyname[0] = 0; save_ini_int("Overlay", "FreeCamKey", down); g_kdfc = 1;
                        { char b[64]; wsprintfA(b, "Free-Cam-Taste neu: VK 0x%02X", down); logw(b); }
                    } else if (was == 2 && down != cfg.key && down != g_fckey && down != g_photokey && down != g_shotkey) {   /* v0.48: HUD key */
                        g_hudkey = down; g_hudkeyname[0] = 0; save_ini_int("Overlay", "HudKey", down);
                        { char b[64]; wsprintfA(b, "HUD-Taste neu: VK 0x%02X", down); logw(b); }
                    } else if (was == 1 && down != g_hudkey && down != g_fckey && down != g_photokey && down != g_shotkey) {
                        cfg.key = down; g_keyname[0] = 0; save_ini_int("Overlay", "ToggleKey", down);
                        { char b[64]; wsprintfA(b, "Menue-Taste neu: VK 0x%02X", down); logw(b); }
                    }
                }
                d1 = 1;   /* the same key press must not close the menu */
                g_kdh = 1;
            }
        }
        g_kd1 = (GetAsyncKeyState(cfg.key) & 0x8000) != 0 || d1; g_kd2 = d2;
        return;
    }
    {   /* v0.48: HUD off/on (only in game, menus stay visible) */
        int dh = g_hudkey && (GetAsyncKeyState(g_hudkey) & 0x8000) != 0;
        if (dh && !g_kdh) g_hudoff = !g_hudoff;
        g_kdh = dh;
    }
    {   /* v0.59: Free Cam on/off */
        int df = g_fckey && (GetAsyncKeyState(g_fckey) & 0x8000) != 0;
        if (df && !g_kdfc) fc_set(!g_fc);
        g_kdfc = df;
    }
    {   /* v0.79: photo mode on/off (only in free cam) */
        int dp = g_photokey && (GetAsyncKeyState(g_photokey) & 0x8000) != 0;
        if (dp && !g_kdph) {
            if (!g_fc) { g_fcmsg = TR("FOTOMODUS: ERST FREE CAM EINSCHALTEN", "PHOTO MODE: TURN ON FREE CAM FIRST"); g_fcmsgt = 180; }
            else { g_photo = !g_photo; g_fchud = 0; g_fcmsg = g_photo ? TR("FOTOMODUS AN", "PHOTO MODE ON") : TR("FOTOMODUS AUS", "PHOTO MODE OFF"); g_fcmsgt = 60;
                   logw(g_photo ? "Fotomodus an" : "Fotomodus aus"); }
        }
        g_kdph = dp;
    }
    {   /* v0.81: screenshot */
        int ds = g_shotkey && (GetAsyncKeyState(g_shotkey) & 0x8000) != 0;
        if (ds && !g_kdsh && !g_shot) { g_shot = 3; g_shot_menu = (GetAsyncKeyState(0x10) & 0x8000) != 0; }   /* v1.23: Shift = with menus */
        if (g_shot_mt && (int)(GetTickCount() - g_shot_mt) >= 0 && !g_shot) { g_shot_mt = 0; g_shot = 3; g_shot_menu = 1; }
        g_kdsh = ds;
    }
    if (d1 && !g_kd1) {   /* v1.03: hub mode: the menu opens in EmberSight (Insert); v1.08: single mode: menu key opens/closes the window */
        if (g_es_single) g_es_show("dragongfx", -1);
        else if (!g_es_render) { static int w; if (!w) { w = 1; logw("Menue-Taste: embersight.dll fehlt, kein Menue"); } } }
    g_kd1 = d1; g_kd2 = d2;
}

static DWORD g_main_tid;
static LONGLONG qpc_now(void) { LONGLONG t; QueryPerformanceCounter(&t); return t; }
static void WINAPI hk_Sleep(DWORD ms)    /* game Sleep (IAT 0x61B0C0): measure the main thread's wait time */
{
    DWORD ra = (DWORD)__builtin_return_address(0); LONGLONG t0;
    if (GetCurrentThreadId() != g_main_tid) { Sleep(ms); return; }
    t0 = qpc_now(); Sleep(ms);
    { DWORD us = (DWORD)((double)(qpc_now() - t0) * 1e6 / (double)g_tf); g_st_sl_n++; g_st_sl_us += us; if (us > g_st_sl_max) { g_st_sl_max = us; g_st_sl_ra = ra; } }
}
static DWORD WINAPI hk_WFSO(HANDLE h, DWORD ms)   /* IAT 0x61B0E4 */
{
    DWORD ra = (DWORD)__builtin_return_address(0), r; LONGLONG t0;
    if (GetCurrentThreadId() != g_main_tid) return WaitForSingleObject(h, ms);
    t0 = qpc_now(); r = WaitForSingleObject(h, ms);
    { DWORD us = (DWORD)((double)(qpc_now() - t0) * 1e6 / (double)g_tf); g_st_w_n++; g_st_w_us += us; if (us > g_st_w_max) { g_st_w_max = us; g_st_w_ra = ra; } }
    return r;
}
static void iat_hooks(void)
{
    struct { DWORD va; void *fn; } t[2] = { { 0x61B0C0, (void *)hk_Sleep }, { 0x61B0E4, (void *)hk_WFSO } };
    int i; DWORD op;
    for (i = 0; i < 2; i++) {
        void **slot = (void **)t[i].va;
        VirtualProtect(slot, 4, 0x04, &op); *slot = t[i].fn; VirtualProtect(slot, 4, op, &op);
    }
    logw("IAT-Hooks Sleep/WaitForSingleObject aktiv (Messung)");
}
static void prof_on_present(void); static volatile int g_prof_on, g_fs_mark, g_auto_dump;
/* v1.31: what makes about every 8th frame slow? Section times of slow frames (0) and of the normal frames next to them (1) */
static double g_ftm[2][6], g_ftd[2][3]; static DWORD g_ftn[2], g_ftgap[32], g_ftms[32], g_ftmod[8]; static LONGLONG g_ftfirst;
static void ft_first(void) { g_ftfirst = qpc_now(); }
static void ft_frame(int c, LONGLONG prev, LONGLONG tin, LONGLONG tov, LONGLONG t0, LONGLONG t1, LONGLONG t2, int fc)
{
    static int gap; static LONGLONG last; LONGLONG f = g_ftfirst > prev && g_ftfirst < tin ? g_ftfirst : tin; double k = 1000.0 / (double)g_tf;
    g_ftfirst = 0; gap++;
    if (c < 0) return;
    g_ftn[c]++;
    g_ftm[c][0] += (double)(f - prev) * k; g_ftm[c][1] += (double)(tin - f) * k; g_ftm[c][2] += (double)(tov - tin) * k;
    g_ftm[c][3] += (double)(t0 - tov) * k; g_ftm[c][4] += (double)(t1 - t0) * k; g_ftm[c][5] += (double)(t2 - t1) * k;
    g_ftd[c][0] += g_st_draw; g_ftd[c][1] += g_st_prim; g_ftd[c][2] += g_st_lock;
    if (!c) {
        int ms = last ? (int)((double)(t2 - last) * k / 10.0) : 31;
        g_ftgap[gap > 31 ? 31 : gap]++; g_ftms[ms > 31 ? 31 : ms]++; g_ftmod[fc & 7]++; gap = 0; last = t2;
    }
}
static HRESULT WINAPI hk_Present(void *dev, const void *a, const void *b, HWND w, const void *r)
{
    static int fc; LONGLONG tin = qpc_now(), tov;   /* v1.31: section times for the auto profile */
    fb_sync(dev); g_qs = 1; fb_ibk = 0;   /* v1.34 */
    fps_tick(); prof_on_present(); land_update(); stat_tick();   /* v0.64, v0.68 */
    memcpy(g_shc_seen, g_shc_cnt, sizeof(g_shc_seen)); memset(g_shc_cnt, 0, sizeof(g_shc_cnt));   /* v0.94 */
    if ((++fc & 63) == 0) window_fix();
    if ((fc & 7) == 0) mouse_catch();
    poll_keys();
    es_poll();   /* v1.02: overlay mouse and language from EmberSight */
    g_af_cur = -1;   /* v1.29: set again once per frame */
    if (g_af_dirty) af_apply(dev);   /* v1.27 */
    fc_tick();   /* v0.59 */
    ph_tick();   /* v1.06: photo mode time of day / game speed */
    rb_tick();   /* v1.27: rainbow */
    if (g_capturing) { g_capturing = 0; cap_flush(); }
    tov = qpc_now();
    if (g_shot > 0 || g_tl_due || cfg.visible || cfg.info || g_ftg_on || g_stat_on || g_cc_on || (g_fc && g_fchud > 0 && g_fchelp) || g_fcmsgt > 0 || (cfg.menubars && g_menu_a > 0.5f) || (g_mm_seen && g_mm_on && (g_mm_frame || g_mm_kontur || g_mm_koord)) || g_es_render) draw_overlay(dev, 0);   /* v1.02: every frame with EmberSight */
    g_mm_mid = 0;   /* v0.96 */
    g_mm_seen = 0; g_mm_act = 0;
    if (g_capreq) { g_capreq = 0; g_capturing = 1; g_caplen = 0; capw("FRAME-AUFZEICHNUNG"); { char b[64]; wsprintfA(b, "menu_a=%d (x1000) spiel=%dx%d", (int)(g_menu_a * 1000), g_gw, g_gh); capw(b); } { char b[64]; int i, n = 0; for (i = 0; i < g_nvbs; i++) if (g_vbs[i].vb) n++; wsprintfA(b, "VB-Eintraege %d/%d  rt_bb=%d bbsurf=%08X", n, g_nvbs, g_rt_bb, (DWORD)g_bbsurf); capw(b); } }
    {
        static LONGLONG tend; static int nlog, iat; static double avg = 5; LONGLONG t0, t1, t2; HRESULT hr; double work, pres;
        if (!iat) { iat = 1; iat_hooks(); }
        QueryPerformanceCounter(&t0);
        fps_limit();
        if (g_scale_on) { a = 0; b = 0; }               /* whole backbuffer into the whole window */
        QueryPerformanceCounter(&t1);
        hr = o_Present(dev, a, b, w, r);
        if (g_shot > 0 && --g_shot == 0) { if (hr >= 0) { if (g_shot_tl) tl_frame(dev, 0); else shot_save(dev); } g_shot_tl = 0; g_shot_menu = 0; }   /* v0.81: after the 3rd prepared frame; v1.07: time-lapse frame */
        QueryPerformanceCounter(&t2);
        work = tend ? (double)(t0 - tend) * 1000.0 / (double)g_tf : 0; pres = (double)(t2 - t1) * 1000.0 / (double)g_tf;
        {   /* v25: first 30 slow frames individually, then one line per phase; hitches (>= 200 ms) only as frame pause */
            static int ph_n, ph_fast, nph; static LONGLONG ph_a, ph_e; static double ph_sum, ph_min, ph_max; static double ph_draw, ph_prim;
            double ft = work + pres; int slow = tend && ft >= 25.0, hitch = slow && ft >= 200.0;
            if (slow && !hitch) {
                if (nlog < 30) { char l[320]; nlog++;
                    wsprintfA(l, "Langsames Bild: Spiel %d ms, Present %d ms (normal %d ms) | Draws %u, Dreiecke %u, VB-Locks %u | Sleep %ux %u ms (max %u ms bei %08X) | Wait %ux %u ms (max %u ms bei %08X) | BB-Lock %u",
                        (int)work, (int)pres, (int)avg, g_st_draw, g_st_prim, g_st_lock, g_st_sl_n, g_st_sl_us / 1000, g_st_sl_max / 1000, g_st_sl_ra,
                        g_st_w_n, g_st_w_us / 1000, g_st_w_max / 1000, g_st_w_ra, g_st_bbl); logw(l); }
                if (!ph_n) { ph_a = tend; ph_sum = 0; ph_min = 1e9; ph_max = 0; ph_draw = ph_prim = 0; }
                ph_n++; ph_fast = 0; ph_e = t2; ph_sum += ft; if (ft < ph_min) ph_min = ft; if (ft > ph_max) ph_max = ft;
                ph_draw += g_st_draw; ph_prim += g_st_prim;
            } else if (ph_n && ++ph_fast >= 15) {
                if (nph < 2000) { char l[240]; nph++;
                    wsprintfA(l, "Langsame Phase: %d Bilder in %d ms (ab %d s), Bild avg %d ms (min %d, max %d), Draws avg %d, Dreiecke avg %d",
                        ph_n, (int)((double)(ph_e - ph_a) * 1000.0 / (double)g_tf), (int)((double)(ph_a - g_t0) / (double)g_tf),
                        (int)(ph_sum / ph_n), (int)ph_min, (int)ph_max, (int)(ph_draw / ph_n), (int)(ph_prim / ph_n)); logw(l); }
                ph_n = 0; g_auto_dump = 1;
            }
            if (!slow) avg = avg * 0.98 + ft * 0.02;
            if (!g_sh_act && tend && ft < 100.0) g_ftbase = g_ftbase * 0.95 + ft * 0.00005; g_sh_act = 0;
            if (tend) fb_frame(dev, ft, slow && !hitch);   /* v1.34 */
            if (g_auto && tend) ft_frame(slow && !hitch ? 0 : !slow && ph_n ? 1 : -1, tend, tin, tov, t0, t1, t2, fc);   /* v1.31 */
            g_fs_mark = hitch ? 3 : slow ? 1 : ph_n ? 4 : 2;   /* 4 = normal frame next to slow ones (v1.31) */
        }
        g_st_draw = g_st_prim = g_st_lock = g_st_lockb = g_st_copyb = g_st_tex = 0;
        g_st_bbl = g_st_sl_n = g_st_sl_us = g_st_sl_ra = g_st_sl_max = g_st_w_n = g_st_w_us = g_st_w_ra = g_st_w_max = 0;
        tend = t2;
        return hr;
    }
}

static HRESULT WINAPI hk_Reset(void *dev, void *pp)
{
    DWORD *p = (DWORD *)pp, ow = p ? p[0] : 0, oh = p ? p[1] : 0, orate = p ? p[11] : 0; HRESULT hr;
    fb_n = 0; fb_unknown();   /* v1.34 */
    if (p && g_fs_force_win) { p[7] = 1; p[11] = 0; p[12] = 0; }   /* v0.70: fullscreen was not possible */
    if (g_scale_on && p && ow && oh) { g_gw = ow; g_gh = oh; g_sx = (float)cfg.res_w / ow; g_sy = (float)cfg.res_h / oh; p[0] = cfg.res_w; p[1] = cfg.res_h;
        if (!p[7]) p[11] = g_fs_rate > 0 ? (DWORD)g_fs_rate : 0; }
    twins_release_all(); mm_release_all(); mmt_release_all(); fx_release(); g_fx_fail = 0;   /* v0.96, v1.07 */
    hr = o_Reset(dev, pp);
    { char b[80]; int i, n = 0; for (i = 0; i < g_nvbs; i++) if (g_vbs[i].vb) n++; wsprintfA(b, "Reset hr=0x%08X (VB-Eintraege %d)", hr, n); logw(b); }
    if (g_scale_on && p && ow && oh) { p[0] = ow; p[1] = oh; if (!g_fs_force_win) p[11] = orate; }
    if (hr >= 0 && p) { g_bbw = g_scale_on ? cfg.res_w : ow; g_bbh = g_scale_on ? cfg.res_h : oh; window_fix(); grab_backbuffer(dev); }
    if (hr >= 0) { int i; for (i = 0; i < 8; i++) g_af_req[i] = 1; g_af_dirty = 1; }   /* v1.27: Reset sets all states to their defaults */
    return hr;
}

static HRESULT WINAPI hk_CreateDevice(void *d3d, UINT ad, DWORD type, HWND wnd, DWORD flags, void *pp, void **out)
{
    char buf[160]; DWORD *p = (DWORD *)pp;   /* D3DPRESENT_PARAMETERS: W, H, Fmt, Count, MS, Swap, hwnd, Windowed */
    HRESULT hr;
    DWORD ow = p[0], oh = p[1];
    DWORD orate = p[11];
    g_hwnd = p[6] ? (HWND)p[6] : wnd;
    if (g_fs_force_win) { p[7] = 1; p[11] = 0; p[12] = 0; }
    if (p[7]) window_fix();
    if (g_scale_on) { p[0] = cfg.res_w; p[1] = cfg.res_h; if (!p[7]) p[11] = g_fs_rate > 0 ? (DWORD)g_fs_rate : 0; }   /* v0.70: fullscreen as well */
    hr = o_CreateDevice(d3d, ad, type, wnd, flags, pp, out);
    if (hr < 0 && !p[7] && p[11]) {                            /* v0.70: fullscreen without a fixed refresh rate */
        char b[80]; wsprintfA(b, "CreateDevice Vollbild hr=0x%08X mit %u Hz -> Standard-Bildrate", hr, p[11]); logw(b);
        p[11] = 0; hr = o_CreateDevice(d3d, ad, type, wnd, flags, pp, out);
    }
    if (hr < 0 && !p[7]) {                                     /* v0.70: fullscreen fails -> borderless window */
        char b[80]; wsprintfA(b, "CreateDevice Vollbild hr=0x%08X -> randloses Fenster", hr); logw(b);
        g_fs_force_win = 1; cfg.mode = 2; cfg.borderless = 1; p[7] = 1; p[11] = 0; p[12] = 0; window_fix();
        hr = o_CreateDevice(d3d, ad, type, wnd, flags, pp, out);
    }
    if (hr < 0 && p[4]) {                                      /* fallback: without anti-aliasing */
        char b[80]; wsprintfA(b, "CreateDevice hr=0x%08X mit MSAA %u -> neuer Versuch ohne", hr, p[4]); logw(b);
        p[4] = 0; hr = o_CreateDevice(d3d, ad, type, wnd, flags, pp, out);
        if (hr >= 0) reg_set_int("MultiSampling", 0);
    }
    if (g_scale_on) { p[0] = ow; p[1] = oh; if (!g_fs_force_win) p[11] = orate; }
    wsprintfA(buf, "CreateDevice hr=0x%08X %ux%u fmt=%u windowed=%u flags=0x%X ms=%u swap=%u ppflags=0x%X zfmt=%u", hr, p[0], p[1], p[2], p[7], flags, p[4], p[5], p[10], p[9]);
    logw(buf);
    if (hr >= 0 && out && *out) {
        void *old;
        g_bbw = g_scale_on ? cfg.res_w : (p[0] ? p[0] : 640); g_bbh = g_scale_on ? cfg.res_h : (p[1] ? p[1] : 480);
        if ((old = hook_slot(VT(*out), 15, (void *)hk_Present))) { o_Present = (PFN_Present)old; logw("Present-Hook aktiv"); }
        if ((old = hook_slot(VT(*out), 14, (void *)hk_Reset))) o_Reset = (PFN_Reset)old;
        hook_draws(*out);
        grab_backbuffer(*out);
        if (!g_ndivt) init_input(p[6] ? (HWND)p[6] : wnd);
    }
    return hr;
}

/* v0.70: fullscreen with HUD scaling. The game checks its (virtual) resolution against EnumAdapterModes ->
   adapter 0 reports an additional mode g_gw x g_gh; CreateDevice/Reset then set the real resolution. */
typedef UINT (WINAPI *PFN_GAMC)(void*, UINT);
typedef HRESULT (WINAPI *PFN_EAM)(void*, UINT, UINT, DWORD*);
static PFN_GAMC o_GAMC; static PFN_EAM o_EAM; static int g_fake_mode;
static UINT WINAPI hk_GAMC(void *d, UINT ad) { UINT n = o_GAMC(d, ad); return n + (ad == 0 && g_fake_mode ? 1 : 0); }
static HRESULT WINAPI hk_EAM(void *d, UINT ad, UINT m, DWORD *dm)
{
    if (ad == 0 && g_fake_mode && dm && m == o_GAMC(d, ad)) { dm[0] = g_gw; dm[1] = g_gh; dm[2] = g_fs_rate > 0 ? g_fs_rate : 60; dm[3] = 22 /*X8R8G8B8*/; return 0; }
    return o_EAM(d, ad, m, dm);
}
static void fs_mode_setup(void *d3d)
{
    UINT n, i; DWORD dm[4]; char b[128]; void *o; int found = 0;
    if (!cfg.res_on || cfg.mode != 0 || !g_scale_on || o_GAMC) return;
    n = ((PFN_GAMC)VT(d3d)[6])(d3d, 0);
    for (i = 0; i < n; i++)
        if (((PFN_EAM)VT(d3d)[7])(d3d, 0, i, dm) >= 0 && dm[0] == (DWORD)cfg.res_w && dm[1] == (DWORD)cfg.res_h) {
            found = 1; if (dm[3] == 22 && (int)dm[2] > g_fs_rate) g_fs_rate = dm[2]; }
    if (!found) {
        wsprintfA(b, "Vollbild: %dx%d vom Monitor nicht unterstuetzt -> randloses Fenster", cfg.res_w, cfg.res_h); logw(b);
        g_fs_force_win = 1; cfg.mode = 2; cfg.borderless = 1; set_game_registry(); return;
    }
    if (g_gw == cfg.res_w && g_gh == cfg.res_h) return;   /* v0.87: HUD 100 % -> the game resolution is a real mode, no extra mode */
    if ((o = hook_slot(VT(d3d), 6, (void *)hk_GAMC))) o_GAMC = (PFN_GAMC)o;
    if ((o = hook_slot(VT(d3d), 7, (void *)hk_EAM))) o_EAM = (PFN_EAM)o;
    g_fake_mode = o_GAMC && o_EAM;
    wsprintfA(b, "Vollbild: echte Aufloesung %dx%d @ %d Hz, Spiel %dx%d (gemeldeter Zusatzmodus %d)", cfg.res_w, cfg.res_h, g_fs_rate, g_gw, g_gh, g_fake_mode); logw(b);
}

/* --- Export ------------------------------------------------------------ */
typedef void *(WINAPI *PFN_Create8)(UINT);
static PFN_Create8 o_Create8;

__declspec(dllexport) void *WINAPI Direct3DCreate8(UINT sdk)
{
    void *d3d, *old;
    if (!o_Create8) {
        char path[300]; HMODULE m;
        scpy(path, g_dir); scat(path, MODDIR "wrapper\\d3d8.dll");
        if (GetFileAttributesA(path) == (DWORD)-1) { GetSystemDirectoryA(path, 260); scat(path, "\\d3d8.dll"); }
        m = LoadLibraryA(path);
        logw(m ? path : "FEHLER: d3d8.dll nicht ladbar");
        if (!m) return 0;
        o_Create8 = (PFN_Create8)GetProcAddress(m, "Direct3DCreate8");
        if (!o_Create8) { logw("FEHLER: Direct3DCreate8 fehlt"); return 0; }
    }
    d3d = o_Create8(sdk);
    { static int done; if (d3d && !done++) validate_settings(d3d); }
    if (d3d) fs_mode_setup(d3d);   /* v0.70 */
    if (d3d && (old = hook_slot(VT(d3d), 15, (void *)hk_CreateDevice))) { o_CreateDevice = (PFN_CreateDevice)old; logw("CreateDevice-Hook aktiv"); }
    return d3d;
}


/* ======================================================================= */
/* Sampling profiler (load time analysis): every ~1 ms all threads of the */
/* process are suspended briefly, EIP + the first 3 EXE return addresses */
/* on the stack are recorded. Startup profile automatic (DllMain until 3 s */
/* after the first Present), manual via key (Page Down). -> profil_*.txt */
/* ======================================================================= */
#define PR_MAXT 32
#define PR_HASH 16384
#define PR_CH   4096
typedef struct { DWORD key; BYTE slot, kind; WORD pad; DWORD cnt; } PRE;
typedef struct { DWORD r[3]; DWORD slot, cnt; } PRC;
static PRE g_pr[PR_HASH]; static int g_pr_used;
static PRC g_prc[PR_CH]; static int g_prc_used;
static volatile int g_prof_on, g_prof_req; static int g_prof_n, g_first_present; static char g_prof_name[32];
static LONGLONG g_prof_until;
static DWORD g_pr_tid[PR_MAXT], g_pr_tot[PR_MAXT], g_pr_exe[PR_MAXT]; static HANDLE g_pr_th[PR_MAXT]; static int g_pr_nt;
static DWORD g_pr_samples; static LONGLONG g_pr_t0; static DWORD g_prof_tid;
#define FS_MAX 4096
static DWORD g_fs[FS_MAX][4]; static volatile int g_fsn, g_fs_mark; static DWORD g_pr_slow, g_pr_nslow;   /* samples of the current frame */
/* v25 auto profile: sample the main thread continuously, keep only slow frames (slot 0) and hitches (slot 1) */
static PRE g_pa[PR_HASH]; static PRC g_pac[PR_CH]; static HANDLE g_auto_th;
static DWORD g_pa_fr[3], g_pa_smp[3];
/* v1.31: comparison slow / normal frames: g_pd slot 0 = slow, 1 = normal; kind 0 = EIP, 1 = every EXE return address on the stack */
#define RS_MAX 24
static PRE g_pd[2][PR_HASH]; static DWORD g_rs[RS_MAX], g_fsr[FS_MAX][RS_MAX]; static int g_rsn; static BYTE g_fsrn[FS_MAX];
#define EXE_LO 0x401000
#define EXE_HI 0x61A000
static void pr_add_t(PRE *tab, DWORD key, int slot, int kind)
{
    DWORD h = (key * 2654435761u ^ (DWORD)slot * 40503u ^ (DWORD)kind * 7919u) & (PR_HASH - 1); int i;
    for (i = 0; i < 64; i++, h = (h + 1) & (PR_HASH - 1)) {
        PRE *e = &tab[h];
        if (e->cnt && e->key == key && e->slot == slot && e->kind == kind) { e->cnt++; return; }
        if (!e->cnt) { e->key = key; e->slot = (BYTE)slot; e->kind = (BYTE)kind; e->cnt = 1; if (tab == g_pr) g_pr_used++; return; }
    }
}
static void pr_chain_t(PRC *tab, const DWORD *r, int slot)
{
    DWORD h = ((r[0] * 2654435761u) ^ (r[1] * 40503u) ^ r[2] ^ (DWORD)slot) & (PR_CH - 1); int i;
    for (i = 0; i < 64; i++, h = (h + 1) & (PR_CH - 1)) {
        PRC *e = &tab[h];
        if (e->cnt && e->r[0] == r[0] && e->r[1] == r[1] && e->r[2] == r[2] && e->slot == (DWORD)slot) { e->cnt++; return; }
        if (!e->cnt) { memcpy(e->r, r, 12); e->slot = slot; e->cnt = 1; if (tab == g_prc) g_prc_used++; return; }
    }
}
static void pr_add(DWORD key, int slot, int kind) { pr_add_t(g_pr, key, slot, kind); }
static void pr_chain(const DWORD *r, int slot) { pr_chain_t(g_prc, r, slot); }
static int is_retaddr(DWORD v)   /* value looks like a return address after a call in the EXE */
{
    const BYTE *p = (const BYTE *)v;
    if (v < EXE_LO + 8 || v >= EXE_HI) return 0;
    if (p[-5] == 0xE8) { DWORD t = v + *(const DWORD *)(p - 4); return t >= EXE_LO && t < EXE_HI; }
    if (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10) return 1;   /* call [disp32] / [reg+disp32] */
    if (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10 && (p[-2] & 0xC0) == 0x40) return 1;   /* call [reg+disp8] */
    if (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10 && (p[-1] & 0xC0) != 0x40) return 1;  /* call reg / [reg] */
    if (p[-7] == 0xFF && (p[-6] & 0x38) == 0x10) return 1;
    return 0;
}
static void pr_threads(void)
{
    DWORD te[7]; HANDLE sn = CreateToolhelp32Snapshot(4 /*TH32CS_SNAPTHREAD*/, 0); DWORD pid = GetCurrentProcessId();
    if (sn == (HANDLE)-1) return;
    te[0] = sizeof(te);
    if (Thread32First(sn, te)) do {
        int i, f = 0;
        if (te[3] == pid && te[2] != g_prof_tid) {
            for (i = 0; i < g_pr_nt; i++) if (g_pr_tid[i] == te[2]) f = 1;
            if (!f && g_pr_nt < PR_MAXT) {
                HANDLE t = OpenThread(0x0002 | 0x0008 | 0x0040 /*SUSPEND|GET_CONTEXT|QUERY*/, 0, te[2]);
                if (t) { g_pr_tid[g_pr_nt] = te[2]; g_pr_th[g_pr_nt] = t; g_pr_nt++; }
            }
        }
        te[0] = sizeof(te);
    } while (Thread32Next(sn, te));
    CloseHandle(sn);
}
static int pr_take(HANDLE th, DWORD *eip_out, DWORD *r)   /* suspend thread briefly: EIP + 3 EXE return addresses */
{
    static __attribute__((aligned(16))) DWORD ctx[0x2CC / 4];
    DWORD eip, esp, mbi[7], top, a; int n = 0;
    r[0] = r[1] = r[2] = 0; g_rsn = 0;
    if (SuspendThread(th) == (DWORD)-1) return 0;
    ctx[0] = 0x10001; /* CONTEXT_CONTROL */
    if (!GetThreadContext(th, ctx)) { ResumeThread(th); return 0; }
    eip = ctx[0xB8 / 4]; esp = ctx[0xC4 / 4];
    if (eip >= EXE_LO && eip < EXE_HI) r[n++] = eip;
    if (VirtualQuery((void *)esp, mbi, sizeof(mbi)) && mbi[4] == 0x1000 /*MEM_COMMIT*/) {
        top = mbi[0] + mbi[3];
        for (a = esp & ~3u; a + 4 <= top && a < esp + 4096 && (n < 3 || (g_auto && g_rsn < RS_MAX)); a += 4) {
            DWORD v = *(DWORD *)a;
            if (is_retaddr(v)) { if (n < 3) r[n++] = v; if (g_rsn < RS_MAX) g_rs[g_rsn++] = v; }
        }
    }
    ResumeThread(th);
    *eip_out = eip; return 1;
}
static void fs_put(DWORD eip, const DWORD *r)
{
    if (g_fsn < FS_MAX) { g_fs[g_fsn][0] = eip; g_fs[g_fsn][1] = r[0]; g_fs[g_fsn][2] = r[1]; g_fs[g_fsn][3] = r[2];
                         memcpy(g_fsr[g_fsn], g_rs, sizeof(g_rs)); g_fsrn[g_fsn] = (BYTE)g_rsn; g_fsn++; }
}
static void pr_sample(void)
{
    int i;
    for (i = 0; i < g_pr_nt; i++) {
        DWORD eip, r[3];
        if (!pr_take(g_pr_th[i], &eip, r)) continue;
        g_pr_tot[i]++;
        pr_add(eip, i, 0);
        if (eip >= EXE_LO && eip < EXE_HI) g_pr_exe[i]++;
        if (r[0]) { pr_add(r[0], i, 1); pr_chain(r, i); }
        if (g_pr_tid[i] == g_main_tid) fs_put(eip, r);
    }
    g_pr_samples++;
}
static void mod_name(DWORD a, char *out, int max)   /* "modul!export+off" */
{
    DWORD mbi[7]; char path[260]; const char *base; int i; BYTE *m;
    out[0] = 0;
    if (!VirtualQuery((void *)a, mbi, sizeof(mbi)) || !mbi[1]) { wsprintfA(out, "?"); return; }
    m = (BYTE *)mbi[1];
    if (!GetModuleFileNameA((HMODULE)m, path, 260)) { wsprintfA(out, "(anon %08X)", (DWORD)m); return; }
    base = path; for (i = 0; path[i]; i++) if (path[i] == '\\') base = path + i + 1;
    if (m == (BYTE *)0x400000) { wsprintfA(out, "EXE"); return; }
    {
        DWORD pe = *(DWORD *)(m + 0x3C), erva = *(DWORD *)(m + pe + 0x78), best = 0; const char *bn = 0;
        if (erva) {
            DWORD *ed = (DWORD *)(m + erva), nn = ed[6], *fn = (DWORD *)(m + ed[7]), *nm = (DWORD *)(m + ed[8]); WORD *ord = (WORD *)(m + ed[9]);
            DWORD k, off = a - (DWORD)m;
            for (k = 0; k < nn; k++) { DWORD f = fn[ord[k]]; if (f <= off && f > best) { best = f; bn = (const char *)(m + nm[k]); } }
            if (bn) { char t[80]; int l = slen(bn); if (l > 60) l = 60; memcpy(t, bn, l); t[l] = 0;
                      wsprintfA(out, "%s!%s+0x%X", base, t, off - best); (void)max; return; }
        }
        wsprintfA(out, "%s+0x%X", base, a - (DWORD)m);
    }
}
static void pr_dump(void)
{
    static char buf[200000]; int len = 0, i, k, sl; char path[300], nm[128]; HANDLE h; DWORD w; LONGLONG t;
    QueryPerformanceCounter(&t);
#define PW(...) do { if (len < (int)sizeof(buf) - 400) len += wsprintfA(buf + len, __VA_ARGS__); } while (0)
    PW("PROFIL %s  Dauer %d ms  Abtastungen %u (je ~1 ms)\r\n\r\nTHREADS (Anteil = wie oft der Thread angetroffen wurde):\r\n", g_prof_name,
       (int)((double)(t - g_pr_t0) * 1000.0 / (double)g_tf), g_pr_samples);
    for (i = 0; i < g_pr_nt; i++) if (g_pr_tot[i]) PW("  T%d id=%u%s  Proben=%u  davon in EXE-Code=%u\r\n", i, g_pr_tid[i], g_pr_tid[i] == g_main_tid ? " (HAUPTTHREAD)" : "", g_pr_tot[i], g_pr_exe[i]);
    for (sl = 0; sl < g_pr_nt; sl++) {
        if (g_pr_tot[sl] < g_pr_samples / 20 && g_pr_tid[sl] != g_main_tid) continue;   /* relevant threads only */
        for (k = 0; k < 8; k++) {
            int shown = 0; static char done[PR_HASH]; DWORD tot = k >= 6 ? g_pr_slow : g_pr_tot[sl];
            if (k >= 2 && k < 6) continue;
            if (k >= 6 && (g_pr_tid[sl] != g_main_tid || !g_pr_slow)) continue;
            if (k == 6) PW("\r\n===== NUR LANGSAME BILDER (>= 25 ms): %u Bilder, %u Proben =====\r\n", g_pr_nslow, g_pr_slow);
            PW("\r\nT%d %s:\r\n", sl, (k & 1) == 0 ? "WO STEHT DER THREAD (EIP)" : "VERANTWORTLICHER EXE-CODE (EIP in EXE oder erster EXE-Aufrufer)");
            memset(done, 0, sizeof(done));
            while (shown < (k >= 6 ? 300 : 30)) {   /* v23: slow frames completely (from 2 samples) */
                int b = -1; for (i = 0; i < PR_HASH; i++) if (!done[i] && g_pr[i].cnt && g_pr[i].slot == sl && g_pr[i].kind == k && (b < 0 || g_pr[i].cnt > g_pr[b].cnt)) b = i;
                if (b < 0 || (k >= 6 ? g_pr[b].cnt < 2 : g_pr[b].cnt * 500 < tot)) break;
                done[b] = 1; shown++;
                mod_name(g_pr[b].key, nm, 128);
                PW("  %5u  %3d%%  %08X  %s\r\n", g_pr[b].cnt, (int)(g_pr[b].cnt * 100 / tot), g_pr[b].key, nm);
            }
        }
        {
            int shown = 0; static char done[PR_CH];
            PW("\r\nT%d AUFRUFKETTEN IN DER EXE (innerste zuerst):\r\n", sl);
            memset(done, 0, sizeof(done));
            while (shown < 25) {
                int b = -1; for (i = 0; i < PR_CH; i++) if (!done[i] && g_prc[i].cnt && g_prc[i].slot == (DWORD)sl && (b < 0 || g_prc[i].cnt > g_prc[b].cnt)) b = i;
                if (b < 0 || g_prc[b].cnt * 500 < g_pr_tot[sl]) break;
                done[b] = 1; shown++;
                PW("  %5u  %3d%%  %08X <- %08X <- %08X\r\n", g_prc[b].cnt, (int)(g_prc[b].cnt * 100 / g_pr_tot[sl]), g_prc[b].r[0], g_prc[b].r[1], g_prc[b].r[2]);
            }
        }
        if (g_pr_tid[sl] == g_main_tid && g_pr_slow) {   /* v23: call chains of slow frames only */
            int shown = 0; static char done[PR_CH];
            PW("\r\nT%d AUFRUFKETTEN NUR LANGSAME BILDER (innerste zuerst):\r\n", sl);
            memset(done, 0, sizeof(done));
            while (shown < 150) {
                int b = -1; for (i = 0; i < PR_CH; i++) if (!done[i] && g_prc[i].cnt && g_prc[i].slot == (DWORD)(sl | 0x80) && (b < 0 || g_prc[i].cnt > g_prc[b].cnt)) b = i;
                if (b < 0 || g_prc[b].cnt < 2) break;
                done[b] = 1; shown++;
                PW("  %5u  %3d%%  %08X <- %08X <- %08X\r\n", g_prc[b].cnt, (int)(g_prc[b].cnt * 100 / g_pr_slow), g_prc[b].r[0], g_prc[b].r[1], g_prc[b].r[2]);
            }
        }
    }
#undef PW
    wsprintfA(path, "%s" MODDIR "profil_%s.txt", g_dir, g_prof_name);
    h = CreateFileA(path, 0x40000000, 1, 0, 2, 0x80, 0);
    if (h != (HANDLE)-1) { WriteFile(h, buf, len, &w, 0); CloseHandle(h); }
    logw(path);
}
static void pr_reset(void)
{
    int i;
    memset(g_pr, 0, sizeof(g_pr)); memset(g_prc, 0, sizeof(g_prc)); g_pr_used = g_prc_used = 0; g_pr_samples = 0; g_pr_slow = g_pr_nslow = 0;
    for (i = 0; i < g_pr_nt; i++) g_pr_tot[i] = g_pr_exe[i] = 0;
    QueryPerformanceCounter(&g_pr_t0);
}
static void cmp_frame(int c)   /* v1.31: samples of a slow (0) / normal (1) frame for the comparison */
{
    int k, i, j, n = g_fsn;
    for (k = 0; k < n; k++) {
        pr_add_t(g_pd[c], g_fs[k][0] & ~15u, 0, 0);   /* 16-byte steps keep the table small */
        for (i = 0; i < g_fsrn[k]; i++) { for (j = 0; j < i && g_fsr[k][j] != g_fsr[k][i]; j++) {} if (j == i) pr_add_t(g_pd[c], g_fsr[k][i], 0, 1); }
    }
    g_pa_fr[c ? 2 : 0] += c ? 1 : 0; g_pa_smp[c ? 2 : 0] += c ? n : 0;   /* slow ones are counted by auto_frame */
}
static DWORD pd_cnt(int c, DWORD key, int kind)
{
    DWORD h = (key * 2654435761u ^ (DWORD)kind * 7919u) & (PR_HASH - 1); int i;
    for (i = 0; i < 64; i++, h = (h + 1) & (PR_HASH - 1)) { PRE *e = &g_pd[c][h]; if (!e->cnt) return 0; if (e->key == key && e->kind == kind) return e->cnt; }
    return 0;
}
static int cmp_dump(char *buf, int len, int max)   /* v1.31 */
{
    static double df[PR_HASH]; static const char *sn[6] = { "Logik (Present-Ende bis 1. Zeichnen)", "Zeichnen (bis Present-Aufruf)", "Mod-Takt im Present", "Overlay", "FPS-Limit", "Present" };
    char nm[128]; int i, k, n; double fs = g_pa_fr[0], fn = g_pa_fr[2];
#define PW(...) do { if (len < max - 400) len += wsprintfA(buf + len, __VA_ARGS__); } while (0)
    if (!g_ftn[0] || !g_ftn[1] || fs < 1 || fn < 1) return len;
    PW("\r\n===== VERGLEICH: %u langsame / %u normale Bilder derselben Phasen =====\r\n\r\nZEIT JE BILD in us (langsam / normal):\r\n", g_ftn[0], g_ftn[1]);
    for (i = 0; i < 6; i++) PW("  %7d  %7d  %s\r\n", (int)(g_ftm[0][i] * 1000.0 / g_ftn[0]), (int)(g_ftm[1][i] * 1000.0 / g_ftn[1]), sn[i]);
    PW("Draws %d / %d, Dreiecke %d / %d, VB-Locks %d / %d\r\n", (int)(g_ftd[0][0] / g_ftn[0]), (int)(g_ftd[1][0] / g_ftn[1]),
       (int)(g_ftd[0][1] / g_ftn[0]), (int)(g_ftd[1][1] / g_ftn[1]), (int)(g_ftd[0][2] / g_ftn[0]), (int)(g_ftd[1][2] / g_ftn[1]));
    PW("\r\nABSTAND zum vorigen langsamen Bild, in Bildern (31 = mehr):"); for (i = 1; i < 32; i++) if (g_ftgap[i]) PW(" %d:%u", i, g_ftgap[i]);
    PW("\r\nABSTAND in ms (31x = mehr):"); for (i = 0; i < 32; i++) if (g_ftms[i]) PW(" %d0:%u", i, g_ftms[i]);
    PW("\r\nBildzaehler mod 8:"); for (i = 0; i < 8; i++) PW(" %u", g_ftmod[i]);
    PW("\r\nProben je 100 Bilder: %d / %d\r\n", (int)(g_pa_smp[0] * 100.0 / fs), (int)(g_pa_smp[2] * 100.0 / fn));
    {   /* by module */
        static DWORD mb[64], mk[64]; static double mc[64][2]; int nm_ = 0, c;
        memset(mc, 0, sizeof(mc));
        for (c = 0; c < 2; c++) for (i = 0; i < PR_HASH; i++) { PRE *e = &g_pd[c][i]; DWORD mbi[7]; int j;
            if (!e->cnt || e->kind) continue;
            if (!VirtualQuery((void *)e->key, mbi, sizeof(mbi))) continue;
            for (j = 0; j < nm_ && mb[j] != mbi[1]; j++) ;
            if (j == nm_) { if (nm_ == 64) continue; mb[nm_] = mbi[1]; mk[nm_++] = e->key; }
            mc[j][c] += e->cnt; }
        PW("\r\nMODULE, Proben je 100 Bilder (langsam / normal):\r\n");
        for (i = 0; i < nm_; i++) if (mc[i][0] * 100.0 / fs >= 1.0) { mod_name(mk[i], nm, 128); PW("  %6d  %6d  %s\r\n", (int)(mc[i][0] * 100.0 / fs), (int)(mc[i][1] * 100.0 / fn), nm); }
    }
    for (k = 1; k >= 0; k--) {
        PW("\r\n%s, Proben je 1000 Bilder (mehr / langsam / normal):\r\n", k ? "RUECKSPRUNGADRESSEN IRGENDWO AUF DEM STAPEL (auch veraltete, Unterschied zaehlt)" : "WO STEHT DER THREAD (EIP)");
        for (i = 0; i < PR_HASH; i++) { PRE *e = &g_pd[0][i]; df[i] = e->cnt && e->kind == k ? e->cnt * 1000.0 / fs - pd_cnt(1, e->key, k) * 1000.0 / fn : 0; }
        for (n = 0; n < (k ? 150 : 60); n++) {
            int b = -1; for (i = 0; i < PR_HASH; i++) if (df[i] > 0 && (b < 0 || df[i] > df[b])) b = i;
            if (b < 0 || df[b] < 5.0) break;
            mod_name(g_pd[0][b].key, nm, 128);
            PW("  %6d  %6d  %6d  %08X  %s\r\n", (int)df[b], (int)(g_pd[0][b].cnt * 1000.0 / fs), (int)(pd_cnt(1, g_pd[0][b].key, k) * 1000.0 / fn), g_pd[0][b].key, k ? "" : nm);
            df[b] = 0;
        }
    }
#undef PW
    return len;
}
static void auto_frame(int hitch)   /* v25: samples of a slow frame (0) / hitch (1) into auto tables */
{
    int k, n = g_fsn;
    for (k = 0; k < n; k++) { DWORD *f = g_fs[k];
        pr_add_t(g_pa, f[0], hitch, 0); pr_add_t(g_pa, f[1] ? f[1] : f[0], hitch, 1); if (f[1]) pr_chain_t(g_pac, f + 1, hitch); }
    g_pa_fr[hitch]++; g_pa_smp[hitch] += n;
    if (hitch && n) {   /* hitches individually to the log: most frequent chain + most frequent location */
        static WORD cnt[FS_MAX]; int i, j, bc = -1, be = -1; char l[300], nm[128];
        for (i = 0; i < n; i++) { cnt[i] = 0; for (j = 0; j < n; j++) if (g_fs[j][1] == g_fs[i][1] && g_fs[j][2] == g_fs[i][2] && g_fs[j][3] == g_fs[i][3]) cnt[i]++; }
        for (i = 0; i < n; i++) if (bc < 0 || cnt[i] > cnt[bc]) bc = i;
        { int c = cnt[bc]; for (i = 0; i < n; i++) { cnt[i] = 0; for (j = 0; j < n; j++) if (g_fs[j][0] == g_fs[i][0]) cnt[i]++; }
          for (i = 0; i < n; i++) if (be < 0 || cnt[i] > cnt[be]) be = i;
          mod_name(g_fs[be][0], nm, 128);
          wsprintfA(l, "  Haenger-Profil: %d Proben | Kette %08X <- %08X <- %08X (%d%%) | Ort %08X %s (%d%%)", n,
              g_fs[bc][1], g_fs[bc][2], g_fs[bc][3], c * 100 / n, g_fs[be][0], nm, cnt[be] * 100 / n); logw(l); }
        g_auto_dump = 1;
    }
}
static void pr_dump_auto(void)
{
    static char buf[200000]; int len = 0, i, k, sl; char path[300], nm[128]; HANDLE h; DWORD w; static char done[PR_HASH], donec[PR_CH];
    static const char *ti[2] = { "LANGSAME BILDER (25-200 ms)", "HAENGER (>= 200 ms)" };
#define PW(...) do { if (len < (int)sizeof(buf) - 400) len += wsprintfA(buf + len, __VA_ARGS__); } while (0)
    PW("AUTO-PROFIL Hauptthread (laufend, ueberschrieben)  Stand %d s\r\n", (int)((double)(qpc_now() - g_t0) / (double)g_tf));
    for (sl = 0; sl < 2; sl++) {
        DWORD tot = g_pa_smp[sl]; if (!tot) continue;
        PW("\r\n===== %s: %u Bilder, %u Proben =====\r\n", ti[sl], g_pa_fr[sl], tot);
        for (k = 1; k >= 0; k--) {
            int shown = 0;
            PW("\r\n%s:\r\n", k ? "VERANTWORTLICHER EXE-CODE (EIP in EXE oder erster EXE-Aufrufer)" : "WO STEHT DER THREAD (EIP)");
            memset(done, 0, sizeof(done));
            while (shown < (k ? 80 : 50)) {
                int b = -1; for (i = 0; i < PR_HASH; i++) if (!done[i] && g_pa[i].cnt && g_pa[i].slot == sl && g_pa[i].kind == k && (b < 0 || g_pa[i].cnt > g_pa[b].cnt)) b = i;
                if (b < 0 || g_pa[b].cnt < 2) break;
                done[b] = 1; shown++; mod_name(g_pa[b].key, nm, 128);
                PW("  %6u  %3d%%  %08X  %s\r\n", g_pa[b].cnt, (int)(g_pa[b].cnt * 100 / tot), g_pa[b].key, nm);
            }
        }
        { int shown = 0;
          PW("\r\nAUFRUFKETTEN (innerste zuerst):\r\n");
          memset(donec, 0, sizeof(donec));
          while (shown < 80) {
              int b = -1; for (i = 0; i < PR_CH; i++) if (!donec[i] && g_pac[i].cnt && g_pac[i].slot == (DWORD)sl && (b < 0 || g_pac[i].cnt > g_pac[b].cnt)) b = i;
              if (b < 0 || g_pac[b].cnt < 2) break;
              donec[b] = 1; shown++;
              PW("  %6u  %3d%%  %08X <- %08X <- %08X\r\n", g_pac[b].cnt, (int)(g_pac[b].cnt * 100 / tot), g_pac[b].r[0], g_pac[b].r[1], g_pac[b].r[2]);
          } }
    }
#undef PW
    len = cmp_dump(buf, len, sizeof(buf));   /* v1.31 */
    wsprintfA(path, "%s" MODDIR "profil_auto.txt", g_dir);
    h = CreateFileA(path, 0x40000000, 1, 0, 2, 0x80, 0);
    if (h != (HANDLE)-1) { WriteFile(h, buf, len, &w, 0); CloseHandle(h); }
}
static DWORD WINAPI prof_thread(void *p)
{
    int tick = 0, was = 0; LONGLONG t, last_dump = 0;
    g_prof_tid = GetCurrentThreadId();
    timeBeginPeriod(1);
    for (;;) {
        if (g_prof_req) { g_prof_req = 0; if (g_prof_on) g_prof_on = 0; else { wsprintfA(g_prof_name, "%02d", g_prof_n++); pr_reset(); g_prof_on = 1; logw("Profil gestartet"); } }
        if (g_prof_on && g_prof_until) { QueryPerformanceCounter(&t); if (t > g_prof_until) { g_prof_until = 0; g_prof_on = 0; } }
        if (g_fs_mark) {                                   /* frame boundary: count samples of slow frames separately */
            int k, sl = -1, m = g_fs_mark; for (k = 0; k < g_pr_nt; k++) if (g_pr_tid[k] == g_main_tid) sl = k;
            if (g_prof_on && (m == 1 || m == 3) && sl >= 0) { for (k = 0; k < g_fsn; k++) { DWORD *f = g_fs[k];
                    pr_add(f[0], sl, 6); pr_add(f[1] ? f[1] : f[0], sl, 7); if (f[1]) pr_chain(f + 1, sl | 0x80); } g_pr_slow += g_fsn; g_pr_nslow++; }
            if (g_auto && g_first_present && (m == 1 || m == 3)) auto_frame(m == 3);
            if (g_auto && g_first_present && (m == 1 || m == 4)) cmp_frame(m == 4);   /* v1.31 */
            g_fsn = 0; g_fs_mark = 0;
        }
        if (g_auto_dump && g_auto) { QueryPerformanceCounter(&t); if (!last_dump || t - last_dump > 5 * g_tf) { g_auto_dump = 0; last_dump = t; pr_dump_auto(); } }
        if (g_prof_on) { if (!was) pr_threads(); was = 1; if ((++tick & 255) == 0) pr_threads(); pr_sample(); Sleep(1); }
        else {
            if (was) { was = 0; pr_dump(); }
            if (g_auto && g_auto_th && g_first_present) { DWORD eip, r[3]; if (pr_take(g_auto_th, &eip, r)) fs_put(eip, r); Sleep(1); }
            else Sleep(20);
        }
    }
    return 0;
}
static void prof_start_boot(void)
{
    DWORD id;
    g_main_tid = GetCurrentThreadId();
    g_auto = g_dbg_auto;   /* v0.47: [Debug] AutoProfile */
    if (g_auto) { g_auto_th = OpenThread(0x0002 | 0x0008 | 0x0040, 0, g_main_tid); logw(g_auto_th ? "Auto-Profil aktiv (Hauptthread, langsame Bilder + Haenger -> profil_auto.txt)" : "Auto-Profil: OpenThread fehlgeschlagen"); }
    if (!g_dbg_start) { CreateThread(0, 0, prof_thread, 0, 0, &id); return; }
    scpy(g_prof_name, "start"); pr_reset(); g_prof_on = 1;
    CreateThread(0, 0, prof_thread, 0, 0, &id);
}
static void dbg_set_auto(int on)   /* v0.47: auto profile on/off at runtime */
{ g_auto = on; if (on && !g_auto_th) g_auto_th = OpenThread(0x0002 | 0x0008 | 0x0040, 0, g_main_tid); }
static void prof_on_present(void)   /* from Present: end the startup profile 3 s after the first frame, key */
{
    static int kd, key, nlog; static LONGLONG last; LONGLONG now; int d;
    if (!key) key = GetPrivateProfileIntA("Analysis", "ProfileKey", 0x22 /*Page Down*/, g_ini);
    QueryPerformanceCounter(&now);
    if (last && nlog < 300) { int ms = (int)((double)(now - last) * 1000.0 / (double)g_tf);
        if (ms >= 250) { char b[64]; wsprintfA(b, "Bildpause %d ms", ms); logw(b); nlog++; } }
    last = now;
    d = (GetAsyncKeyState(key) & 0x8000) != 0;
    if (!g_first_present) { g_first_present = 1; logw("Erstes Bild (Present)"); if (g_prof_on) { LONGLONG t; QueryPerformanceCounter(&t); g_prof_until = t + 3 * g_tf; } }
    if (g_dbg_prof && d && !kd) { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); if (pid == GetCurrentProcessId()) g_prof_req = 1; }
    kd = d;
}

BOOL WINAPI DllMain(HMODULE h, DWORD reason, void *r)
{
    (void)r;
    if (reason == 1) { g_self = h; init_paths(); install_setproj_hook(); install_caminit_patch(); install_land_patch(); install_tq_hooks(); install_lb_hooks(); install_shc_patch(); install_mmupd_patch(); install_d3dx_fix(); install_shadow_budget(); install_mode_hook(); prof_start_boot(); }
    return 1;
}
