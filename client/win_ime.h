// Platform DPI awareness & IME isolation (separate TU to avoid windows.h/raylib.h clash).
#ifndef WIN_IME_H
#define WIN_IME_H

// Call BEFORE InitWindow() so Windows renders crisp 1:1 native physical pixels (no blurry bitmap scaling).
void win_dpi_enable_native(void);

// Disable IME during active FPS gameplay so WASD/Space/Q never open Chinese candidate windows;
// re-enable when returning to menus or typing in text fields.
void win_ime_set_gameplay(void *native_window_handle, int gameplay_mode);

// Opens native OS image picker (PNG/JPG/BMP) for custom player avatars; returns 1 on selection.
int  win_pick_image_file(char *out_path, int cap);
// Opens native OS picker for Minecraft client .jar files; returns 1 on selection.
int  win_pick_jar_file(char *out_path, int cap);
// Opens native OS picker for OpenMCFPS custom map files (.omcv / .txt); returns 1 on selection.
int  win_pick_map_file(char *out_path, int cap);

#endif
