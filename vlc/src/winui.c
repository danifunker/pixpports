/* winui.c: a window for VLC made of Windows' own controls: menus, the picture, time, buttons, volume and the playlist.
   VLC's usual interface needs Qt, which has no version for Windows XP on ARM. This one is a VLC plugin like any other
   (two in one: the interface, and the "vout window" that gives VLC's picture a place in it).
   One thread owns the window. VLC's other threads only ever post messages to it, so no two can wait for each other. */
#include "config.h"
#include <vlc_common.h>
#include <vlc_plugin.h>
#include <vlc_interface.h>
#include <vlc_playlist.h>
#include <vlc_input.h>
#include <vlc_vout.h>
#include <vlc_vout_window.h>
#include <vlc_vout_display.h>
#include <vlc_actions.h>
#include <vlc_dialog.h>
#include <vlc_charset.h>
#include <vlc_url.h>
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <ole2.h>
#include <wchar.h>

#define VAR "winui"
#define TITLE L"VLC media player"
enum { UI_QUIT = WM_APP, UI_SIZE, UI_FULL, UI_TOP, UI_MENU, UI_ERROR, UI_ASK, UI_REPORT };
enum { M_OPEN = 100, M_URL, M_ADD, M_EXIT, M_PLAY, M_STOP, M_PREV, M_NEXT, M_BACK, M_FWD, M_SLOW, M_NORMAL, M_FAST, M_LOUD, M_QUIET, M_MUTE,
       M_FULL, M_SHOT, M_SUB, M_LIST, M_CLEAR, M_LOOP, M_ONE, M_RANDOM, M_ABOUT, M_SEEK, M_VOL, M_BOX, M_VARS = 1000 /* 200 for each of VARS */ };

/* menus with what a variable of VLC can be set to */
static const struct { const char *name; const wchar_t *text; char menu, vout, str; } VARS[] = {
    {"title", L"&Title", 1, 0, 0}, {"chapter", L"&Chapter", 1, 0, 0}, {"audio-es", L"Audio &Track", 2, 0, 0}, {"video-es", L"Video &Track", 3, 0, 0},
    {"aspect-ratio", L"&Aspect Ratio", 3, 1, 1}, {"crop", L"&Crop", 3, 1, 1}, {"deinterlace", L"&Deinterlace", 3, 1, 0}, {"spu-es", L"Sub &Track", 4, 0, 0} };
#define NVARS (int)(sizeof VARS / sizeof *VARS)

struct intf_sys_t {
    vlc_thread_t thread; vlc_sem_t ready; HWND wnd, pic, seek, vol, list, status, mute, btn[7]; HMENU menu, sub[6], var[8], ctx; HFONT sym, font;
    bool full, showlist, drag; WINDOWPLACEMENT place; unsigned items; char shown[32]; wchar_t title[300]; playlist_t *pl; vlc_mutex_t lock; vout_window_t *vout; /* (under lock) */
};
typedef struct { vlc_dialog_id *id; wchar_t *title, *text; } ask_t;

static int key(UINT vk)
{
    static const struct { UINT vk; int key; } T[] = { {VK_LEFT, KEY_LEFT}, {VK_RIGHT, KEY_RIGHT}, {VK_UP, KEY_UP}, {VK_DOWN, KEY_DOWN}, {VK_ESCAPE, KEY_ESC}, {VK_RETURN, KEY_ENTER},
        {VK_SPACE, ' '}, {VK_HOME, KEY_HOME}, {VK_END, KEY_END}, {VK_PRIOR, KEY_PAGEUP}, {VK_NEXT, KEY_PAGEDOWN}, {VK_F11, KEY_F11}, {VK_VOLUME_MUTE, KEY_VOLUME_MUTE},
        {VK_MEDIA_NEXT_TRACK, KEY_MEDIA_NEXT_TRACK}, {VK_MEDIA_PREV_TRACK, KEY_MEDIA_PREV_TRACK}, {VK_MEDIA_STOP, KEY_MEDIA_STOP}, {VK_MEDIA_PLAY_PAUSE, KEY_MEDIA_PLAY_PAUSE} };
    int k = 0; unsigned i;
    for (i = 0; i < sizeof T / sizeof *T; i++) if (T[i].vk == vk) k = T[i].key;
    if (!k) { k = MapVirtualKeyW(vk, 2 /* to a character */) & 0xffff; if (k >= 'A' && k <= 'Z') k += 32; if (k < 32 || k > 126) return 0; }
    if (GetKeyState(VK_CONTROL) < 0) k |= KEY_MODIFIER_CTRL;
    if (GetKeyState(VK_SHIFT) < 0) k |= KEY_MODIFIER_SHIFT;
    if (GetKeyState(VK_MENU) < 0) k |= KEY_MODIFIER_ALT;
    return k;
}

