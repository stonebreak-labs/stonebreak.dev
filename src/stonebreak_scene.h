#ifndef STONEBREAK_SCENE_H
#define STONEBREAK_SCENE_H

#include <igni/short.h>
#include "stonebreak_shader.h"
#include <string.h>

enum {
    SB_CMD_REPLAY       = 1u,
    SB_CMD_SETTLE       = 2u,
    SB_CMD_TOGGLE_ANIM  = 3u,
    SB_CMD_RESET_CAMERA = 4u,
    SB_CMD_TOGGLE_SHADER = 5u,
    SB_CMD_TOGGLE_THEME = 6u,
    SB_CMD_OPEN_IGNI    = 7u,
    SB_CMD_OPEN_GITHUB  = 8u,
    SB_CMD_COPY_EMAIL   = 9u,
};

typedef struct {
    ig_win_t      win;
    ig_node_t     root_box;
    ig_node_t     canvas_node;
    ig_node_t     topbar_node;
    ig_node_t     built_btn;
    ig_node_t     shader_btn;
    ig_node_t     shader_panel;
    ig_node_t     shader_close_btn;
    ig_shader_t   hero_shader;
    ig_doc_t      shader_doc;
    ig_keymap_t  *keymap;
    ig_sig_bool_t animate_sig;
    ig_sig_f32_t  top_opacity_sig;
    ig_sig_f32_t  hero_opacity_sig;
    ig_sig_bool_t shader_open_sig;
    ig_sig_bool_t shader_wide_sig;
    sb_sim_t      sim;
    uint64_t      toast_seq;
    bool          shader_trapped;
    bool          start_settled;
} sb_app_t;

/* ==================== Simulation, Camera & Drawer Controllers ==================== */

static void sb_notify(ig_ctx_t *ctx, sb_app_t *app, const char *msg, ig_tone_t tone) {
    if (!ctx || !app || !msg || !msg[0]) return;
    ig_toast_mgr_t *toasts = ig_win_toasts(ctx, app->win);
    if (!toasts) return;
    app->toast_seq++;
    (void)ig_toast_push_keyed(toasts, app->toast_seq, msg, tone, 2100u);
}

static void sb_sync_shader_and_ui(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_node_is_alive(ctx, app->canvas_node)) return;
    float params[IG_SHADER_MAX_PARAMS];
    sb_sim_pack_params(ctx, &app->sim, params);
    ig_shader_canvas_set_params(ctx, app->canvas_node, params, IG_SHADER_MAX_PARAMS);
    /* Paint-only opacity updates (layout_passes_delta == 0) */
    if (ig_sig_is_alive(ctx, app->top_opacity_sig.sig)) {
        ig_set(ctx, app->top_opacity_sig, app->sim.top_opacity);
    }
    if (ig_sig_is_alive(ctx, app->hero_opacity_sig.sig)) {
        ig_set(ctx, app->hero_opacity_sig, app->sim.hero_opacity);
    }
}

static void sb_set_canvas_cursor(ig_ctx_t *ctx, sb_app_t *app, ig_cursor_t cursor) {
    if (!ctx || !app || !ig_node_is_alive(ctx, app->canvas_node)) return;
    const ig_style_t *cur = ig_node_get_style(ctx, app->canvas_node);
    if (!cur || cur->cursor == cursor) return;
    ig_style_t st = *cur;
    st.cursor = cursor;
    ig_node_set_style(ctx, app->canvas_node, &st);
}

static void sb_reset_camera(ig_ctx_t *ctx, sb_app_t *app, bool announce) {
    if (!ctx || !app) return;
    bool moved = (fabsf(app->sim.orbit_yaw) > 0.02f ||
                  fabsf(app->sim.orbit_pitch) > 0.02f ||
                  fabsf(app->sim.zoom_offset) > 0.02f ||
                  fabsf(app->sim.target_zoom) > 0.02f);
    app->sim.orbit_vel_yaw   = 0.0f;
    app->sim.orbit_vel_pitch = 0.0f;
    app->sim.orbit_yaw       = sb_wrap_angle_pi(app->sim.orbit_yaw);
    app->sim.target_zoom     = 0.0f;
    if (ig_sig_is_alive(ctx, app->animate_sig.sig) && ig_get(ctx, app->animate_sig)) {
        app->sim.resetting_orbit = true;
    } else {
        app->sim.orbit_yaw       = 0.0f;
        app->sim.orbit_pitch     = 0.0f;
        app->sim.zoom_offset     = 0.0f;
        app->sim.resetting_orbit = false;
    }
    sb_sync_shader_and_ui(ctx, app);
    if (announce && moved) {
        sb_notify(ctx, app, "Camera reset to hero framing", IG_TONE_ACCENT);
    }
}

