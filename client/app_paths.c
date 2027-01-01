#include "app_paths.h"

#include "raylib.h"
#include <stdio.h>

void app_paths_init(void)
{
    const char *font = "assets/fonts/openmcfps_zh.ttf";
    if (FileExists(font)) return;

    char path[4096];
    const char *app_dir = GetApplicationDirectory();
    int n = snprintf(path, sizeof path, "%s%s", app_dir, font);
    if (n > 0 && (size_t)n < sizeof path && FileExists(path)) {
        if (!ChangeDirectory(app_dir))
            TraceLog(LOG_WARNING, "ASSETS: Could not enter application directory: %s", app_dir);
    } else {
        TraceLog(LOG_WARNING, "ASSETS: Bundled font not found in working or application directory");
    }
}
