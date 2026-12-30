// Real-time GLSL 330 animated liquid water shader (BSL-inspired waves, Fresnel sky reflection & sun specular).
#include "shader_water.h"

static Shader sh_water = { 0 };
static int    sw_ready = 0;
static int    loc_sun, loc_scol, loc_sky, loc_fog, loc_cam, loc_fd, loc_time, loc_qual;

static const char *VS_WATER =
    "#version 330\n"
    "in vec3 vertexPosition; in vec2 vertexTexCoord; in vec3 vertexNormal; in vec4 vertexColor;\n"
    "uniform mat4 mvp; uniform mat4 matModel; uniform float uTime;\n"
    "out vec2 fragTexCoord; out vec4 fragColor; out vec3 fragNormal; out vec3 fragPos;\n"
    "void main() {\n"
    "  vec3 wp = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "  float wave = sin(wp.x * 1.8 + uTime * 2.4) * 0.028 + cos(wp.z * 2.1 - uTime * 2.0) * 0.024;\n"
    "  vec3 lp = vertexPosition;\n"
    "  if (vertexNormal.y > 0.5) { lp.y += wave; wp.y += wave; }\n"
    "  fragTexCoord = vertexTexCoord; fragColor = vertexColor; fragNormal = vertexNormal; fragPos = wp;\n"
    "  gl_Position = mvp * vec4(lp, 1.0);\n"
    "}\n";

static const char *FS_WATER =
    "#version 330\n"
    "in vec2 fragTexCoord; in vec4 fragColor; in vec3 fragNormal; in vec3 fragPos;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec3 uSunDir; uniform vec3 uSunCol; uniform vec3 uSkyCol; uniform vec3 uFogCol;\n"
    "uniform vec3 uCamPos; uniform float uFogDist; uniform float uTime; uniform float uQual;\n"
    "out vec4 finalColor;\n"
    "void main() {\n"
    "  vec2 p = fragPos.xz;\n"
    "  float t = uTime;\n"
    "  // 3-layer animated water ripples\n"
    "  float w1 = sin(p.x * 2.6 + p.y * 1.4 + t * 2.6);\n"
    "  float w2 = cos(p.x * 3.8 - p.y * 2.9 - t * 3.1);\n"
    "  float w3 = sin(p.x * 6.2 + p.y * 5.4 + t * 4.2);\n"
    "  vec3 n = normalize(fragNormal);\n"
    "  if (abs(n.y) > 0.5) {\n"
    "    float sx = (w1 * 0.07 + w2 * 0.05 + w3 * 0.03) * (n.y > 0.0 ? 1.0 : -1.0);\n"
    "    float sz = (w2 * 0.07 - w1 * 0.05 + w3 * 0.03) * (n.y > 0.0 ? 1.0 : -1.0);\n"
    "    n = normalize(vec3(sx, n.y, sz));\n"
    "  }\n"
    "  vec3 l = normalize(uSunDir);\n"
    "  vec3 v = normalize(uCamPos - fragPos);\n"
    "  if (dot(n, v) < 0.0) n = -n;\n"
    "  float ndv = max(dot(n, v), 0.0);\n"
    "  float fres = clamp(0.06 + 0.94 * pow(1.0 - ndv, 3.6), 0.06, 0.95);\n"
    "  // Animated underwater caustics + crystal teal-azure tint\n"
    "  float caus = smoothstep(0.35, 0.95, 0.5 + 0.25 * w1 + 0.25 * w2 + 0.15 * w3);\n"
    "  vec3 shallowCol = vec3(0.11, 0.54, 0.72) * (0.85 + caus * 0.35);\n"
    "  vec3 deepCol    = vec3(0.04, 0.24, 0.44);\n"
    "  vec3 waterBody  = mix(shallowCol, deepCol, clamp(1.0 - ndv, 0.0, 0.85));\n"
    "  waterBody *= (uSkyCol * 0.65 + uSunCol * 0.55);\n"
    "  // Sky & sun specular reflection\n"
    "  vec3 reflDir = reflect(-v, n);\n"
    "  vec3 skyRefl = mix(uFogCol * 0.95, uSkyCol * 1.25, clamp(reflDir.y * 0.85 + 0.25, 0.0, 1.0));\n"
    "  vec3 h = normalize(l + v);\n"
    "  float glint = pow(max(dot(n, h), 0.0), (uQual >= 2.0) ? 140.0 : 64.0) * 1.65;\n"
    "  float foam = smoothstep(0.84, 0.98, 0.5 + 0.32 * w1 + 0.26 * w3) * 0.16;\n"
    "  vec3 col = mix(waterBody, skyRefl, fres * 0.76) + uSunCol * glint + vec3(foam);\n"
    "  float dist = length(fragPos - uCamPos);\n"
    "  float fog = clamp(1.0 - exp(-pow(max(dist - 22.0, 0.0) / max(uFogDist, 28.0), 1.32)), 0.0, 0.55);\n"
    "  col = mix(col, uFogCol, fog);\n"
    "  float alpha = clamp(0.58 + fres * 0.34 + glint * 0.25, 0.56, 0.92);\n"
    "  finalColor = vec4(col, alpha);\n"
    "}\n";

void shader_water_init(void)
{
    if (sw_ready) return;
    sh_water = LoadShaderFromMemory(VS_WATER, FS_WATER);
    loc_sun  = GetShaderLocation(sh_water, "uSunDir");
    loc_scol = GetShaderLocation(sh_water, "uSunCol");
    loc_sky  = GetShaderLocation(sh_water, "uSkyCol");
    loc_fog  = GetShaderLocation(sh_water, "uFogCol");
    loc_cam  = GetShaderLocation(sh_water, "uCamPos");
    loc_fd   = GetShaderLocation(sh_water, "uFogDist");
    loc_time = GetShaderLocation(sh_water, "uTime");
    loc_qual = GetShaderLocation(sh_water, "uQual");
    sw_ready = 1;
}

void shader_water_shutdown(void)
{
    if (!sw_ready) return;
    UnloadShader(sh_water);
    sh_water = (Shader){ 0 };
    sw_ready = 0;
}

Shader shader_water_get(void) { return sh_water; }

void shader_water_update(const WeatherState *ws, Vector3 cam_pos, float time_sec, float fog_dist, float quality)
{
    if (!sw_ready || !ws) return;
    float sun[3] = { ws->sun_dir.x, ws->sun_dir.y, ws->sun_dir.z };
    float cp[3]  = { cam_pos.x, cam_pos.y, cam_pos.z };
    SetShaderValue(sh_water, loc_sun,  sun,         SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_water, loc_scol, ws->sun_col, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_water, loc_sky,  ws->sky_col, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_water, loc_fog,  ws->fog_col, SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_water, loc_cam,  cp,          SHADER_UNIFORM_VEC3);
    SetShaderValue(sh_water, loc_fd,   &fog_dist,   SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh_water, loc_time, &time_sec,   SHADER_UNIFORM_FLOAT);
    SetShaderValue(sh_water, loc_qual, &quality,    SHADER_UNIFORM_FLOAT);
}