static void sb_apply_drawer_sizing(ig_ctx_t *ctx, sb_app_t *app);

static void sb_update_hero_x_target(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    bool open = ig_sig_is_alive(ctx, app->shader_open_sig.sig) && ig_get(ctx, app->shader_open_sig);
    bool wide = ig_sig_is_alive(ctx, app->shader_wide_sig.sig) && ig_get(ctx, app->shader_wide_sig);
    app->sim.target_hero_x = !open ? 0.0f : (wide ? -0.34f : -0.24f);
    if (!ig_sig_is_alive(ctx, app->animate_sig.sig) || !ig_get(ctx, app->animate_sig)) {
        app->sim.hero_x_sh = app->sim.target_hero_x;
    }
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_on_frame(ig_ctx_t *ctx, double now_ms, double dt_sec, void *ud) {
    (void)now_ms;
    sb_app_t *app = (sb_app_t *)ud;
    if (!app) return;
    float dt = (float)dt_sec;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;

    app->sim.sim_time += (double)dt;

    /* Smooth natural damping for passive hover parallax */
    float k_ptr = 1.0f - expf(-dt * 4.2f);
    app->sim.smooth_px += (app->sim.ptr_x - app->sim.smooth_px) * k_ptr;
    app->sim.smooth_py += (app->sim.ptr_y - app->sim.smooth_py) * k_ptr;

    /* Smooth horizontal monolith glide when Live Shader Studio opens/toggles Wide */
    float k_x = 1.0f - expf(-dt * 8.5f);
    app->sim.hero_x_sh += (app->sim.target_hero_x - app->sim.hero_x_sh) * k_x;
    if (fabsf(app->sim.target_hero_x - app->sim.hero_x_sh) < 0.0005f) {
        app->sim.hero_x_sh = app->sim.target_hero_x;
    }

    /* Smooth wheel/trackpad zoom damping */
    float k_zoom = 1.0f - expf(-dt * 10.0f);
    app->sim.zoom_offset += (app->sim.target_zoom - app->sim.zoom_offset) * k_zoom;
    if (fabsf(app->sim.target_zoom - app->sim.zoom_offset) < 0.0005f) {
        app->sim.zoom_offset = app->sim.target_zoom;
    }

    if (app->sim.resetting_orbit) {
        float k_rst = 1.0f - expf(-dt * 7.5f);
        app->sim.orbit_yaw   += (0.0f - app->sim.orbit_yaw)   * k_rst;
        app->sim.orbit_pitch += (0.0f - app->sim.orbit_pitch) * k_rst;
        if (fabsf(app->sim.orbit_yaw) < 0.001f && fabsf(app->sim.orbit_pitch) < 0.001f) {
            app->sim.orbit_yaw       = 0.0f;
            app->sim.orbit_pitch     = 0.0f;
            app->sim.resetting_orbit = false;
        }
    } else if (!app->sim.dragging) {
        /* Smooth angular momentum inertia coasting after drag release */
        if (fabsf(app->sim.orbit_vel_yaw) > 0.002f || fabsf(app->sim.orbit_vel_pitch) > 0.002f) {
            app->sim.orbit_yaw += app->sim.orbit_vel_yaw * dt;
            float next_p = app->sim.orbit_pitch + app->sim.orbit_vel_pitch * dt;
            if (next_p < -1.15f || next_p > 1.15f) {
                app->sim.orbit_pitch     = sb_clampf(next_p, -1.15f, 1.15f);
                app->sim.orbit_vel_pitch = 0.0f;
            } else {
                app->sim.orbit_pitch = next_p;
            }
            float damp = expf(-dt * 4.8f);
            app->sim.orbit_vel_yaw   *= damp;
            app->sim.orbit_vel_pitch *= damp;
        } else {
            app->sim.orbit_vel_yaw   = 0.0f;
            app->sim.orbit_vel_pitch = 0.0f;
        }
    }

    sb_sync_shader_and_ui(ctx, app);
}

static void sb_on_root_layout(ig_ctx_t *ctx, ig_node_t node, ig_rect_t rect, void *ud) {
    (void)node;
    sb_app_t *app = (sb_app_t *)ud;
    if (!app) return;
    app->sim.vp_x = rect.x;
    app->sim.vp_y = rect.y;
    app->sim.vp_w = rect.w;
    app->sim.vp_h = rect.h;
    sb_apply_drawer_sizing(ctx, app);
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_on_pointer_move(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev) return;
    if (!app->sim.dragging && app->sim.vp_w > 1.0f && app->sim.vp_h > 1.0f) {
        float lx = (ev->x - app->sim.vp_x) / app->sim.vp_w;
        float ly = (ev->y - app->sim.vp_y) / app->sim.vp_h;
        app->sim.ptr_x = sb_clampf(lx * 2.0f - 1.0f, -1.0f, 1.0f);
        app->sim.ptr_y = sb_clampf(ly * 2.0f - 1.0f, -1.0f, 1.0f);
    }
}

static void sb_on_pointer_leave(ig_ev_t *ev, void *ud) {
    (void)ev;
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || app->sim.dragging) return;
    app->sim.ptr_x = 0.0f;
    app->sim.ptr_y = 0.0f;
}

