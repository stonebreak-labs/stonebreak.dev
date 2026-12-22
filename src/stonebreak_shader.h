#ifndef STONEBREAK_SHADER_H
#define STONEBREAK_SHADER_H

#include <igniteui/igniteui.h>
#include <math.h>
#include <string.h>

#ifdef __wasm__
#include "shaders/stonebreak_hero_web.h"
#else
#include "shaders/stonebreak_hero_src.h"
static const uint32_t k_stonebreak_hero_frag_spv[] =
#include "shaders/stonebreak_hero.frag.spv.h"
;
#endif

#define SB_HERO_SHADER_NAME "stonebreak.hero_sdf"
#define SB_SETTLED_TIME_SEC 5.2

typedef struct {
    double   sim_time;
    float    ptr_x;           /* normalized [-1..1] target hover parallax X */
    float    ptr_y;           /* normalized [-1..1] target hover parallax Y */
    float    smooth_px;       /* spring-damped hover parallax X */
    float    smooth_py;       /* spring-damped hover parallax Y */
    float    vp_x;            /* viewport logical origin X (corrects Workbench chrome offset) */
    float    vp_y;            /* viewport logical origin Y (corrects Workbench chrome offset) */
    float    vp_w;            /* viewport logical width */
    float    vp_h;            /* viewport logical height */
    float    orbit_yaw;       /* unconstrained 360-deg click-drag orbit yaw (rad) */
    float    orbit_pitch;     /* wide click-drag orbit pitch [-1.15..+1.15] rad */
    float    orbit_vel_yaw;   /* angular momentum yaw (rad/s) */
    float    orbit_vel_pitch; /* angular momentum pitch (rad/s) */
    float    drag_last_x;     /* last pointer X during active canvas drag */
    float    drag_last_y;     /* last pointer Y during active canvas drag */
    uint64_t drag_last_ms;    /* timestamp of last drag sample */
    bool     dragging;        /* true while left-dragging the 3D canvas */
    bool     resetting_orbit; /* true while smoothly gliding orbit back to 0 */
    float    hero_x_sh;       /* exponentially damped horizontal framing shift (drawer glide) */
    float    target_hero_x;   /* target horizontal framing shift (0 closed, -0.24 split, -0.34 wide) */
    float    top_opacity;     /* computed paint-only reveal for top chrome */
    float    hero_opacity;    /* computed paint-only reveal for bottom hero dock */
} sb_sim_t;

static inline float sb_wrap_angle_pi(float a) {
    const float two_pi = 6.28318530718f;
    const float pi     = 3.14159265359f;
    while (a > pi)  a -= two_pi;
    while (a < -pi) a += two_pi;
    return a;
}