/* ---- files ---- */
static void add(intf_sys_t *s, const wchar_t *what, bool url, bool play)
{
    char *u = FromWide(what), *uri = u && !(url && strstr(u, "://")) ? vlc_path2uri(u, NULL) : u;
    if (uri) playlist_Add(s->pl, uri, play);
    if (uri != u) free(uri);
    free(u);
}
static bool pick(HWND w, wchar_t *b, DWORD n, const wchar_t *title, const wchar_t *filter, DWORD flags)
{
    OPENFILENAMEW o = { sizeof o };
    b[0] = 0; o.hwndOwner = w; o.lpstrFile = b; o.nMaxFile = n; o.lpstrTitle = title; o.lpstrFilter = filter; o.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | flags;
    return GetOpenFileNameW(&o);
}
static void openfiles(intf_sys_t *s, bool play)
{
    enum { N = 32768 }; wchar_t *b = malloc(N * sizeof *b), *p, f[2 * MAX_PATH];
    if (b && pick(s->wnd, b, N, play ? L"Open File" : L"Add to Playlist",
        L"Media files\0*.3gp;*.aac;*.ac3;*.aif;*.aiff;*.ape;*.asf;*.au;*.avi;*.divx;*.dts;*.dv;*.f4v;*.flac;*.flv;*.it;*.m1v;*.m2t;*.m2ts;*.m2v;*.m3u;*.m3u8;*.m4a;*.m4v;*.mka;*.mkv;*.mov;*.mp2;*.mp3;*.mp4;*.mpc;*.mpe;*.mpeg;*.mpg;*.mts;*.nsv;*.oga;*.ogg;*.ogm;*.ogv;*.opus;*.pls;*.ram;*.rm;*.rmvb;*.swf;*.ts;*.tta;*.vob;*.voc;*.wav;*.webm;*.wma;*.wmv;*.wv;*.xspf\0All files\0*.*\0",
        OFN_ALLOWMULTISELECT)) {
        p = b + wcslen(b) + 1;
        if (!*p) add(s, b, false, play);
        for (; *p; p += wcslen(p) + 1, play = false) { _snwprintf(f, 2 * MAX_PATH - 1, L"%ls\\%ls", b, p); f[2 * MAX_PATH - 1] = 0; add(s, f, false, play); }
    }
    free(b);
}
static INT_PTR CALLBACK urlproc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    static const struct { const wchar_t *cls, *text; DWORD style; int id, x, y, w, h; } C[] = { {L"STATIC", L"Address (http, mms, udp, …):", 0, -1, 10, 10, 400, 18},
        {L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 10, 10, 30, 440, 22}, {L"BUTTON", L"Play", WS_TABSTOP | BS_DEFPUSHBUTTON, IDOK, 290, 64, 76, 24}, {L"BUTTON", L"Cancel", WS_TABSTOP, IDCANCEL, 374, 64, 76, 24} };
    unsigned i; RECT r = {0, 0, 460, 98}, o;
    if (m == WM_INITDIALOG) {
        intf_sys_t *s = (intf_sys_t *)lp;
        SetWindowLongPtrW(w, DWLP_USER, lp); SetWindowTextW(w, L"Open Network Stream");
        for (i = 0; i < 4; i++) SendMessageW(CreateWindowExW(0, C[i].cls, C[i].text, WS_CHILD | WS_VISIBLE | C[i].style, C[i].x, C[i].y, C[i].w, C[i].h, w, (HMENU)(INT_PTR)C[i].id, NULL, NULL), WM_SETFONT, (WPARAM)s->font, 0);
        AdjustWindowRect(&r, GetWindowLongW(w, GWL_STYLE), FALSE); GetWindowRect(s->wnd, &o);
        SetWindowPos(w, NULL, o.left + 40, o.top + 60, r.right - r.left, r.bottom - r.top, SWP_NOZORDER); SetFocus(GetDlgItem(w, 10)); return FALSE;
    }
    if (m == WM_COMMAND && LOWORD(wp) == IDOK) { wchar_t b[2048]; if (GetDlgItemTextW(w, 10, b, 2048)) add((intf_sys_t *)GetWindowLongPtrW(w, DWLP_USER), b, true, true); EndDialog(w, 1); return TRUE; }
    if (m == WM_COMMAND && LOWORD(wp) == IDCANCEL) { EndDialog(w, 0); return TRUE; }
    return FALSE;
}

/* ---- the playlist ---- */
static void walk(playlist_item_t *n, void (*f)(void *, playlist_item_t *), void *a)
{
    int i;
    if (n->i_children < 0) f(a, n); else for (i = 0; i < n->i_children; i++) walk(n->pp_children[i], f, a);
}
typedef struct { intf_sys_t *s; unsigned h; int cur; wchar_t **t; int *id, n; } fill_t;
static void fill(void *a, playlist_item_t *i)
{
    fill_t *f = a; char *n = input_item_GetTitleFbName(i->p_input), *p; void *q;
    for (p = n; p && *p; p++) f->h = f->h * 31 + (unsigned char)*p;
    f->h = f->h * 31 + i->i_id;
    if ((q = realloc(f->t, (f->n + 1) * sizeof *f->t))) f->t = q;
    if (q && (q = realloc(f->id, (f->n + 1) * sizeof *f->id))) { f->id = q; f->id[f->n] = i->i_id; f->t[f->n++] = ToWide(n ? n : "?"); }
    free(n);
}
static void refill(intf_sys_t *s)
{
    fill_t f = { s, 1, -1 }; playlist_item_t *c; int i, top;
    playlist_Lock(s->pl); walk(&s->pl->root, fill, &f); c = playlist_CurrentPlayingItem(s->pl); if (c) f.cur = c->i_id; playlist_Unlock(s->pl);
    f.h = f.h * 31 + f.cur;
    if (f.h != s->items) {
        s->items = f.h; top = SendMessageW(s->list, LB_GETTOPINDEX, 0, 0); SendMessageW(s->list, WM_SETREDRAW, FALSE, 0); SendMessageW(s->list, LB_RESETCONTENT, 0, 0);
        for (i = 0; i < f.n; i++) {
            wchar_t b[400]; _snwprintf(b, 399, L"%ls%ls", f.id[i] == f.cur ? L">  " : L"    ", f.t[i] ? f.t[i] : L"?"); b[399] = 0;
            SendMessageW(s->list, LB_SETITEMDATA, SendMessageW(s->list, LB_ADDSTRING, 0, (LPARAM)b), f.id[i]);
        }
        SendMessageW(s->list, LB_SETTOPINDEX, top, 0); SendMessageW(s->list, WM_SETREDRAW, TRUE, 0); InvalidateRect(s->list, NULL, TRUE);
    }
    for (i = 0; i < f.n; i++) free(f.t[i]);
    free(f.t); free(f.id);
}
static void chosen(intf_sys_t *s, bool del)
{
    int i = SendMessageW(s->list, LB_GETCURSEL, 0, 0); playlist_item_t *it;
    if (i < 0) return;
    playlist_Lock(s->pl);
    if ((it = playlist_ItemGetById(s->pl, SendMessageW(s->list, LB_GETITEMDATA, i, 0)))) { if (del) playlist_NodeDelete(s->pl, it); else playlist_Control(s->pl, PLAYLIST_VIEWPLAY, pl_Locked, NULL, it); }
    playlist_Unlock(s->pl); refill(s);
    if (del) SendMessageW(s->list, LB_SETCURSEL, i, 0);
}