static void sb_on_canvas_pointer_down(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev || ev->button != IG_MOUSE_LEFT) return;
    if (!ig_node_eq(ev->target, app->canvas_node)) return;

    app->sim.dragging        = true;
    app->sim.resetting_orbit = false;
    app->sim.orbit_vel_yaw   = 0.0f;
    app->sim.orbit_vel_pitch = 0.0f;
    app->sim.drag_last_x     = ev->x;
    app->sim.drag_last_y     = ev->y;
    app->sim.drag_last_ms    = ev->time_ms;

    ig_pointer_capture(ev->ctx, app->canvas_node);
    sb_set_canvas_cursor(ev->ctx, app, IG_CURSOR_GRABBING);
}

static void sb_on_canvas_pointer_move(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev || !app->sim.dragging) return;

    float dx = ev->x - app->sim.drag_last_x;
    float dy = ev->y - app->sim.drag_last_y;
    app->sim.drag_last_x = ev->x;
    app->sim.drag_last_y = ev->y;

    float min_dim = (app->sim.vp_w < app->sim.vp_h) ? app->sim.vp_w : app->sim.vp_h;
    if (min_dim < 320.0f) min_dim = 320.0f;
    float sens   = 3.85f / min_dim;
    float dyaw   = -dx * sens;
    float dpitch =  dy * sens * 0.85f;

    app->sim.orbit_yaw  += dyaw;
    app->sim.orbit_pitch = sb_clampf(app->sim.orbit_pitch + dpitch, -1.15f, 1.15f);

    float dt_ms = (ev->time_ms > app->sim.drag_last_ms) ? (float)(ev->time_ms - app->sim.drag_last_ms) : 16.0f;
    if (dt_ms < 4.0f)  dt_ms = 4.0f;
    if (dt_ms > 60.0f) dt_ms = 60.0f;
    float dt_s = dt_ms * 0.001f;
    app->sim.drag_last_ms = ev->time_ms;

    float inst_vy = sb_clampf(dyaw / dt_s, -12.0f, 12.0f);
    float inst_vp = sb_clampf(dpitch / dt_s, -8.0f, 8.0f);
    app->sim.orbit_vel_yaw   = app->sim.orbit_vel_yaw   * 0.45f + inst_vy * 0.55f;
    app->sim.orbit_vel_pitch = app->sim.orbit_vel_pitch * 0.45f + inst_vp * 0.55f;

    sb_sync_shader_and_ui(ev->ctx, app);
}

