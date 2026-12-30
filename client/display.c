#include "display.h"
#include "win_ime.h"

static int is_borderless_fs = 0;
static int saved_x = 120, saved_y = 80, saved_w = 1280, saved_h = 720;

void display_init(int start_fullscreen, const char *title)
{
    win_dpi_enable_native();
    // Do NOT set FLAG_WINDOW_HIGHDPI on Windows with PerMonitorV2; unlock FPS (no VSync/120 cap)!
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, title);
    SetWindowMinSize(960, 540);
    SetExitKey(KEY_NULL);
    SetTargetFPS(0);
    SetMouseOffset(0, 0);
    SetMouseScale(1.0f, 1.0f);

    // Center initial window gracefully on current monitor at ~80% size when high-res display detected
    int mon = GetCurrentMonitor();
    int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
    if (mw >= 1600 && mh >= 900) {
        int ww = (int)(mw * 0.80f), wh = (int)(mh * 0.80f);
        if (ww > 1920) ww = 1920;
        if (wh > 1080) wh = 1080;
        Vector2 mp = GetMonitorPosition(mon);
        saved_w = ww; saved_h = wh;
        saved_x = (int)mp.x + (mw - ww) / 2;
        saved_y = (int)mp.y + (mh - wh) / 2;
        SetWindowSize(saved_w, saved_h);
        SetWindowPosition(saved_x, saved_y);
    }

    if (start_fullscreen) display_set_fullscreen(1);
}

void display_set_fullscreen(int fullscreen)
{
    int want = fullscreen ? 1 : 0;
    if (want == is_borderless_fs) return;

    int mon = GetCurrentMonitor();
    if (want) {
        Vector2 pos = GetWindowPosition();
        saved_x = (int)pos.x; saved_y = (int)pos.y;
        saved_w = GetScreenWidth(); saved_h = GetScreenHeight();
        if (saved_w < 960) saved_w = 1280;
        if (saved_h < 540) saved_h = 720;

        // True native-resolution borderless fullscreen: NEVER stretches display or blurs IME!
        int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
        Vector2 mp = GetMonitorPosition(mon);
        SetWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowPosition((int)mp.x, (int)mp.y);
        SetWindowSize(mw, mh);
        is_borderless_fs = 1;
    } else {
        ClearWindowState(FLAG_WINDOW_UNDECORATED);
        SetWindowSize(saved_w, saved_h);
        SetWindowPosition(saved_x, saved_y);
        is_borderless_fs = 0;
    }
    SetMouseOffset(0, 0);
    SetMouseScale(1.0f, 1.0f);
}

int display_is_fullscreen(void) { return is_borderless_fs; }

void display_toggle_fullscreen(void) { display_set_fullscreen(!is_borderless_fs); }

void display_begin_frame(void)
{
    // Keep mouse scale locked 1:1 with logical window coordinates every frame
    SetMouseOffset(0, 0);
    SetMouseScale(1.0f, 1.0f);
}

void display_set_gameplay_ime(int in_gameplay)
{
    win_ime_set_gameplay(GetWindowHandle(), in_gameplay);
}

int display_w(void) { int w = GetScreenWidth(); return w > 0 ? w : 1280; }
int display_h(void) { int h = GetScreenHeight(); return h > 0 ? h : 720; }

float display_ui_scale(void)
{
    float sx = (float)display_w() / 1920.0f;
    float sy = (float)display_h() / 1080.0f;
    float s = sx < sy ? sx : sy;
    if (s < 0.58f) s = 0.58f;
    if (s > 1.85f) s = 1.85f;
    return s;
}

Vector2 display_mouse(void)
{
    return GetMousePosition();
}