/* ---- menus ---- */
static vlc_object_t *owner(input_thread_t *in, int v) { return !in ? NULL : VARS[v].vout ? (vlc_object_t *)input_GetVout(in) : (vlc_object_t *)vlc_object_hold(in); }
/* with no menu: sets the variable to the choice number SET */
static void choices(intf_sys_t *s, int v, HMENU m, int set)
{
    input_thread_t *in = playlist_CurrentInput(s->pl); vlc_object_t *o = owner(in, v); vlc_value_t val, text; int i, n = 0;
    if (m) while (DeleteMenu(m, 0, MF_BYPOSITION)) ;
    if (o && !var_Change(o, VARS[v].name, VLC_VAR_GETCHOICES, &val, &text)) {
        char *cs = VARS[v].str ? var_GetString(o, VARS[v].name) : NULL; int64_t ci = VARS[v].str ? 0 : var_GetInteger(o, VARS[v].name);
        for (i = 0; i < val.p_list->i_count && i < 200; i++) {
            vlc_value_t *x = &val.p_list->p_values[i]; const char *t = text.p_list->p_values[i].psz_string; char num[24]; wchar_t *w;
            if (!m) { if (i == set) { if (VARS[v].str) var_SetString(o, VARS[v].name, x->psz_string); else var_SetInteger(o, VARS[v].name, x->i_int); } continue; }
            if (!t || !*t) { if (VARS[v].str) t = x->psz_string; else { snprintf(num, sizeof num, "%d", (int)x->i_int); t = num; } }
            w = ToWide(t && *t ? t : "-");
            AppendMenuW(m, MF_STRING | ((VARS[v].str ? cs && x->psz_string && !strcmp(cs, x->psz_string) : x->i_int == ci) ? MF_CHECKED : 0), M_VARS + 200 * v + i, w ? w : L"?"); free(w); n++;
        }
        free(cs); var_FreeList(&val, &text);
    }
    if (m && !n) AppendMenuW(m, MF_STRING | MF_GRAYED, 0, L"(none)");
    if (o) vlc_object_release(o);
    if (in) vlc_object_release(in);
}
static void menus(intf_sys_t *s)
{
    static const struct { int id; const wchar_t *text; } M[6][16] = {
        { {M_OPEN, L"&Open File...\tCtrl+O"}, {M_URL, L"Open &Network Stream...\tCtrl+N"}, {M_ADD, L"&Add to Playlist..."}, {-1}, {M_EXIT, L"E&xit\tCtrl+Q"} },
        { {M_PLAY, L"&Play / Pause\tSpace"}, {M_STOP, L"&Stop\tS"}, {M_PREV, L"P&revious\tP"}, {M_NEXT, L"Ne&xt\tN"}, {-1}, {M_BACK, L"Jump &Backward\tAlt+Left"}, {M_FWD, L"Jump &Forward\tAlt+Right"}, {-1},
          {M_FAST, L"F&aster\t+"}, {M_NORMAL, L"N&ormal Speed\t="}, {M_SLOW, L"Slo&wer\t-"}, {-1} },
        { {M_LOUD, L"&Increase Volume\tCtrl+Up"}, {M_QUIET, L"D&ecrease Volume\tCtrl+Down"}, {M_MUTE, L"&Mute\tM"}, {-1} },
        { {M_FULL, L"&Fullscreen\tF"}, {M_SHOT, L"Take &Snapshot\tShift+S"}, {-1} },
        { {M_SUB, L"Add &Subtitle File..."}, {-1} },
        { {M_LIST, L"&Playlist\tCtrl+L"}, {M_CLEAR, L"&Clear Playlist"}, {-1}, {M_LOOP, L"&Repeat All"}, {M_ONE, L"Repeat &One"}, {M_RANDOM, L"&Shuffle\tR"}, {-1}, {M_ABOUT, L"&About..."} } };
    static const wchar_t *const N[] = { L"&Media", L"P&layback", L"&Audio", L"&Video", L"&Subtitle", L"V&iew" }; int i, j;
    s->menu = CreateMenu(); s->ctx = CreatePopupMenu();
    for (i = 0; i < 6; i++) {
        s->sub[i] = CreatePopupMenu();
        for (j = 0; M[i][j].id; j++) AppendMenuW(s->sub[i], M[i][j].id < 0 ? MF_SEPARATOR : MF_STRING, M[i][j].id < 0 ? 0 : M[i][j].id, M[i][j].text);
        AppendMenuW(s->menu, MF_POPUP, (UINT_PTR)s->sub[i], N[i]); AppendMenuW(s->ctx, MF_POPUP, (UINT_PTR)s->sub[i], N[i]);
    }
    for (i = 0; i < NVARS; i++) AppendMenuW(s->sub[(int)VARS[i].menu], MF_POPUP, (UINT_PTR)(s->var[i] = CreatePopupMenu()), VARS[i].text);
}