static void sb_on_canvas_pointer_up(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev || !app->sim.dragging || ev->button != IG_MOUSE_LEFT) return;

    app->sim.dragging = false;
    if (ev->time_ms > app->sim.drag_last_ms + 80u) {
        app->sim.orbit_vel_yaw   = 0.0f;
        app->sim.orbit_vel_pitch = 0.0f;
    }
    ig_pointer_release(ev->ctx);
    sb_set_canvas_cursor(ev->ctx, app, IG_CURSOR_GRAB);
    sb_sync_shader_and_ui(ev->ctx, app);
}

static void sb_on_canvas_dblclick(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev || !ig_node_eq(ev->target, app->canvas_node)) return;
    sb_reset_camera(ev->ctx, app, true);
}

static void sb_on_canvas_wheel_step(ig_ctx_t *ctx, int dir, uint32_t mods, void *ud) {
    (void)mods;
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app || dir == 0) return;
    /* dir > 0 scrolls up (zoom closer); dir < 0 scrolls down (pull back) */
    app->sim.target_zoom = sb_clampf(app->sim.target_zoom - (float)dir * 0.32f, -1.45f, 1.65f);
    if (!ig_sig_is_alive(ctx, app->animate_sig.sig) || !ig_get(ctx, app->animate_sig)) {
        app->sim.zoom_offset = app->sim.target_zoom;
    }
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_replay_intro(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    if (ig_theme_reduced_motion(ctx)) {
        app->sim.sim_time = SB_SETTLED_TIME_SEC;
    } else {
        app->sim.sim_time = 0.0;
        ig_set(ctx, app->animate_sig, true);
        /* Release focus from header button before top chrome fades to 0 opacity */
        ig_focus_set(ctx, IG_NODE_NULL);
    }
    sb_reset_camera(ctx, app, false);
}

static void sb_jump_settled(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    app->sim.sim_time = SB_SETTLED_TIME_SEC;
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_toggle_animate(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_sig_is_alive(ctx, app->animate_sig.sig)) return;
    bool next = !ig_get(ctx, app->animate_sig);
    ig_set(ctx, app->animate_sig, next);
    sb_notify(ctx, app, next ? "3D shader resumed" : "3D shader paused (0% idle GPU)", IG_TONE_ACCENT);
}

static void sb_apply_drawer_sizing(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_node_is_alive(ctx, app->shader_panel)) return;
    const ig_layout_in_t *cur = ig_node_get_layout(ctx, app->shader_panel);
    if (!cur) return;
    const ig_tokens_t *tok = ig_ctx_tokens(ctx);
    bool wide = ig_sig_is_alive(ctx, app->shader_wide_sig.sig) && ig_get(ctx, app->shader_wide_sig);
    bool compact_vp = (app->sim.vp_w < ig_rem_px(tok, 54.0f));

    ig_layout_in_t li = *cur;
    if (compact_vp) {
        li.width = pct(96.0f);
        li.min_w = ig_auto();
        li.max_w = pct(100.0f);
    } else if (wide) {
        li.width = pct(82.0f);
        li.min_w = rem(36.0f);
        li.max_w = rem(80.0f);
    } else {
        li.width = pct(54.0f);
        li.min_w = rem(32.0f);
        li.max_w = rem(58.0f);
    }
    ig_node_set_layout(ctx, app->shader_panel, &li);
}

static void sb_open_shader_drawer(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_sig_is_alive(ctx, app->shader_open_sig.sig)) return;
    ig_set(ctx, app->shader_open_sig, true);
    sb_apply_drawer_sizing(ctx, app);
    sb_update_hero_x_target(ctx, app);
}