static inline float sb_clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static inline float sb_smoothstep(float e0, float e1, float x) {
    float t = sb_clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static inline float sb_ease_out_cubic(float t) {
    float u = 1.0f - sb_clampf(t, 0.0f, 1.0f);
    return 1.0f - u * u * u;
}

static inline float sb_ease_in_pow(float t, float p) {
    return powf(sb_clampf(t, 0.0f, 1.0f), p);
}

static inline iui_shader_t sb_hero_shader_register(iui_ctx_t *ctx) {
    iui_shader_desc_t desc = {
        .name             = SB_HERO_SHADER_NAME,
#ifdef __wasm__
        .spirv_words      = NULL,
        .spirv_word_count = 0u,
        .wgsl_src         = k_stonebreak_hero_wgsl,
        .glsl_es300_src   = k_stonebreak_hero_webgl2,
#else
        .spirv_words      = k_stonebreak_hero_frag_spv,
        .spirv_word_count = (uint32_t)(sizeof(k_stonebreak_hero_frag_spv) / sizeof(k_stonebreak_hero_frag_spv[0])),
        .wgsl_src         = NULL,
        .glsl_es300_src   = NULL,
#endif
    };
    return iui_shader_register(ctx, &desc);
}

#ifndef __wasm__
static inline iui_shader_t sb_hero_shader_apply_spirv(iui_ctx_t *ctx,
                                                      const uint32_t *words,
                                                      uint32_t word_count) {
    iui_shader_desc_t desc = {
        .name             = SB_HERO_SHADER_NAME,
        .spirv_words      = words,
        .spirv_word_count = word_count,
        .wgsl_src         = NULL,
        .glsl_es300_src   = NULL,
    };
    return iui_shader_register(ctx, &desc);
}
#else
static inline iui_shader_t sb_hero_shader_apply_web(iui_ctx_t *ctx,
                                                    const char *wgsl_src,
                                                    const char *glsl_es300_src) {
    iui_shader_desc_t desc = {
        .name             = SB_HERO_SHADER_NAME,
        .spirv_words      = NULL,
        .spirv_word_count = 0u,
        .wgsl_src         = wgsl_src ? wgsl_src : k_stonebreak_hero_wgsl,
        .glsl_es300_src   = glsl_es300_src ? glsl_es300_src : k_stonebreak_hero_webgl2,
    };
    return iui_shader_register(ctx, &desc);
}
#endif

/*
 * Advance 4-second cinematic arrival choreography & pack 96 uniform floats (24 x vec4).
 * Pure C11 computes all rigid-body basalt transforms once per frame so the fragment
 * shader performs zero per-pixel physics math.
 */
static inline void sb_sim_pack_params(const iui_ctx_t *ctx, sb_sim_t *sim,
                                      float out_params[IUI_SHADER_MAX_PARAMS]) {
    memset(out_params, 0, sizeof(float) * IUI_SHADER_MAX_PARAMS);
    float t = (float)sim->sim_time;

    /* 1. Explosive Thunderbolt Descent of Twin Crest (0.48s -> 0.98s) + Impact Plunge Recoil */
    float desc_u = sb_clampf((t - 0.48f) / 0.50f, 0.0f, 1.0f);
    float settle_u = sb_smoothstep(2.35f, 3.85f, t);
    float strike_t = (t > 0.96f) ? (t - 0.96f) : 0.0f;
    float plunge = -sinf(sb_clampf(strike_t * 14.0f, 0.0f, 3.14159265f)) * expf(-strike_t * 6.5f) * 0.13f;
    float crest_y = 2.75f * (1.0f - sb_ease_in_pow(desc_u, 3.15f)) + 0.04f + plunge;
    crest_y += sinf(t * 1.15f) * 0.022f * settle_u;

    /* 2. Explosive Cleavage Impulse & Hinged Outward Basalt Split (0.96s -> 2.35s) */
    float shatter_raw = sb_clampf((t - 0.96f) / 1.38f, 0.0f, 1.0f);
    /* High initial impulse blast curve: snaps open violently on impact, decelerates with stone mass */
    float inv_s = 1.0f - shatter_raw;
    float blast = 1.0f - inv_s * inv_s * inv_s * inv_s * sqrtf(inv_s > 0.0f ? inv_s : 0.0f);
    float settle_bump = sinf(shatter_raw * 3.14159265f) * inv_s * 0.085f;
    float shatter_t = blast;

    /* Crisp impact shock-flash & expanding kinetic ring peaking right on strike */
    float imp_rise = sb_smoothstep(0.94f, 1.02f, t);
    float imp_fall = 1.0f - sb_smoothstep(1.02f, 1.72f, t);
    float impact_flash = imp_rise * imp_fall * 0.52f;

    /* Molten lava crescent stays completely dormant during prelude, erupts explosively on strike */
    float lava_ignite = sb_smoothstep(0.94f, 1.48f, t);

    /* 3. UI Reveal Choreography (2.35s -> 3.85s, pure paint-only opacity) */
    sim->top_opacity  = sb_smoothstep(2.35f, 3.30f, t);
    sim->hero_opacity = sb_smoothstep(2.65f, 3.85f, t);

    /* 4. Isometric Framing + Damped Impact Camera Recoil + Spring-Damped Pointer Parallax */
    float aspect = (sim->vp_h > 1.0f) ? (sim->vp_w / sim->vp_h) : 1.777f;
    float narrow = sb_clampf((1.25f - aspect) / 0.75f, 0.0f, 1.0f);

    float cam_glide  = sb_smoothstep(0.0f, 3.85f, t);
    float shake_env  = expf(-strike_t * 9.5f) * sb_smoothstep(0.95f, 0.99f, t);
    float shake_y    = -sinf(strike_t * 42.0f) * shake_env * 0.085f;
    float shake_p    = -sinf(strike_t * 36.0f) * shake_env * 0.032f;
    float shake_yaw  =  cosf(strike_t * 31.0f) * shake_env * 0.020f;
    float shake_kick =  shake_env * 0.24f;

    /* Prelude pushes slightly in to build tension, kicks back on impact, settles cleanly */
    float tension_in = sb_smoothstep(0.0f, 0.95f, t) * (1.0f - sb_smoothstep(0.95f, 1.85f, t));
    float base_yaw   = -0.06f + 0.12f * cam_glide + sinf(t * 0.34f) * 0.030f * settle_u;
    float base_pitch = -0.06f - 0.03f * cam_glide + cosf(t * 0.27f) * 0.015f * settle_u;
    /* Gentle diorama hover parallax (+-10.3 deg yaw, +-5.7 deg pitch) + unconstrained 360-deg click-drag orbit */
    float cam_yaw    = base_yaw + shake_yaw + sim->orbit_yaw + sim->smooth_px * 0.18f;
    float cam_pitch  = sb_clampf(base_pitch + shake_p + sim->orbit_pitch - sim->smooth_py * 0.10f,
                                 -1.15f, 1.15f);
    float cam_dist   = (5.75f - 0.20f * tension_in + 0.65f * cam_glide + shake_kick) - narrow * 0.18f;
    float cam_y_off  = -0.01f + shake_y;
    /* Comfortable framing: generous headroom above twin horns + clean clearance above sleek bottom card */
    float hero_y_sh  = 0.115f + narrow * 0.095f;
    float hero_x_sh  = sim->hero_x_sh * (1.0f - narrow);

    /* 5. Runtime GPU Capability Tiering (derived from hardware, never single-machine constants) */
    iui_gpu_tier_t tier = ctx ? iui_ctx_gpu_tier(ctx) : IUI_GPU_TIER_FULL;
    float gpu_tier_f = (float)tier;
    float max_steps  = (tier == IUI_GPU_TIER_FULL) ? 34.0f
                     : (tier == IUI_GPU_TIER_LOW_POWER) ? 26.0f : 18.0f;

    /* u_params[0]: (sim_time, shatter_t, crest_y, ui_reveal) */
    out_params[0] = t;
    out_params[1] = shatter_t;
    out_params[2] = crest_y;
    out_params[3] = sim->hero_opacity;

    /* u_params[1]: (cam_yaw, cam_pitch, cam_dist, cam_y_off) */
    out_params[4] = cam_yaw;
    out_params[5] = cam_pitch;
    out_params[6] = cam_dist;
    out_params[7] = cam_y_off;

    /* u_params[2]: (lava_ignite, impact_flash, gpu_tier, max_steps) */
    out_params[8]  = lava_ignite;
    out_params[9]  = impact_flash;
    out_params[10] = gpu_tier_f;
    out_params[11] = max_steps;

    /*
     * u_params[3..4]: Left & Right Basalt Cube Halves
     *   - Interlocked seamlessly at t=0 (0.00 gap) into a single corner-facing isometric cube.
     *   - On impact, cleave explosively OUTWARD & DOWNWARD (\  /) with clean clearance above
     *     the molten lava crescent from every mouse orbit angle!
     */
    float shock_hop = sinf(shatter_raw * 3.14159265f) * inv_s * 0.14f;
    float l_bob = sinf(t * 0.85f + 0.6f) * 0.010f * settle_u;
    out_params[12] = -(0.72f * blast + 0.06f * settle_bump);
    out_params[13] =  0.00f + 0.13f * blast + shock_hop + l_bob;
    out_params[14] = -0.06f * blast;
    out_params[15] = -(0.60f * blast + 0.07f * settle_bump);

    float r_bob = sinf(t * 0.85f + 2.4f) * 0.010f * settle_u;
    out_params[16] =  (0.72f * blast + 0.06f * settle_bump);
    out_params[17] =  0.00f + 0.13f * blast + shock_hop + r_bob;
    out_params[18] = -0.06f * blast;
    out_params[19] =  (0.60f * blast + 0.07f * settle_bump);

    /*
     * u_params[5..10] (shards 0..5) + u_params[12..15] (shards 6..9):
     * 10 Explosive Ballistic Basalt Shards (mix of chunky broken stone pieces + jagged splinters)
     */
    static const float k_shards[10][4] = {
        /* target_x, target_y, target_z, phase */
        { -0.62f,  0.74f,  0.14f, 0.4f },
        {  0.60f,  0.78f,  0.10f, 1.7f },
        { -1.24f,  0.54f,  0.06f, 2.9f },
        {  1.26f,  0.58f,  0.04f, 4.1f },
        { -0.46f,  0.40f,  0.34f, 5.2f },
        {  0.48f,  0.36f,  0.32f, 6.0f },
        /* Lower fractured rubble chunks peeling off the broken stone bases cleanly above the crescent */
        { -0.44f, -0.58f,  0.22f, 1.1f },
        {  0.46f, -0.56f,  0.20f, 2.3f },
        /* High outer blast splinters */
        { -0.94f,  0.88f, -0.10f, 3.6f },
        {  0.96f,  0.92f, -0.12f, 4.9f },
    };
    float sh_blast = 1.0f - inv_s * inv_s * inv_s * inv_s;
    for (int i = 0; i < 10; i++) {
        float ph = k_shards[i][3];
        float arc = sinf(shatter_raw * 3.14159265f) * (0.34f - 0.05f * (float)(i % 3)) * (0.45f + 0.55f * inv_s);
        float bob = sinf(t * (0.95f + 0.11f * (float)i) + ph) * 0.022f * settle_u;
        float sx = k_shards[i][0] * sh_blast;
        float sy = -0.04f + (k_shards[i][1] + 0.04f) * sh_blast + arc + bob;
        float sz = k_shards[i][2] * sh_blast;
        float sr = ph + sh_blast * 4.40f + t * 0.24f * settle_u;
        int slot = (i < 6) ? (5 + i) : (12 + (i - 6));
        out_params[slot * 4 + 0] = sx;
        out_params[slot * 4 + 1] = sy;
        out_params[slot * 4 + 2] = sz;
        out_params[slot * 4 + 3] = sr;
    }

    /* u_params[11]: viewport framing metadata (aspect, hero_y_sh, hero_x_sh, unused) */
    out_params[44] = aspect;
    out_params[45] = hero_y_sh;
    out_params[46] = hero_x_sh;
    out_params[47] = 0.0f;
}

#endif /* STONEBREAK_SHADER_H */