/* ---- the window ---- */
static void text(HWND w, const wchar_t *t) { wchar_t b[300]; if (!GetWindowTextW(w, b, 300)) b[0] = 0; if (wcscmp(b, t)) SetWindowTextW(w, t); }   /* (no flicker) */
static void part(intf_sys_t *s, int i, const wchar_t *t) { wchar_t b[300] = L""; SendMessageW(s->status, SB_GETTEXTW, i, (LPARAM)b); if (wcscmp(b, t)) SendMessageW(s->status, SB_SETTEXTW, i, (LPARAM)t); }
static void report(intf_sys_t *s)
{
    RECT r; GetClientRect(s->pic, &r); vlc_mutex_lock(&s->lock);
    if (s->vout && r.right > 0 && r.bottom > 0) vout_window_ReportSize(s->vout, r.right, r.bottom);
    vlc_mutex_unlock(&s->lock);
}
static void layout(intf_sys_t *s)
{
    RECT c, t; int w, h, i, x = 6, y, lw;
    GetClientRect(s->wnd, &c); w = c.right; h = c.bottom;
    for (i = 0; i < 7; i++) ShowWindow(s->btn[i], s->full ? SW_HIDE : SW_SHOWNA);
    ShowWindow(s->seek, s->full ? SW_HIDE : SW_SHOWNA); ShowWindow(s->vol, s->full ? SW_HIDE : SW_SHOWNA); ShowWindow(s->mute, s->full ? SW_HIDE : SW_SHOWNA); ShowWindow(s->status, s->full ? SW_HIDE : SW_SHOWNA);
    lw = s->showlist && !s->full ? __MIN(260, w / 2) : 0; ShowWindow(s->list, lw ? SW_SHOWNA : SW_HIDE);
    if (s->full) { MoveWindow(s->pic, 0, 0, w, h, TRUE); report(s); return; }
    SendMessageW(s->status, WM_SIZE, 0, 0); GetWindowRect(s->status, &t); h -= t.bottom - t.top; y = __MAX(h - 62, 0);
    { int p[3]; p[0] = __MAX(w - 210, 40); p[1] = __MAX(w - 140, 60); p[2] = -1; SendMessageW(s->status, SB_SETPARTS, 3, (LPARAM)p); }
    MoveWindow(s->pic, 0, 0, w - lw, y, TRUE); if (lw) MoveWindow(s->list, w - lw, 0, lw, y, TRUE);
    MoveWindow(s->seek, 0, y + 2, w, 26, TRUE);
    for (i = 0; i < 7; i++) { MoveWindow(s->btn[i], x, y + 30, 30, 26, TRUE); x += i == 0 || i == 3 ? 38 : 32; }
    MoveWindow(s->mute, __MAX(w - 142, x), y + 30, 28, 26, TRUE); MoveWindow(s->vol, __MAX(w - 112, x + 30), y + 30, 108, 26, TRUE);
    RedrawWindow(s->wnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN); report(s);
}
static void full(intf_sys_t *s, bool on)
{
    MONITORINFO m = { sizeof m }; DWORD st = GetWindowLongW(s->wnd, GWL_STYLE);
    if (on == s->full) return;
    s->full = on;
    if (on) {
        s->place.length = sizeof s->place; GetWindowPlacement(s->wnd, &s->place); GetMonitorInfoW(MonitorFromWindow(s->wnd, MONITOR_DEFAULTTONEAREST), &m);
        SetMenu(s->wnd, NULL); SetWindowLongW(s->wnd, GWL_STYLE, (st & ~WS_OVERLAPPEDWINDOW) | WS_POPUP);
        SetWindowPos(s->wnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    } else {
        SetWindowLongW(s->wnd, GWL_STYLE, (st & ~WS_POPUP) | WS_OVERLAPPEDWINDOW); SetMenu(s->wnd, s->menu); SetWindowPlacement(s->wnd, &s->place);
        SetWindowPos(s->wnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
    layout(s);
}
/* the picture gets W by H, or what the screen has room for */
static void fit(intf_sys_t *s, int w, int h)
{
    RECT p, o, a; int dw, dh;
    if (s->full || IsZoomed(s->wnd) || IsIconic(s->wnd) || w < 1 || h < 1) return;
    GetClientRect(s->pic, &p); GetWindowRect(s->wnd, &o); SystemParametersInfoW(SPI_GETWORKAREA, 0, &a, 0);
    dw = o.right - o.left - p.right; dh = o.bottom - o.top - p.bottom;
    if (w + dw > a.right - a.left) { h = h * (a.right - a.left - dw) / w; w = a.right - a.left - dw; }
    if (h + dh > a.bottom - a.top) { w = w * (a.bottom - a.top - dh) / h; h = a.bottom - a.top - dh; }
    w = __MAX(w, 400) + dw; h = __MAX(h, 60) + dh;
    SetWindowPos(s->wnd, NULL, __MAX(a.left, __MIN(o.left, a.right - w)), __MAX(a.top, __MIN(o.top, a.bottom - h)), w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}
static void clock_(wchar_t *b, vlc_tick_t t) { int x = (int)(t / CLOCK_FREQ); if (x >= 3600) wsprintfW(b, L"%d:%02d:%02d", x / 3600, x / 60 % 60, x % 60); else wsprintfW(b, L"%02d:%02d", x / 60, x % 60); }
static void tick(intf_sys_t *s)
{
    input_thread_t *in = playlist_CurrentInput(s->pl); wchar_t t[300] = TITLE, a[24] = L"--:--", b[24] = L"--:--", x[64] = L"", *w; int v = 0, st; float vol;
    playlist_Lock(s->pl); st = playlist_Status(s->pl); playlist_Unlock(s->pl);
    if (in) {
        vlc_tick_t len = var_GetInteger(in, "length"); input_item_t *it = input_GetItem(in); char *n = it ? input_item_GetTitleFbName(it) : NULL; float r = var_GetFloat(in, "rate");
        clock_(a, var_GetInteger(in, "time")); if (len > 0) clock_(b, len);
        if (n && (w = ToWide(n))) { _snwprintf(t, 280, L"%ls - " TITLE, w); t[280] = 0; free(w); }
        free(n); v = (int)(var_GetFloat(in, "position") * 1000); if (r != 1.f) wsprintfW(x, L"%d.%02dx", (int)r, (int)(r * 100) % 100);
        vlc_object_release(in);
    }
    if (IsWindowEnabled(s->seek) != (in != NULL)) EnableWindow(s->seek, in != NULL);
    if (!s->drag && SendMessageW(s->seek, TBM_GETPOS, 0, 0) != v) SendMessageW(s->seek, TBM_SETPOS, TRUE, v);
    if (wcscmp(t, s->title)) { wcscpy(s->title, t); SetWindowTextW(s->wnd, t); }
    lstrcatW(a, L" / "); { wchar_t z[64]; wsprintfW(z, L"%s%s", a, b); part(s, 2, z); } part(s, 1, x);
    part(s, 0, !in ? L"Stopped" : st == PLAYLIST_PAUSED ? L"Paused" : L"Playing");
    text(s->btn[0], in && st != PLAYLIST_PAUSED ? L";" : L"4");
    vol = playlist_VolumeGet(s->pl); if (vol >= 0 && GetCapture() != s->vol) SendMessageW(s->vol, TBM_SETPOS, TRUE, (int)(vol * 100 + .5f));
    text(s->mute, playlist_MuteGet(s->pl) > 0 ? L"V" : L"X");
    if (s->showlist) refill(s);
}
static void jump(intf_sys_t *s, int sec) { input_thread_t *in = playlist_CurrentInput(s->pl); if (in) { var_SetInteger(in, "time-offset", sec * CLOCK_FREQ); vlc_object_release(in); } }
static void command(intf_thread_t *f, int id)
{
    intf_sys_t *s = f->p_sys; playlist_t *pl = s->pl; input_thread_t *in; float vol; wchar_t b[2 * MAX_PATH];
    if (id >= M_VARS) { choices(s, (id - M_VARS) / 200, NULL, (id - M_VARS) % 200); return; }
    switch (id) {
    case M_OPEN: openfiles(s, true); break;
    case M_ADD: openfiles(s, false); break;
    case M_URL: { static const struct { DLGTEMPLATE t; WORD z[4]; } D = { { DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, 0, 0, 0, 0, 200, 60 } }; DialogBoxIndirectParamW(NULL, &D.t, s->wnd, urlproc, (LPARAM)s); } break;
    case M_EXIT: libvlc_Quit(f->obj.libvlc); break;
    case M_PLAY: { bool none; playlist_Lock(pl); none = playlist_IsEmpty(pl); playlist_Unlock(pl); if (none) openfiles(s, true); else playlist_TogglePause(pl); } break;
    case M_STOP: playlist_Stop(pl); break;
    case M_PREV: playlist_Prev(pl); break;
    case M_NEXT: playlist_Next(pl); break;
    case M_BACK: jump(s, -10); break;
    case M_FWD: jump(s, 10); break;
    case M_FAST: var_TriggerCallback(pl, "rate-faster"); break;
    case M_SLOW: var_TriggerCallback(pl, "rate-slower"); break;
    case M_NORMAL: var_SetFloat(pl, "rate", 1.f); break;
    case M_LOUD: playlist_VolumeUp(pl, 1, &vol); break;
    case M_QUIET: playlist_VolumeDown(pl, 1, &vol); break;
    case M_MUTE: playlist_MuteToggle(pl); break;
    case M_FULL: case M_SHOT:
        if ((in = playlist_CurrentInput(pl))) {
            vout_thread_t *v = input_GetVout(in);
            if (v) { if (id == M_SHOT) var_TriggerCallback(v, "video-snapshot"); else { bool on = !var_GetBool(v, "fullscreen"); var_SetBool(pl, "fullscreen", on); var_SetBool(v, "fullscreen", on); } vlc_object_release(v); }
            vlc_object_release(in);
        } break;
    case M_SUB:
        if (pick(s->wnd, b, 2 * MAX_PATH, L"Add Subtitle File", L"Subtitle files\0*.ass;*.cdg;*.dks;*.idx;*.jss;*.mpl2;*.mpsub;*.pjs;*.psb;*.rt;*.sbv;*.smi;*.smil;*.srt;*.ssa;*.stl;*.sub;*.ttml;*.txt;*.usf;*.vtt\0All files\0*.*\0", 0) && (in = playlist_CurrentInput(pl))) {
            char *u = FromWide(b), *uri = u ? vlc_path2uri(u, NULL) : NULL;
            if (uri) input_AddSlave(in, SLAVE_TYPE_SPU, uri, true, true, false);
            free(uri); free(u); vlc_object_release(in);
        } break;
    case M_LIST: s->showlist = !s->showlist; s->items = 0; layout(s); if (s->showlist) refill(s); break;
    case M_CLEAR: playlist_Stop(pl); playlist_Clear(pl, pl_Unlocked); break;
    case M_LOOP: var_ToggleBool(pl, "loop"); break;
    case M_ONE: var_ToggleBool(pl, "repeat"); break;
    case M_RANDOM: var_ToggleBool(pl, "random"); break;
    case M_ABOUT: MessageBoxW(s->wnd, L"VLC media player " VERSION_W L"\nfor PiXPSP1 (Windows XP on ARM)\n\nVLC is by the VideoLAN team and its contributors, www.videolan.org.\nThis is an unofficial build, with this window in place of VLC's usual one;\nplease do not report its faults to VideoLAN.\n\n"
        L"This program comes with no warranty. You may redistribute it under the terms\nof the GNU General Public License, version 2 or later; see COPYING.txt.", L"About VLC media player", MB_ICONINFORMATION); break;
    }
    if (id < M_SEEK) tick(s);
}
static WNDPROC oldseek;
/* a click on a slider goes to where the click is, not a page that way */
static LRESULT CALLBACK slider(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) {
        RECT c, t; int a, span, max = (int)SendMessageW(w, TBM_GETRANGEMAX, 0, 0);
        SendMessageW(w, TBM_GETCHANNELRECT, 0, (LPARAM)&c); SendMessageW(w, TBM_GETTHUMBRECT, 0, (LPARAM)&t); a = (t.right - t.left) / 2; span = c.right - c.left - 2 * a;
        if (span > 0) { int v = ((short)LOWORD(lp) - c.left - a) * max / span; SendMessageW(w, TBM_SETPOS, TRUE, __MAX(0, __MIN(max, v))); SendMessageW(GetParent(w), WM_HSCROLL, TB_THUMBTRACK, (LPARAM)w); }
        m = WM_LBUTTONDOWN;
    }
    return CallWindowProcW(oldseek, w, m, wp, lp);
}
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    intf_thread_t *f = (intf_thread_t *)GetWindowLongPtrW(w, GWLP_USERDATA); intf_sys_t *s = f ? f->p_sys : NULL; int i;
    if (m == WM_NCCREATE) SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
    if (!s || !s->status) return DefWindowProcW(w, m, wp, lp);
    switch (m) {
    case WM_SIZE: if (wp != SIZE_MINIMIZED) layout(s); return 0;
    case WM_GETMINMAXINFO: if (!s->full) { ((MINMAXINFO *)lp)->ptMinTrackSize.x = 420; ((MINMAXINFO *)lp)->ptMinTrackSize.y = 150; } return 0;
    case WM_TIMER: tick(s); return 0;
    case WM_COMMAND:
        if ((HWND)lp == s->list) { if (HIWORD(wp) == LBN_DBLCLK) chosen(s, false); return 0; }
        command(f, LOWORD(wp)); return 0;
    case WM_HSCROLL:
        if ((HWND)lp == s->vol) { playlist_VolumeSet(s->pl, SendMessageW(s->vol, TBM_GETPOS, 0, 0) / 100.f); return 0; }
        s->drag = LOWORD(wp) != TB_ENDTRACK;
        if (s->drag) { input_thread_t *in = playlist_CurrentInput(s->pl); if (in) { var_SetFloat(in, "position", SendMessageW(s->seek, TBM_GETPOS, 0, 0) / 1000.f); vlc_object_release(in); } }
        return 0;
    case WM_INITMENUPOPUP:
        for (i = 0; i < NVARS; i++) if ((HMENU)wp == s->var[i]) choices(s, i, s->var[i], -1);
        if ((HMENU)wp == s->sub[5]) {
            CheckMenuItem(s->sub[5], M_LIST, s->showlist ? MF_CHECKED : 0); CheckMenuItem(s->sub[5], M_LOOP, var_GetBool(s->pl, "loop") ? MF_CHECKED : 0);
            CheckMenuItem(s->sub[5], M_ONE, var_GetBool(s->pl, "repeat") ? MF_CHECKED : 0); CheckMenuItem(s->sub[5], M_RANDOM, var_GetBool(s->pl, "random") ? MF_CHECKED : 0);
        }
        return 0;
    case WM_DROPFILES: {
        wchar_t b[2 * MAX_PATH]; int n = DragQueryFileW((HDROP)wp, ~0u, NULL, 0);
        for (i = 0; i < n; i++) if (DragQueryFileW((HDROP)wp, i, b, 2 * MAX_PATH)) add(s, b, false, !i);
        DragFinish((HDROP)wp); return 0; }
    case WM_MOUSEWHEEL: { float v; playlist_VolumeUp(s->pl, (short)HIWORD(wp) > 0 ? 1 : -1, &v); return 0; }
    case WM_CLOSE: libvlc_Quit(f->obj.libvlc); return 0;
    case UI_SIZE: fit(s, (int)wp, (int)lp); return 0;
    case UI_REPORT: report(s); return 0;
    case UI_FULL: full(s, wp != 0); return 0;
    case UI_TOP: SetWindowPos(w, wp ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); return 0;
    case UI_MENU: { POINT p; GetCursorPos(&p); SetForegroundWindow(w); TrackPopupMenu(s->ctx, TPM_RIGHTBUTTON, p.x, p.y, 0, w, NULL); return 0; }
    case UI_ERROR: case UI_ASK: {
        ask_t *a = (ask_t *)lp; int r = MessageBoxW(w, a->text ? a->text : L"", a->title ? a->title : TITLE, m == UI_ASK ? MB_YESNO | MB_ICONQUESTION : MB_ICONWARNING);
        if (a->id) { if (r == IDYES) vlc_dialog_id_post_action(a->id, 1); else vlc_dialog_id_dismiss(a->id); }
        free(a->text); free(a->title); free(a); return 0; }
    case UI_QUIT: DestroyWindow(w); return 0;
    case WM_DESTROY: KillTimer(w, 1); SetMenu(w, NULL); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}
static HWND child(intf_sys_t *s, const wchar_t *cls, const wchar_t *text, DWORD st, int id, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | st, 0, 0, 10, 10, s->wnd, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    if (font) SendMessageW(c, WM_SETFONT, (WPARAM)font, 0);
    return c;
}
static void *ui(void *arg)
{
    /* (letters of Windows' Webdings font) */
    static const struct { const wchar_t *t; int id; } B[7] = { {L"4", M_PLAY}, {L"9", M_PREV}, {L"<", M_STOP}, {L":", M_NEXT}, {L"7", M_BACK}, {L"8", M_FWD}, {L"1", M_FULL} };
    intf_thread_t *f = arg; intf_sys_t *s = f->p_sys; INITCOMMONCONTROLSEX ic = { sizeof ic, ICC_BAR_CLASSES }; WNDCLASSEXW c = { sizeof c }; MSG m; int i;
    HINSTANCE h = GetModuleHandleW(NULL); HWND status;
    InitCommonControlsEx(&ic); OleInitialize(NULL);
    c.lpfnWndProc = proc; c.hInstance = h; c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW); c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); c.lpszClassName = L"VLC PiXP window"; c.hIcon = LoadIconW(h, MAKEINTRESOURCEW(1));
    c.hIconSm = LoadImageW(h, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, 0); RegisterClassExW(&c);
    c.lpfnWndProc = DefWindowProcW; c.hbrBackground = GetStockObject(BLACK_BRUSH); c.lpszClassName = L"VLC PiXP picture"; RegisterClassExW(&c);
    s->sym = CreateFontW(-16, 0, 0, 0, 0, 0, 0, 0, SYMBOL_CHARSET, 0, 0, 0, 0, L"Webdings"); s->font = CreateFontW(-11, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Tahoma"); menus(s);
    s->wnd = CreateWindowExW(WS_EX_ACCEPTFILES, L"VLC PiXP window", TITLE, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 560, 420, NULL, s->menu, h, f);
    if (s->wnd) {
        s->pic = child(s, L"VLC PiXP picture", L"", WS_CLIPCHILDREN, 0, NULL); s->seek = child(s, TRACKBAR_CLASSW, L"Position", TBS_NOTICKS | TBS_BOTH, M_SEEK, NULL); s->vol = child(s, TRACKBAR_CLASSW, L"Volume", TBS_NOTICKS | TBS_BOTH, M_VOL, NULL);
        SendMessageW(s->seek, TBM_SETRANGE, FALSE, MAKELPARAM(0, 1000)); SendMessageW(s->vol, TBM_SETRANGE, FALSE, MAKELPARAM(0, 125)); SendMessageW(s->vol, TBM_SETPOS, FALSE, 100);
        oldseek = (WNDPROC)SetWindowLongPtrW(s->seek, GWLP_WNDPROC, (LONG_PTR)slider); SetWindowLongPtrW(s->vol, GWLP_WNDPROC, (LONG_PTR)slider);
        for (i = 0; i < 7; i++) s->btn[i] = child(s, L"BUTTON", B[i].t, 0, B[i].id, s->sym);
        s->mute = child(s, L"BUTTON", L"X", 0, M_MUTE, s->sym); s->list = child(s, L"LISTBOX", L"", WS_VSCROLL | WS_BORDER | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, M_BOX, s->font);
        status = child(s, STATUSCLASSNAMEW, L"", SBARS_SIZEGRIP, 0, NULL); s->status = status;
        layout(s); tick(s); ShowWindow(s->wnd, SW_SHOWDEFAULT); SetForegroundWindow(s->wnd); SetTimer(s->wnd, 1, 250, NULL);
    }
    vlc_sem_post(&s->ready);
    if (!s->wnd) return NULL;
    while (GetMessageW(&m, NULL, 0, 0) > 0) {
        if ((m.message == WM_KEYDOWN || m.message == WM_SYSKEYDOWN) && (m.hwnd == s->wnd || IsChild(s->wnd, m.hwnd))) {
            int k = key((UINT)m.wParam), c = k & ~KEY_MODIFIER, mod = k & KEY_MODIFIER;
            if (m.hwnd == s->list && (c == KEY_UP || c == KEY_DOWN || c == KEY_PAGEUP || c == KEY_PAGEDOWN || c == KEY_HOME || c == KEY_END)) { DispatchMessageW(&m); continue; }
            if (m.hwnd == s->list && c == KEY_ENTER) { chosen(s, false); continue; }
            if (m.hwnd == s->list && m.wParam == VK_DELETE) { chosen(s, true); continue; }
            if (k && !(m.message == WM_SYSKEYDOWN && c >= 'a' && c <= 'z') /* (menus) */ && !(mod == KEY_MODIFIER_ALT && c == ' ')) { var_SetInteger(f->obj.libvlc, "key-pressed", k); continue; }
        }
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    for (i = 0; i < 6; i++) RemoveMenu(s->ctx, 0, MF_BYPOSITION);
    DestroyMenu(s->ctx); DestroyMenu(s->menu); DeleteObject(s->sym); DeleteObject(s->font); OleUninitialize();
    UnregisterClassW(L"VLC PiXP window", h); UnregisterClassW(L"VLC PiXP picture", h);
    return NULL;
}

/* ---- what VLC calls ---- */
static void box(intf_sys_t *s, UINT m, vlc_dialog_id *id, const char *title, const char *text)
{
    ask_t *a = calloc(1, sizeof *a);
    if (a) { a->id = id; a->title = ToWide(title); a->text = ToWide(text); }
    if (!a || !PostMessageW(s->wnd, m, 0, (LPARAM)a)) { if (a) { free(a->title); free(a->text); } free(a); if (id) vlc_dialog_id_dismiss(id); }
}
static void error_(void *s, const char *title, const char *text) { box(s, UI_ERROR, NULL, title, text); }
static void question(void *s, vlc_dialog_id *id, const char *title, const char *text, vlc_dialog_question_type t, const char *no, const char *a1, const char *a2)
{
    char *b; (void)t; (void)no; (void)a2;
    if (asprintf(&b, "%s\n\nYes: %s", text, a1 ? a1 : "go on") < 0) { vlc_dialog_id_dismiss(id); return; }
    box(s, UI_ASK, id, title, b); free(b);
}
static void cancel(void *s, vlc_dialog_id *id) { (void)s; (void)id; /* (it is given back when its box is closed) */ }
/* (keys pressed in the picture come from VLC: those of the menus are for this window) */
static int shortcut(int k) { int c = k & ~KEY_MODIFIER; return (k & KEY_MODIFIER) != KEY_MODIFIER_CTRL ? 0 : c == 'o' ? M_OPEN : c == 'n' ? M_URL : c == 'l' ? M_LIST : c == 'q' ? M_EXIT : 0; }
static int pressed(vlc_object_t *o, const char *n, vlc_value_t a, vlc_value_t b, void *s) { int id = shortcut((int)b.i_int); (void)o; (void)n; (void)a; if (id) PostMessageW(((intf_sys_t *)s)->wnd, WM_COMMAND, id, 0); return VLC_SUCCESS; }
static int popup(vlc_object_t *o, const char *n, vlc_value_t a, vlc_value_t b, void *s) { (void)o; (void)n; (void)a; if (b.b_bool) PostMessageW(((intf_sys_t *)s)->wnd, UI_MENU, 0, 0); return VLC_SUCCESS; }

static int Open(vlc_object_t *o)
{
    intf_thread_t *f = (intf_thread_t *)o; intf_sys_t *s = calloc(1, sizeof *s); static const vlc_dialog_cbs cbs = { .pf_display_error = error_, .pf_display_question = question, .pf_cancel = cancel };
    if (!s) return VLC_ENOMEM;
    f->p_sys = s; s->pl = pl_Get(f); vlc_sem_init(&s->ready, 0); vlc_mutex_init(&s->lock);
    if (vlc_clone(&s->thread, ui, f, VLC_THREAD_PRIORITY_LOW)) { vlc_sem_destroy(&s->ready); free(s); return VLC_EGENERIC; }
    vlc_sem_wait(&s->ready); vlc_sem_destroy(&s->ready);
    if (!s->wnd) { vlc_join(s->thread, NULL); free(s); return VLC_EGENERIC; }
    var_Create(f->obj.libvlc, VAR, VLC_VAR_ADDRESS); var_SetAddress(f->obj.libvlc, VAR, s); var_AddCallback(f->obj.libvlc, "intf-popupmenu", popup, s); var_AddCallback(f->obj.libvlc, "key-pressed", pressed, s); vlc_dialog_provider_set_callbacks(f, &cbs, s);
    return VLC_SUCCESS;
}
static void Close(vlc_object_t *o)
{
    intf_thread_t *f = (intf_thread_t *)o; intf_sys_t *s = f->p_sys;
    vlc_dialog_provider_set_callbacks(f, NULL, NULL); var_DelCallback(f->obj.libvlc, "key-pressed", pressed, s); var_DelCallback(f->obj.libvlc, "intf-popupmenu", popup, s); var_SetAddress(f->obj.libvlc, VAR, NULL);
    PostMessageW(s->wnd, UI_QUIT, 0, 0); vlc_join(s->thread, NULL); vlc_mutex_destroy(&s->lock); free(s);
}
static int control(vout_window_t *v, int q, va_list ap)
{
    intf_sys_t *s = (intf_sys_t *)v->sys;
    switch (q) {
    case VOUT_WINDOW_SET_SIZE: { unsigned w = va_arg(ap, unsigned), h = va_arg(ap, unsigned); PostMessageW(s->wnd, UI_SIZE, w, h); return VLC_SUCCESS; }
    case VOUT_WINDOW_SET_FULLSCREEN: PostMessageW(s->wnd, UI_FULL, va_arg(ap, int), 0); return VLC_SUCCESS;
    case VOUT_WINDOW_SET_STATE: PostMessageW(s->wnd, UI_TOP, va_arg(ap, unsigned) & VOUT_WINDOW_STATE_ABOVE, 0); return VLC_SUCCESS;
    }
    return VLC_EGENERIC;
}
static int OpenWindow(vout_window_t *v, const vout_window_cfg_t *c)
{
    intf_sys_t *s = var_InheritAddress(v, VAR);
    if (!s || c->is_standalone || (c->type != VOUT_WINDOW_TYPE_INVALID && c->type != VOUT_WINDOW_TYPE_HWND)) return VLC_EGENERIC;
    v->type = VOUT_WINDOW_TYPE_HWND; v->handle.hwnd = s->pic; v->control = control; v->sys = (vout_window_sys_t *)s;
    vlc_mutex_lock(&s->lock); s->vout = v; vlc_mutex_unlock(&s->lock);
    PostMessageW(s->wnd, UI_SIZE, c->width, c->height); PostMessageW(s->wnd, UI_REPORT, 0, 0); PostMessageW(s->wnd, UI_FULL, c->is_fullscreen, 0);
    return VLC_SUCCESS;
}
static void CloseWindow_(vout_window_t *v)
{
    intf_sys_t *s = (intf_sys_t *)v->sys;
    vlc_mutex_lock(&s->lock); if (s->vout == v) s->vout = NULL; vlc_mutex_unlock(&s->lock);
    PostMessageW(s->wnd, UI_FULL, 0, 0); PostMessageW(s->wnd, UI_TOP, 0, 0);
}
vlc_module_begin()
    set_shortname("Windows")
    set_description("Window of Windows' own controls")
    set_category(CAT_INTERFACE)
    set_subcategory(SUBCAT_INTERFACE_MAIN)
    set_capability("interface", 160)
    set_callbacks(Open, Close)
    add_shortcut("winui")
    add_submodule()
        set_capability("vout window", 100)
        set_callbacks(OpenWindow, CloseWindow_)
vlc_module_end()