static void sb_close_shader_drawer(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_sig_is_alive(ctx, app->shader_open_sig.sig)) return;
    if (!ig_get(ctx, app->shader_open_sig)) return;
    if (app->shader_trapped) {
        if (ig_node_eq(ig_focus_trap_current(ctx), app->shader_panel)) {
            ig_focus_trap_pop(ctx);
        }
        app->shader_trapped = false;
    }
    ig_set(ctx, app->shader_open_sig, false);
    app->shader_panel     = IG_NODE_NULL;
    app->shader_close_btn = IG_NODE_NULL;
    sb_update_hero_x_target(ctx, app);
    if (ig_node_is_alive(ctx, app->shader_btn)) {
        ig_focus_set(ctx, app->shader_btn);
    }
}

static void sb_toggle_shader_drawer(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_sig_is_alive(ctx, app->shader_open_sig.sig)) return;
    if (!ig_get(ctx, app->shader_open_sig)) {
        sb_open_shader_drawer(ctx, app);
    } else {
        sb_close_shader_drawer(ctx, app);
    }
}

/* Scope-owned LIFO Escape handler (unwinds Live Shader Studio cleanly without custom keydown wiring) */
static bool sb_on_escape_drawer(ig_ctx_t *ctx, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app || !ig_sig_is_alive(ctx, app->shader_open_sig.sig)) return false;
    if (!ig_get(ctx, app->shader_open_sig)) return false;
    sb_close_shader_drawer(ctx, app);
    return true;
}

static void sb_on_replay_click(ig_ev_t *ev, void *ud)        { sb_replay_intro(ev->ctx, (sb_app_t *)ud); }
static void sb_on_anim_toggle_click(ig_ev_t *ev, void *ud)   { sb_toggle_animate(ev->ctx, (sb_app_t *)ud); }
static void sb_on_theme_toggle_click(ig_ev_t *ev, void *ud)  { (void)ud; ig_theme_toggle(ev->ctx); }
static void sb_on_shader_toggle_click(ig_ev_t *ev, void *ud) { sb_toggle_shader_drawer(ev->ctx, (sb_app_t *)ud); }
static void sb_on_shader_close_click(ig_ev_t *ev, void *ud)  { sb_close_shader_drawer(ev->ctx, (sb_app_t *)ud); }

static void sb_on_shader_wide_click(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app || !ig_sig_is_alive(ev->ctx, app->shader_wide_sig.sig)) return;
    ig_set(ev->ctx, app->shader_wide_sig, !ig_get(ev->ctx, app->shader_wide_sig));
    sb_apply_drawer_sizing(ev->ctx, app);
    sb_update_hero_x_target(ev->ctx, app);
}

static void sb_exec_cmd(ig_ctx_t *ctx, uint32_t cmd_id, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app) return;
    switch (cmd_id) {
        case SB_CMD_REPLAY:        sb_replay_intro(ctx, app); break;
        case SB_CMD_SETTLE:        sb_jump_settled(ctx, app); break;
        case SB_CMD_TOGGLE_ANIM:   sb_toggle_animate(ctx, app); break;
        case SB_CMD_RESET_CAMERA:  sb_reset_camera(ctx, app, true); break;
        case SB_CMD_TOGGLE_SHADER: sb_toggle_shader_drawer(ctx, app); break;
        case SB_CMD_TOGGLE_THEME:  ig_theme_toggle(ctx); break;
        case SB_CMD_OPEN_IGNI:     (void)ig_open_url(ctx, "https://igni.stonebreak.dev/"); break;
        case SB_CMD_OPEN_GITHUB:   (void)ig_open_url(ctx, "https://github.com/stonebreak-labs"); break;
        case SB_CMD_COPY_EMAIL: {
            static const char k_email[] = "hello@stonebreak.dev";
            ig_clipboard_set(ctx, k_email, sizeof(k_email) - 1u);
            sb_notify(ctx, app, "Copied hello@stonebreak.dev to clipboard", IG_TONE_SUCCESS);
            break;
        }
        default: break;
    }
}

typedef struct {
    ig_ctx_t *ctx;
    sb_app_t *app;
} sb_cleanup_t;

