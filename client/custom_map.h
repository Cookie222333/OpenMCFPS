// In-game custom map importer (.omcv / .txt via drag-and-drop or file picker) with cross-platform registry.
#ifndef CUSTOM_MAP_H
#define CUSTOM_MAP_H

int  custom_map_import_file(const char *src_path, char *out_code, int cap);
int  custom_map_poll_drop(int *out_map_idx);
void custom_map_draw_toast(void);
void custom_map_notify(const char *msg);

#endif
