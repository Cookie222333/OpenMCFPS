#include "win_ime.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <imm.h>
#include <stdio.h>

typedef BOOL (WINAPI *SetDpiCtxFn)(DPI_AWARENESS_CONTEXT);

static int ime_last_mode = -1;

void win_dpi_enable_native(void)
{
    HMODULE u32 = GetModuleHandleA("user32.dll");
    if (u32) {
        SetDpiCtxFn fn = (SetDpiCtxFn)(void *)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (fn && fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) return;
    }
    SetProcessDPIAware();
}

void win_ime_set_gameplay(void *native_window_handle, int gameplay_mode)
{
    HWND hwnd = (HWND)native_window_handle;
    if (!hwnd) hwnd = GetActiveWindow();
    if (!hwnd) return;
    if (ime_last_mode == gameplay_mode) return;
    ime_last_mode = gameplay_mode;

    if (gameplay_mode) {
        // Cancel any in-progress composition string and detach IME cleanly during FPS play
        HIMC imc = ImmGetContext(hwnd);
        if (imc) {
            ImmNotifyIME(imc, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            ImmSetOpenStatus(imc, FALSE);
            ImmReleaseContext(hwnd, imc);
        }
        ImmAssociateContextEx(hwnd, NULL, 0);
    } else {
        // Restore default system IME for menus / text boxes
        ImmAssociateContextEx(hwnd, NULL, IACE_DEFAULT);
    }
}

int win_pick_image_file(char *out_path, int cap)
{
    if (!out_path || cap < 8) return 0;
    char buf[260] = { 0 };
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.lpstrFilter = "Image Files (*.png;*.jpg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0All Files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof buf - 1);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) {
        snprintf(out_path, (size_t)cap, "%s", buf);
        return 1;
    }
    return 0;
}

int win_pick_jar_file(char *out_path, int cap)
{
    if (!out_path || cap < 8) return 0;
    char buf[512] = { 0 };
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.lpstrFilter = "Minecraft JAR (*.jar;*.zip)\0*.jar;*.zip\0All Files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof buf - 1);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) {
        snprintf(out_path, (size_t)cap, "%s", buf);
        return 1;
    }
    return 0;
}

int win_pick_map_file(char *out_path, int cap)
{
    if (!out_path || cap < 8) return 0;
    char buf[512] = { 0 };
    OPENFILENAMEA ofn;
    ZeroMemory(&ofn, sizeof ofn);
    ofn.lStructSize = sizeof ofn;
    ofn.lpstrFilter = "OpenMCFPS Map (*.omcv;*.txt)\0*.omcv;*.txt\0All Files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = (DWORD)(sizeof buf - 1);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) {
        snprintf(out_path, (size_t)cap, "%s", buf);
        return 1;
    }
    return 0;
}
#else
void win_dpi_enable_native(void) {}
void win_ime_set_gameplay(void *native_window_handle, int gameplay_mode)
{
    (void)native_window_handle; (void)gameplay_mode;
}
int win_pick_image_file(char *out_path, int cap) { (void)out_path; (void)cap; return 0; }
int win_pick_jar_file(char *out_path, int cap) { (void)out_path; (void)cap; return 0; }
int win_pick_map_file(char *out_path, int cap) { (void)out_path; (void)cap; return 0; }
#endif