static void sb_cleanup_app(void *ud) {
    sb_cleanup_t *c = (sb_cleanup_t *)ud;
    if (!c || !c->ctx) return;
    if (c->app && c->app->shader_trapped) {
        if (ig_node_eq(ig_focus_trap_current(c->ctx), c->app->shader_panel)) {
            ig_focus_trap_pop(c->ctx);
        }
        c->app->shader_trapped = false;
    }
    if (c->app && !ig_doc_is_null(c->app->shader_doc) && ig_doc_is_alive(c->ctx, c->app->shader_doc)) {
        ig_doc_destroy(c->ctx, c->app->shader_doc);
        c->app->shader_doc = IG_DOC_NULL;
    }
    ig_shader_set_dynamic_scale(c->ctx, false, 60.0f, 0.50f);
}

#include "stonebreak_views.h"

/* ==================== Route Dispatch & Single-Source Keymap ==================== */

static void sb_apply_route(ig_ctx_t *ctx, sb_app_t *app, const char *hash) {
    if (!ctx || !app || !hash) return;
    if (strstr(hash, "settled") != NULL) {
        sb_jump_settled(ctx, app);
    } else if (strstr(hash, "prelude") != NULL) {
        app->sim.sim_time = 0.25;
        sb_sync_shader_and_ui(ctx, app);
    } else if (strstr(hash, "impact") != NULL) {
        app->sim.sim_time = 1.45;
        sb_sync_shader_and_ui(ctx, app);
    } else if (strstr(hash, "reveal") != NULL) {
        app->sim.sim_time = 3.25;
        sb_sync_shader_and_ui(ctx, app);
    } else if (strstr(hash, "replay") != NULL) {
        sb_replay_intro(ctx, app);
    }
    if (strstr(hash, "shader") != NULL) {
        sb_open_shader_drawer(ctx, app);
    }
}

static void sb_setup_keymap(ig_ctx_t *ctx, sb_app_t *app) {
    ig_keymap_t *km = ig_keymap_create(ctx, app->win);
    if (!km) return;
    app->keymap = km;

    static const struct {
        uint32_t    id;
        const char *cat;
        const char *label;
        const char *chord;
        ig_icon_t   icon;
    } k_cmds[] = {
        { SB_CMD_REPLAY,        "Scene", "Replay 3D Shatter Intro",          "R", IG_ICON_PLAY },
        { SB_CMD_TOGGLE_ANIM,   "Scene", "Pause / Resume 3D Shader",         "P", IG_ICON_PAUSE },
        { SB_CMD_RESET_CAMERA,  "Scene", "Reset 3D Camera & Zoom",           "0", IG_ICON_EYE },
        { SB_CMD_SETTLE,        "Scene", "Jump to Settled Hero",             "F", IG_ICON_SPARKLES },
        { SB_CMD_TOGGLE_SHADER, "Scene", "Toggle Live Shader Studio",        "E", IG_ICON_CODE },
        { SB_CMD_TOGGLE_THEME,  "View",  "Toggle Obsidian / Alabaster Theme","T", IG_ICON_SUN_MOON },
        { SB_CMD_OPEN_IGNI,     "Links", "Open Igni (igni.stonebreak.dev)",  NULL, IG_ICON_ARROW_RIGHT },
        { SB_CMD_OPEN_GITHUB,   "Links", "Open Stonebreak Labs on GitHub",   NULL, IG_ICON_EXTERNAL_LINK },
        { SB_CMD_COPY_EMAIL,    "Links", "Copy hello@stonebreak.dev",        NULL, IG_ICON_COPY },
    };

    for (size_t i = 0; i < sizeof(k_cmds) / sizeof(k_cmds[0]); i++) {
        ig_cmd_spec_t sp = {
            .id       = k_cmds[i].id,
            .category = k_cmds[i].cat,
            .label    = k_cmds[i].label,
            .chord    = k_cmds[i].chord,
            .icon     = k_cmds[i].icon,
            .on_exec  = sb_exec_cmd,
            .ud       = app,
        };
        (void)ig_keymap_add(km, &sp);
    }
    ig_keymap_sync_palette(km);
}

/* ==================== App Root Mount ==================== */

static void sb_app_mount_into(ig_ctx_t *ctx, ig_win_t win, ig_node_t root, sb_app_t *app) {
    if (!ctx || !app) return;
    app->win = win;

    bool reduced      = ig_theme_reduced_motion(ctx);
    bool software_gpu = (ig_ctx_gpu_tier(ctx) == IG_GPU_TIER_SOFTWARE);
    app->sim.vp_x            = 0.0f;
    app->sim.vp_y            = 0.0f;
    app->sim.vp_w            = 1280.0f;
    app->sim.vp_h            = 720.0f;
    app->sim.dragging        = false;
    app->sim.resetting_orbit = false;
    app->sim.zoom_offset     = 0.0f;
    app->sim.target_zoom     = 0.0f;
    app->sim.hero_x_sh       = 0.0f;
    app->sim.target_hero_x   = 0.0f;
    app->sim.sim_time        = (reduced || software_gpu || app->start_settled) ? SB_SETTLED_TIME_SEC : 0.0;

    float init_params[IG_SHADER_MAX_PARAMS];
    sb_sim_pack_params(ctx, &app->sim, init_params);

    app->hero_shader      = sb_hero_shader_register(ctx);
    app->shader_doc       = IG_DOC_NULL;
    app->topbar_node      = IG_NODE_NULL;
    app->built_btn        = IG_NODE_NULL;
    app->shader_panel     = IG_NODE_NULL;
    app->shader_close_btn = IG_NODE_NULL;
    app->animate_sig      = ig_tsig_bool(ctx, !(reduced || software_gpu));
    /* Keep 1.0x native whenever >= 30 FPS; kick in DRS below 30 FPS down to 0.35x */
    ig_shader_set_dynamic_scale(ctx, true, 34.0f, 0.35f);
    app->top_opacity_sig  = ig_tsig_f32(ctx, app->sim.top_opacity);
    app->hero_opacity_sig = ig_tsig_f32(ctx, app->sim.hero_opacity);
    app->shader_open_sig  = ig_tsig_bool(ctx, false);
    app->shader_wide_sig  = ig_tsig_bool(ctx, false);

    ig_sig_t topbar_bg_sig = ig_memo_rgba(ctx, sb_topbar_bg_memo, NULL);
    ig_sig_t dock_bg_sig   = ig_memo_rgba(ctx, sb_dock_frost_bg_memo, NULL);
    ig_sig_t quote_bg_sig  = ig_memo_rgba(ctx, sb_quote_bg_memo, NULL);

    sb_cleanup_t *cl = (sb_cleanup_t *)ig_scope_alloc(ctx, sizeof(sb_cleanup_t));
    if (cl) {
        cl->ctx = ctx;
        cl->app = app;
        ig_on_cleanup(ctx, sb_cleanup_app, cl);
    }

    /* Single-source Keymap -> Hotkeys, Tooltips, Right-Click Canvas Menu & Ctrl+K Palette */
    sb_setup_keymap(ctx, app);
    ig_on_escape(ctx, win, sb_on_escape_drawer, app);
    (void)ig_win_find(ctx, win);
    (void)ig_win_inspector(ctx, win);
    ig_tooltip_mgr_t *tips = ig_win_tooltips(ctx, win);

    static const uint32_t k_canvas_menu_ids[] = {
        SB_CMD_REPLAY, SB_CMD_TOGGLE_ANIM, SB_CMD_RESET_CAMERA, 0u,
        SB_CMD_TOGGLE_SHADER, SB_CMD_TOGGLE_THEME, 0u,
        SB_CMD_COPY_EMAIL
    };
    ig_menu_item_t canvas_menu[10];
    uint32_t canvas_menu_n = ig_keymap_build_menu(
        app->keymap, k_canvas_menu_ids,
        (uint32_t)(sizeof(k_canvas_menu_ids) / sizeof(k_canvas_menu_ids[0])),
        canvas_menu, 10u);

    MOUNT(ctx, root) {
        BOX(.dir = IG_DIR_COL, .fill = true,
            .align_x = IG_STRETCH, .align_y = IG_SPACE_BETWEEN,
            .scroll_y = true, .auto_gutter = true, .portal_root = true,
            .bg_tok = IG_TOK_NONE,
            .role = IG_A11Y_ROLE_NONE, .a11y_label = "Stonebreak Labs") {
            app->root_box = ig_builder_parent(ctx);
            ig_node_on_layout(ctx, app->root_box, sb_on_root_layout, app);
            ig_node_on(ctx, app->root_box, IG_EV_POINTER_MOVE, true, sb_on_pointer_move, app);
            ig_node_on(ctx, app->root_box, IG_EV_POINTER_LEAVE, true, sb_on_pointer_leave, app);

            /* 1. Full-Viewport Real-Time 3D SDF Raymarcher Stage (360-deg orbit + smooth scroll zoom + context menu) */
            BOX(.pos = IG_POS_ABSOLUTE,
                .inset = { .top = px(0.0f), .right = px(0.0f), .bottom = px(0.0f), .left = px(0.0f) },
                .w = pct(100.0f), .h = pct(100.0f), .z_index = 0,
                .bg_tok = IG_TOK_NONE,
                .role = IG_A11Y_ROLE_GROUP, .a11y_label = "3D Monolith Stage",
                .on_wheel_step = sb_on_canvas_wheel_step, .ud = app,
                .menu_items = canvas_menu, .menu_count = canvas_menu_n) {
                app->canvas_node = SHADER_CANVAS(
                    .shader              = app->hero_shader,
                    .position            = IG_POS_ABSOLUTE,
                    .inset_left          = px(0.0f),
                    .inset_top           = px(0.0f),
                    .w                   = pct(100.0f),
                    .h                   = pct(100.0f),
                    .z_index             = 0,
                    .cursor              = IG_CURSOR_GRAB,
                    .animate_sig         = app->animate_sig.sig,
                    .on_frame            = sb_on_frame,
                    .on_frame_ud         = app,
                    .initial_params      = init_params,
                    .initial_param_count = IG_SHADER_MAX_PARAMS,
                    .decorative          = false,
                    .a11y_label          = "Interactive 3D Stonebreak monolith — drag to orbit, scroll to zoom, double-click to reset");
                ig_node_on(ctx, app->canvas_node, IG_EV_POINTER_DOWN, false, sb_on_canvas_pointer_down, app);
                ig_node_on(ctx, app->canvas_node, IG_EV_POINTER_MOVE, false, sb_on_canvas_pointer_move, app);
                ig_node_on(ctx, app->canvas_node, IG_EV_POINTER_UP,   false, sb_on_canvas_pointer_up,   app);
                ig_node_on(ctx, app->canvas_node, IG_EV_DBLCLICK,     false, sb_on_canvas_dblclick,     app);
            }

            /* 2. Floating Top Bar */
            sb_mount_topbar(ctx, app, topbar_bg_sig, tips);

            /* Flexible spacer so the full-bleed 3D monument owns the center of the viewport */
            BOX(.w = pct(100.0f), .min_h = rem(8.0f),
                .bg_tok = IG_TOK_NONE, .pointer_events = IG_PE_NONE) {}

            /* 3. Bottom Frosted Obsidian Hero Dock */
            sb_mount_hero_dock(ctx, app, dock_bg_sig, quote_bg_sig);

            /* 4. Portal-Root-Contained Frosted Glass Right Side Drawer (Live Shader Studio) */
            {
                ig_node_t drawer_host = SHOW(app->shader_open_sig.sig, sb_mount_shader_drawer, NULL, app);
                if (!ig_node_is_null(drawer_host)) {
                    ig_layout_in_t dli = ig_layout_in_default();
                    dli.pos         = IG_POS_ABSOLUTE;
                    dli.inset_x     = px(0.0f);
                    dli.inset_y     = px(0.0f);
                    dli.width       = pct(100.0f);
                    dli.height      = pct(100.0f);
                    dli.dir         = IG_DIR_ROW;
                    dli.justify     = IG_END;
                    dli.align_items = IG_STRETCH;
                    dli.pad         = pad_rem(0.75f);
                    ig_node_set_layout(ctx, drawer_host, &dli);
                    ig_node_set_z_index(ctx, drawer_host, 600);
                    ig_node_set_pointer_events(ctx, drawer_host, IG_PE_NONE);
                }
            }
        }
    }
}

#endif /* STONEBREAK_SCENE_H */
