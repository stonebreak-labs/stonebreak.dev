#ifndef STONEBREAK_SCENE_H
#define STONEBREAK_SCENE_H

#include <igniteui/igniteui.h>
#include "stonebreak_shader.h"
#include "stonebreak_compiler.h"
#include <string.h>

typedef struct {
    iui_win_t      win;
    iui_node_t     root_box;
    iui_node_t     canvas_node;
    iui_node_t     shader_btn;
    iui_node_t     shader_panel;
    iui_shader_t   hero_shader;
    iui_doc_t      shader_doc;
    iui_sig_bool_t animate_sig;
    iui_sig_f32_t  top_opacity_sig;
    iui_sig_f32_t  hero_opacity_sig;
    iui_sig_bool_t shader_open_sig;
    iui_sig_bool_t shader_wide_sig;
    iui_sig_str_t  shader_wide_lbl_sig;
    iui_sig_str_t  shader_badge_sig;
    iui_sig_i32_t  shader_tone_sig;
    iui_sig_str_t  shader_diag_sig;
#ifdef __wasm__
    iui_sig_i32_t  shader_lang_sig; /* 0 = GLSL ES 3.00, 1 = WGSL */
#endif
    sb_sim_t       sim;
    bool           start_settled;
} sb_app_t;

/* Official Stonebreak Labs multi-layer 4x MSAA vector crest (32x32 viewBox) */
static void sb_crest_add_layer(iui_ctx_t *ctx, iui_node_t host,
                               const iui_path_t *p, iui_rgba_t fill) {
    iui_node_t v = iui_node_create(ctx, IUI_NODE_VECTOR);
    if (iui_node_is_null(v)) return;
    iui_node_append(ctx, host, v);
    iui_layout_in_t li = iui_layout_in_default();
    li.pos     = IUI_POS_ABSOLUTE;
    li.inset_x = iui_px(0.0f);
    li.inset_y = iui_px(0.0f);
    li.width   = iui_pct(100.0f);
    li.height  = iui_pct(100.0f);
    iui_node_set_layout(ctx, v, &li);
    iui_node_set_pointer_events(ctx, v, IUI_PE_NONE);
    iui_node_set_vector(ctx, v, p->cmds, p->count, fill,
                        iui_rgba(0.0f, 0.0f, 0.0f, 0.0f), 0.0f); /* iui-lint-ok: official Stonebreak Labs brand crest */
    iui_node_set_vector_viewbox(ctx, v, 32.0f, 32.0f);
}

static iui_node_t sb_build_brand_crest(iui_ctx_t *ctx, float size_rem) {
    iui_node_t host = iui_build_box(ctx, &(iui_box_t){
        .layout = { .w = iui_rem(size_rem), .h = iui_rem(size_rem), .no_shrink = true },
    });
    if (iui_node_is_null(host)) return host;
    iui_node_set_pointer_events(ctx, host, IUI_PE_NONE);

    iui_path_t p;
    iui_path_init(&p, iui_alloc_default());

    /* Basalt halves */
    iui_path_move_to(&p, 5.6f, 15.6f); iui_path_line_to(&p, 9.8f, 11.8f);
    iui_path_line_to(&p, 12.8f, 17.2f); iui_path_line_to(&p, 13.6f, 24.4f);
    iui_path_line_to(&p, 8.2f, 23.6f); iui_path_line_to(&p, 5.2f, 19.2f);
    iui_path_close(&p);
    iui_path_move_to(&p, 26.4f, 15.6f); iui_path_line_to(&p, 22.2f, 11.8f);
    iui_path_line_to(&p, 19.2f, 17.2f); iui_path_line_to(&p, 18.4f, 24.4f);
    iui_path_line_to(&p, 23.8f, 23.6f); iui_path_line_to(&p, 26.8f, 19.2f);
    iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#2a3038", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    /* Lit upper basalt facets */
    p.count = 0u;
    iui_path_move_to(&p, 5.6f, 15.6f); iui_path_line_to(&p, 9.8f, 11.8f);
    iui_path_line_to(&p, 11.4f, 15.4f); iui_path_line_to(&p, 8.5f, 17.2f);
    iui_path_line_to(&p, 6.7f, 16.5f); iui_path_close(&p);
    iui_path_move_to(&p, 26.4f, 15.6f); iui_path_line_to(&p, 22.2f, 11.8f);
    iui_path_line_to(&p, 20.6f, 15.4f); iui_path_line_to(&p, 23.5f, 17.2f);
    iui_path_line_to(&p, 25.3f, 16.5f); iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#485360", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    /* Molten lava crescent */
    p.count = 0u;
    iui_path_move_to(&p, 4.0f, 18.0f);
    iui_path_quad_to(&p, 9.0f, 29.2f, 16.0f, 29.4f);
    iui_path_quad_to(&p, 23.0f, 29.2f, 28.0f, 18.0f);
    iui_path_quad_to(&p, 23.2f, 24.8f, 18.4f, 25.2f);
    iui_path_line_to(&p, 16.0f, 22.0f);
    iui_path_line_to(&p, 13.6f, 25.2f);
    iui_path_quad_to(&p, 8.8f, 24.8f, 4.0f, 18.0f);
    iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#ff6d00", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    /* Molten core flare */
    p.count = 0u;
    iui_path_move_to(&p, 11.0f, 25.8f); iui_path_line_to(&p, 14.0f, 26.8f);
    iui_path_line_to(&p, 16.0f, 23.5f); iui_path_line_to(&p, 18.0f, 26.8f);
    iui_path_line_to(&p, 21.0f, 25.8f); iui_path_line_to(&p, 16.0f, 28.6f);
    iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#ffb22e", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    /* Left magma blade */
    p.count = 0u;
    iui_path_move_to(&p, 11.9f, 3.4f); iui_path_line_to(&p, 15.2f, 6.6f);
    iui_path_line_to(&p, 15.2f, 13.0f); iui_path_line_to(&p, 13.4f, 15.4f);
    iui_path_line_to(&p, 15.4f, 18.0f); iui_path_line_to(&p, 15.4f, 25.6f);
    iui_path_line_to(&p, 13.8f, 18.6f); iui_path_line_to(&p, 11.2f, 15.4f);
    iui_path_line_to(&p, 13.4f, 12.2f); iui_path_line_to(&p, 13.6f, 7.4f);
    iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#ff8c1a", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    /* Right upper ice blade */
    p.count = 0u;
    iui_path_move_to(&p, 20.1f, 3.4f); iui_path_line_to(&p, 18.4f, 7.4f);
    iui_path_line_to(&p, 18.6f, 12.4f); iui_path_line_to(&p, 16.0f, 16.4f);
    iui_path_line_to(&p, 14.7f, 15.2f); iui_path_line_to(&p, 16.8f, 12.2f);
    iui_path_line_to(&p, 16.8f, 6.6f); iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#00d4ff", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    /* Right lower ice shard */
    p.count = 0u;
    iui_path_move_to(&p, 19.4f, 13.6f); iui_path_line_to(&p, 20.8f, 15.3f);
    iui_path_line_to(&p, 18.2f, 18.6f); iui_path_line_to(&p, 16.6f, 25.6f);
    iui_path_line_to(&p, 16.6f, 17.8f); iui_path_close(&p);
    sb_crest_add_layer(ctx, host, &p, iui_rgba_hex("#00a3d9", 1.0f)); /* iui-lint-ok: official Stonebreak Labs brand crest */

    iui_path_free(&p);
    return host;
}

static void sb_sync_shader_and_ui(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !iui_node_is_alive(ctx, app->canvas_node)) return;
    float params[IUI_SHADER_MAX_PARAMS];
    sb_sim_pack_params(ctx, &app->sim, params);
    iui_shader_canvas_set_params(ctx, app->canvas_node, params, IUI_SHADER_MAX_PARAMS);
    /* Paint-only opacity updates (layout_passes_delta == 0!) */
    if (iui_sig_is_alive(ctx, app->top_opacity_sig.sig)) {
        iui_set(ctx, app->top_opacity_sig, app->sim.top_opacity);
    }
    if (iui_sig_is_alive(ctx, app->hero_opacity_sig.sig)) {
        iui_set(ctx, app->hero_opacity_sig, app->sim.hero_opacity);
    }
}

static void sb_set_canvas_cursor(iui_ctx_t *ctx, sb_app_t *app, iui_cursor_t cursor) {
    if (!ctx || !app || !iui_node_is_alive(ctx, app->canvas_node)) return;
    const iui_style_t *cur = iui_node_get_style(ctx, app->canvas_node);
    if (!cur || cur->cursor == cursor) return;
    iui_style_t st = *cur;
    st.cursor = cursor;
    iui_node_set_style(ctx, app->canvas_node, &st);
}

static void sb_reset_orbit(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    app->sim.orbit_vel_yaw   = 0.0f;
    app->sim.orbit_vel_pitch = 0.0f;
    app->sim.orbit_yaw       = sb_wrap_angle_pi(app->sim.orbit_yaw);
    if (iui_sig_is_alive(ctx, app->animate_sig.sig) && iui_get(ctx, app->animate_sig)) {
        app->sim.resetting_orbit = true;
    } else {
        app->sim.orbit_yaw       = 0.0f;
        app->sim.orbit_pitch     = 0.0f;
        app->sim.resetting_orbit = false;
    }
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_apply_drawer_sizing(iui_ctx_t *ctx, sb_app_t *app);

static void sb_update_hero_x_target(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    bool open = iui_sig_is_alive(ctx, app->shader_open_sig.sig) && iui_get(ctx, app->shader_open_sig);
    bool wide = iui_sig_is_alive(ctx, app->shader_wide_sig.sig) && iui_get(ctx, app->shader_wide_sig);
    app->sim.target_hero_x = !open ? 0.0f : (wide ? -0.34f : -0.24f);
    if (!iui_sig_is_alive(ctx, app->animate_sig.sig) || !iui_get(ctx, app->animate_sig)) {
        app->sim.hero_x_sh = app->sim.target_hero_x;
    }
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_on_frame(iui_ctx_t *ctx, double now_ms, double dt_sec, void *ud) {
    (void)now_ms;
    sb_app_t *app = (sb_app_t *)ud;
    if (!app) return;
    float dt = (float)dt_sec;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.05f) dt = 0.05f;

    app->sim.sim_time += (double)dt;

    /* Smooth natural damping for passive hover parallax (never snaps harshly) */
    float k_ptr = 1.0f - expf(-dt * 4.2f);
    app->sim.smooth_px += (app->sim.ptr_x - app->sim.smooth_px) * k_ptr;
    app->sim.smooth_py += (app->sim.ptr_y - app->sim.smooth_py) * k_ptr;

    /* Smooth horizontal monolith glide when Live Shader drawer opens/toggles Wide */
    float k_x = 1.0f - expf(-dt * 8.5f);
    app->sim.hero_x_sh += (app->sim.target_hero_x - app->sim.hero_x_sh) * k_x;
    if (fabsf(app->sim.target_hero_x - app->sim.hero_x_sh) < 0.0005f) {
        app->sim.hero_x_sh = app->sim.target_hero_x;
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

static void sb_on_root_layout(iui_ctx_t *ctx, iui_node_t node, iui_rect_t rect, void *ud) {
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

static void sb_on_pointer_move(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev) return;
    if (!app->sim.dragging && app->sim.vp_w > 1.0f && app->sim.vp_h > 1.0f) {
        float lx = (ev->x - app->sim.vp_x) / app->sim.vp_w;
        float ly = (ev->y - app->sim.vp_y) / app->sim.vp_h;
        app->sim.ptr_x = sb_clampf(lx * 2.0f - 1.0f, -1.0f, 1.0f);
        app->sim.ptr_y = sb_clampf(ly * 2.0f - 1.0f, -1.0f, 1.0f);
    }
}

static void sb_on_pointer_leave(iui_ev_t *ev, void *ud) {
    (void)ev;
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || app->sim.dragging) return;
    app->sim.ptr_x = 0.0f;
    app->sim.ptr_y = 0.0f;
}

static void sb_on_canvas_pointer_down(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev) return;
    if (ev->button != IUI_MOUSE_LEFT) return;
    if (!iui_node_eq(ev->target, app->canvas_node)) return;

    app->sim.dragging        = true;
    app->sim.resetting_orbit = false;
    app->sim.orbit_vel_yaw   = 0.0f;
    app->sim.orbit_vel_pitch = 0.0f;
    app->sim.drag_last_x     = ev->x;
    app->sim.drag_last_y     = ev->y;
    app->sim.drag_last_ms    = ev->time_ms;

    iui_pointer_capture(ev->ctx, app->canvas_node);
    sb_set_canvas_cursor(ev->ctx, app, IUI_CURSOR_GRABBING);
}

static void sb_on_canvas_pointer_move(iui_ev_t *ev, void *ud) {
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

    app->sim.orbit_yaw   += dyaw;
    app->sim.orbit_pitch  = sb_clampf(app->sim.orbit_pitch + dpitch, -1.15f, 1.15f);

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

static void sb_on_canvas_pointer_up(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev || !app->sim.dragging) return;
    if (ev->button != IUI_MOUSE_LEFT) return;

    app->sim.dragging = false;
    if (ev->time_ms > app->sim.drag_last_ms + 80u) {
        app->sim.orbit_vel_yaw   = 0.0f;
        app->sim.orbit_vel_pitch = 0.0f;
    }
    iui_pointer_release(ev->ctx);
    sb_set_canvas_cursor(ev->ctx, app, IUI_CURSOR_GRAB);
    sb_sync_shader_and_ui(ev->ctx, app);
}

static void sb_on_canvas_dblclick(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev) return;
    if (!iui_node_eq(ev->target, app->canvas_node)) return;
    sb_reset_orbit(ev->ctx, app);
}

static void sb_replay_intro(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    if (iui_theme_reduced_motion(ctx)) {
        app->sim.sim_time = SB_SETTLED_TIME_SEC;
    } else {
        app->sim.sim_time = 0.0;
        iui_set(ctx, app->animate_sig, true);
    }
    sb_reset_orbit(ctx, app);
}

static void sb_jump_settled(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    app->sim.sim_time = SB_SETTLED_TIME_SEC;
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_on_replay_click(iui_ev_t *ev, void *ud) {
    sb_replay_intro(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_open_ignite(iui_ev_t *ev, void *ud) {
    (void)ud;
    (void)iui_open_url(ev->ctx, "https://ignite-ui.dev");
}

static void sb_on_open_github(iui_ev_t *ev, void *ud) {
    (void)ud;
    (void)iui_open_url(ev->ctx, "https://github.com/stonebreak-labs");
}

static void sb_on_open_email(iui_ev_t *ev, void *ud) {
    (void)ud;
    (void)iui_open_url(ev->ctx, "mailto:hello@stonebreak.dev");
}

static const char *sb_default_shader_src(iui_ctx_t *ctx, const sb_app_t *app) {
#ifdef __wasm__
    int32_t lang = (app && iui_sig_is_alive(ctx, app->shader_lang_sig.sig))
                 ? iui_get(ctx, app->shader_lang_sig) : 0;
    return (lang == 1) ? k_stonebreak_hero_wgsl : k_stonebreak_hero_webgl2;
#else
    (void)ctx;
    (void)app;
    return k_stonebreak_hero_glsl450;
#endif
}

static void sb_set_shader_status(iui_ctx_t *ctx, sb_app_t *app,
                                 const char *badge, iui_tone_t tone,
                                 const char *diag) {
    if (!ctx || !app) return;
    IUI_BATCH(ctx) {
        if (iui_sig_is_alive(ctx, app->shader_badge_sig.sig)) {
            iui_set(ctx, app->shader_badge_sig, badge ? badge : "Ready");
        }
        if (iui_sig_is_alive(ctx, app->shader_tone_sig.sig)) {
            iui_set(ctx, app->shader_tone_sig, (int32_t)tone);
        }
        if (iui_sig_is_alive(ctx, app->shader_diag_sig.sig)) {
            iui_set(ctx, app->shader_diag_sig, diag ? diag : "");
        }
    }
}

static void sb_ensure_shader_doc(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    if (iui_doc_is_alive(ctx, app->shader_doc)) return;
    app->shader_doc = iui_doc_create(ctx, sb_default_shader_src(ctx, app));
}

static void sb_compile_shader(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    sb_ensure_shader_doc(ctx, app);
    if (!iui_doc_is_alive(ctx, app->shader_doc)) return;

    iui_str_buf_t src;
    iui_str_buf_init(&src, iui_alloc_default());
    if (!iui_doc_get_text(ctx, app->shader_doc, &src)) {
        iui_str_buf_free(&src);
        sb_set_shader_status(ctx, app, "Error", IUI_TONE_DANGER,
                             "Failed to read shader source from editor");
        return;
    }

#ifndef __wasm__
    sb_compile_res_t res;
    if (!sb_compile_glsl450_native(iui_str_buf_cstr(&src), src.len, &res)) {
        /* Previous working Vulkan pipeline remains untouched on error! */
        sb_set_shader_status(ctx, app, "Compile Error", IUI_TONE_DANGER, res.diag);
        iui_str_buf_free(&src);
        return;
    }

    iui_shader_t updated = sb_hero_shader_apply_spirv(ctx, res.spirv_words, res.spirv_word_count);
    free(res.spirv_words);
    iui_str_buf_free(&src);

    if (iui_shader_is_null(updated)) {
        sb_set_shader_status(ctx, app, "Error", IUI_TONE_DANGER,
                             "Failed to register compiled SPIR-V shader");
        return;
    }
    app->hero_shader = updated;
    if (iui_node_is_alive(ctx, app->canvas_node)) {
        iui_shader_canvas_set_shader(ctx, app->canvas_node, updated);
        iui_node_mark_dirty(ctx, app->canvas_node, IUI_DIRTY_PAINT);
    }
    sb_set_shader_status(ctx, app, "Compiled", IUI_TONE_SUCCESS, res.diag);
#else
    const char *text = iui_str_buf_cstr(&src);
    const char *p = text;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    bool is_glsl = (strncmp(p, "#version", 8u) == 0);
    iui_shader_t updated = is_glsl
        ? sb_hero_shader_apply_web(ctx, k_stonebreak_hero_wgsl, text)
        : sb_hero_shader_apply_web(ctx, text, k_stonebreak_hero_webgl2);
    iui_str_buf_free(&src);

    if (iui_shader_is_null(updated)) {
        sb_set_shader_status(ctx, app, "Error", IUI_TONE_DANGER,
                             "Failed to update browser shader pipeline");
        return;
    }
    app->hero_shader = updated;
    if (iui_node_is_alive(ctx, app->canvas_node)) {
        iui_shader_canvas_set_shader(ctx, app->canvas_node, updated);
        iui_node_mark_dirty(ctx, app->canvas_node, IUI_DIRTY_PAINT);
    }
    sb_set_shader_status(ctx, app, "Compiled", IUI_TONE_SUCCESS,
                         is_glsl ? "Hot-swapped GLSL ES 3.00 fragment shader"
                                 : "Hot-swapped WGSL fragment shader");
#endif
}

static void sb_reset_shader(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    sb_ensure_shader_doc(ctx, app);
    const char *orig = sb_default_shader_src(ctx, app);
    if (iui_doc_is_alive(ctx, app->shader_doc) && orig) {
        (void)iui_doc_set_text(ctx, app->shader_doc, orig, strlen(orig));
    }
    app->hero_shader = sb_hero_shader_register(ctx);
    if (iui_node_is_alive(ctx, app->canvas_node)) {
        iui_shader_canvas_set_shader(ctx, app->canvas_node, app->hero_shader);
        iui_node_mark_dirty(ctx, app->canvas_node, IUI_DIRTY_PAINT);
    }
    sb_set_shader_status(ctx, app, "Ready", IUI_TONE_SUCCESS,
                         "Restored original Stonebreak SDF shader");
}

static void sb_apply_drawer_sizing(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !iui_node_is_alive(ctx, app->shader_panel)) return;
    const iui_layout_in_t *cur = iui_node_get_layout(ctx, app->shader_panel);
    if (!cur) return;
    const iui_tokens_t *tok = iui_ctx_tokens(ctx);
    bool wide = iui_sig_is_alive(ctx, app->shader_wide_sig.sig) && iui_get(ctx, app->shader_wide_sig);
    bool compact_vp = (app->sim.vp_w < iui_rem_px(tok, 54.0f));

    iui_layout_in_t li = *cur;
    if (compact_vp) {
        li.width = iui_pct(96.0f);
        li.min_w = iui_auto();
        li.max_w = iui_pct(100.0f);
    } else if (wide) {
        li.width = iui_pct(82.0f);
        li.min_w = iui_rem(36.0f);
        li.max_w = iui_rem(80.0f);
    } else {
        li.width = iui_pct(54.0f);
        li.min_w = iui_rem(32.0f);
        li.max_w = iui_rem(58.0f);
    }
    iui_node_set_layout(ctx, app->shader_panel, &li);
}

static void sb_close_shader_drawer(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !iui_sig_is_alive(ctx, app->shader_open_sig.sig)) return;
    if (!iui_get(ctx, app->shader_open_sig)) return;
    app->shader_panel = IUI_NODE_NULL;
    iui_set(ctx, app->shader_open_sig, false);
    sb_update_hero_x_target(ctx, app);
    if (iui_node_is_alive(ctx, app->shader_btn)) {
        iui_focus_set(ctx, app->shader_btn);
    }
}

static void sb_toggle_shader_drawer(iui_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !iui_sig_is_alive(ctx, app->shader_open_sig.sig)) return;
    bool open = !iui_get(ctx, app->shader_open_sig);
    if (open) {
        sb_ensure_shader_doc(ctx, app);
        iui_set(ctx, app->shader_open_sig, true);
        sb_update_hero_x_target(ctx, app);
    } else {
        sb_close_shader_drawer(ctx, app);
    }
}

static void sb_on_shader_wide_click(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app || !iui_sig_is_alive(ev->ctx, app->shader_wide_sig.sig)) return;
    bool wide = !iui_get(ev->ctx, app->shader_wide_sig);
    IUI_BATCH(ev->ctx) {
        iui_set(ev->ctx, app->shader_wide_sig, wide);
        if (iui_sig_is_alive(ev->ctx, app->shader_wide_lbl_sig.sig)) {
            iui_set(ev->ctx, app->shader_wide_lbl_sig, wide ? "Split" : "Wide");
        }
    }
    sb_apply_drawer_sizing(ev->ctx, app);
    sb_update_hero_x_target(ev->ctx, app);
}

static void sb_on_shader_toggle_click(iui_ev_t *ev, void *ud) {
    sb_toggle_shader_drawer(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_shader_close_click(iui_ev_t *ev, void *ud) {
    sb_close_shader_drawer(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_shader_compile_click(iui_ev_t *ev, void *ud) {
    sb_compile_shader(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_shader_reset_click(iui_ev_t *ev, void *ud) {
    sb_reset_shader(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_drawer_keydown(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app) return;
    if (ev->key == IUI_KEY_ENTER && (ev->mods & IUI_MOD_CTRL) != 0u) {
        ev->stop_propagation = true;
        ev->prevent_default  = true;
        sb_compile_shader(ev->ctx, app);
    } else if (ev->key == IUI_KEY_ESCAPE) {
        if (iui_sig_is_alive(ev->ctx, app->shader_open_sig.sig) && iui_get(ev->ctx, app->shader_open_sig)) {
            ev->stop_propagation = true;
            ev->prevent_default  = true;
            sb_close_shader_drawer(ev->ctx, app);
        }
    }
}

static void sb_on_root_keydown(iui_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app) return;
    if (ev->key == IUI_KEY_ESCAPE && !ev->prevent_default) {
        if (iui_sig_is_alive(ev->ctx, app->shader_open_sig.sig) && iui_get(ev->ctx, app->shader_open_sig)) {
            ev->stop_propagation = true;
            sb_close_shader_drawer(ev->ctx, app);
        }
    }
}

#ifdef __wasm__
static void sb_on_wasm_lang_change(iui_ctx_t *ctx, int32_t idx, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app) return;
    sb_ensure_shader_doc(ctx, app);
    const char *src = (idx == 1) ? k_stonebreak_hero_wgsl : k_stonebreak_hero_webgl2;
    if (iui_doc_is_alive(ctx, app->shader_doc)) {
        (void)iui_doc_set_text(ctx, app->shader_doc, src, strlen(src));
    }
    sb_set_shader_status(ctx, app, "Ready", IUI_TONE_SUCCESS,
                         (idx == 1) ? "Editing WGSL fragment shader (WebGPU)"
                                    : "Editing GLSL ES 3.00 fragment shader (WebGL2)");
}
#endif

typedef struct {
    iui_ctx_t *ctx;
    sb_app_t  *app;
} sb_doc_cleanup_t;

static void sb_cleanup_shader_doc(void *ud) {
    sb_doc_cleanup_t *c = (sb_doc_cleanup_t *)ud;
    if (!c || !c->ctx || !c->app) return;
    iui_shader_set_dynamic_scale(c->ctx, false, 60.0f, 0.50f);
    if (iui_doc_is_alive(c->ctx, c->app->shader_doc)) {
        iui_doc_destroy(c->ctx, c->app->shader_doc);
    }
    c->app->shader_doc = IUI_DOC_NULL;
}

static void sb_mount_shader_drawer(iui_ctx_t *ctx, iui_node_t parent, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app) return;
    sb_ensure_shader_doc(ctx, app);
    iui_tooltip_mgr_t *tips = iui_win_tooltips(ctx, app->win);
    iui_rgba_t frost_bg = iui_rgba_a(iui_ctx_tokens(ctx)->surface_popover, 0.80f); /* iui-lint-ok: translucent frosted glass derived from surface_popover token */

    IUI_MOUNT(ctx, parent) {
        IUI_BOX(&(iui_box_t){
            .layout = { .dir = IUI_DIR_COL, .gap = iui_rem(0.55f),
                        .w = iui_pct(54.0f), .min_w = iui_rem(32.0f), .max_w = iui_rem(58.0f),
                        .h = iui_pct(100.0f), .pad = iui_pad_rem(0.85f),
                        .clip_overflow = true },
            .style  = { .bg_tok = IUI_TOK_NONE,
                        .bg_color = frost_bg,
                        .radius_rem = 0.75f,
                        .elev = IUI_ELEV_3,
                        .inner_rim = 0.145f,
                        .backdrop_blur = 36.0f,
                        .glass_crystal = false,
                        .z_index = 600 },
            .role   = IUI_A11Y_ROLE_DIALOG,
            .a11y_label = "Live Shader Editor",
        }) {
            iui_node_t panel = iui_builder_parent(ctx);
            app->shader_panel = panel;
            sb_apply_drawer_sizing(ctx, app);
            iui_node_on(ctx, panel, IUI_EV_KEY_DOWN, true, sb_on_drawer_keydown, app);

            /* Compact Header Row */
            IUI_ROW(&(iui_row_t){ .align_x = IUI_SPACE_BETWEEN, .align_y = IUI_CENTER,
                                  .wrap = true, .gap = iui_rem(0.45f), .w = iui_pct(100.0f) }) {
                IUI_ROW(&(iui_row_t){ .gap = iui_rem(0.45f), .wrap = true, .align_y = IUI_CENTER }) {
                    IUI_TEXT("Live Shader", &(iui_text_t){
                        .role = IUI_TYPE_H3, .fg_tok = IUI_TOK_FG_PRIMARY,
                    });
#ifdef __wasm__
                    static const char *const k_web_langs[2] = { "GLSL ES 3.00", "WGSL" };
                    IUI_SEGMENTED(&(iui_segmented_t){
                        .labels     = k_web_langs,
                        .count      = 2u,
                        .active     = app->shader_lang_sig.sig,
                        .a11y_label = "Shader language",
                        .on_change  = sb_on_wasm_lang_change,
                        .ud         = app,
                    });
#else
                    IUI_BADGE(&(iui_badge_t){
                        .text = "GLSL 450 · Vulkan",
                        .tone = IUI_TONE_ACCENT,
                    });
#endif
                }

                IUI_ROW(&(iui_row_t){ .gap = iui_rem(0.35f), .wrap = true, .align_y = IUI_CENTER }) {
                    iui_node_t compile_btn = IUI_BUTTON(&(iui_btn_t){
                        .label      = "Compile",
                        .a11y_label = "Compile and hot-swap live shader",
                        .icon       = IUI_ICON_PLAY,
                        .variant    = IUI_BTN_SOLID,
                        .on_click   = sb_on_shader_compile_click,
                        .ud         = app,
                    });
                    iui_tooltip_attach(tips, compile_btn, "Compile & hot-swap live shader (Ctrl+Enter)");

                    iui_node_t reset_btn = IUI_BUTTON(&(iui_btn_t){
                        .label      = "Reset",
                        .a11y_label = "Reset shader to original source",
                        .variant    = IUI_BTN_SURFACE,
                        .on_click   = sb_on_shader_reset_click,
                        .ud         = app,
                    });
                    iui_tooltip_attach(tips, reset_btn, "Restore embedded original shader & recompile");

                    iui_node_t wide_btn = IUI_BUTTON(&(iui_btn_t){
                        .label      = "Wide",
                        .label_sig  = app->shader_wide_lbl_sig.sig,
                        .a11y_label = "Toggle wide or split shader editor layout",
                        .icon       = IUI_ICON_WINDOW,
                        .variant    = IUI_BTN_SURFACE,
                        .on_click   = sb_on_shader_wide_click,
                        .ud         = app,
                        .show_from_bp = IUI_FROM_BP(IUI_BP_LG),
                    });
                    iui_tooltip_attach(tips, wide_btn, "Switch between side-by-side Split and Wide code view");

                    iui_node_t close_btn = IUI_ICON_BUTTON(&(iui_icon_btn_t){
                        .icon       = IUI_ICON_CLOSE,
                        .a11y_label = "Close live shader editor",
                        .variant    = IUI_BTN_GHOST,
                        .on_click   = sb_on_shader_close_click,
                        .ud         = app,
                    });
                    iui_tooltip_attach(tips, close_btn, "Close shader editor (Esc)");
                }
            }

            /* Reactive Status & Compiler Diagnostic Banner */
            IUI_BOX(&(iui_box_t){
                .layout = { .dir = IUI_DIR_ROW, .align_y = IUI_CENTER, .wrap = true,
                            .gap = iui_rem(0.5f), .w = iui_pct(100.0f),
                            .pad = iui_pad_xy_rem(0.65f, 0.45f), .no_shrink = true },
                .style  = { .bg_tok = IUI_TOK_SURFACE_CARD, .radius_rem = 0.45f,
                            .inner_rim = 0.25f },
            }) {
                IUI_BADGE(&(iui_badge_t){
                    .text_sig = app->shader_badge_sig.sig,
                    .tone_sig = app->shader_tone_sig.sig,
                });
                iui_node_t diag_txt = IUI_TEXT("Press Compile or Ctrl+Enter to hot-swap", &(iui_text_t){
                    .role       = IUI_TYPE_SMALL,
                    .fg_tok     = IUI_TOK_FG_SECONDARY,
                    .wrap       = true,
                    .selectable = true,
                });
                (void)iui_bind_text(ctx, diag_txt, app->shader_diag_sig.sig);
            }

            /* Live Editable Code Editor (IUI_TYPE_CODE_SM, line numbers, H/V scroll) */
            IUI_BOX(&(iui_box_t){
                .layout = { .dir = IUI_DIR_COL, .w = iui_pct(100.0f),
                            .fill = true, .min_h = iui_rem(8.0f),
                            .clip_overflow = true },
                .style  = { .bg_tok = IUI_TOK_SURFACE_BASE, .radius_rem = 0.5f },
            }) {
                iui_node_t ed = IUI_CODE_EDITOR(&(iui_editor_t){
                    .doc          = app->shader_doc,
                    .lang         = IUI_LANG_C11,
                    .line_numbers = true,
                    .compact      = true,
                    .flush        = true,
                    .fill         = true,
                    .a11y_label   = "Live fragment shader source code",
                });
                if (!iui_node_is_null(ed)) {
                    iui_focus_set(ctx, ed);
                }
            }
        }
    }
}

static void sb_on_palette_cmd(iui_ctx_t *ctx, uint32_t cmd_id, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (cmd_id == 1u) {
        sb_replay_intro(ctx, app);
    } else if (cmd_id == 2u) {
        sb_jump_settled(ctx, app);
    } else if (cmd_id == 3u) {
        (void)iui_open_url(ctx, "https://ignite-ui.dev");
    } else if (cmd_id == 4u) {
        (void)iui_open_url(ctx, "https://github.com/stonebreak-labs");
    } else if (cmd_id == 5u) {
        sb_toggle_shader_drawer(ctx, app);
    }
}

static void sb_apply_route(iui_ctx_t *ctx, sb_app_t *app, const char *hash) {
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
}

static void sb_app_mount_into(iui_ctx_t *ctx, iui_win_t win, iui_node_t root, sb_app_t *app) {
    if (!ctx || !app) return;
    app->win = win;

    /* Lock flagship dark obsidian theme unless user switches */
    iui_theme_set_dark(ctx, true);

    bool reduced      = iui_theme_reduced_motion(ctx);
    bool software_gpu = (iui_ctx_gpu_tier(ctx) == IUI_GPU_TIER_SOFTWARE);
    app->sim.vp_x            = 0.0f;
    app->sim.vp_y            = 0.0f;
    app->sim.vp_w            = 1280.0f;
    app->sim.vp_h            = 720.0f;
    app->sim.dragging        = false;
    app->sim.resetting_orbit = false;
    app->sim.hero_x_sh       = 0.0f;
    app->sim.target_hero_x   = 0.0f;
    app->sim.sim_time        = (reduced || software_gpu || app->start_settled) ? SB_SETTLED_TIME_SEC : 0.0;

    float init_params[IUI_SHADER_MAX_PARAMS];
    sb_sim_pack_params(ctx, &app->sim, init_params);

    app->hero_shader         = sb_hero_shader_register(ctx);
    app->shader_doc          = IUI_DOC_NULL;
    app->shader_panel        = IUI_NODE_NULL;
    app->animate_sig         = iui_tsig_bool(ctx, !(reduced || software_gpu));
    /* Keep 1.0x native whenever >= 30 FPS; kick in DRS below 30 FPS down to 0.35x */
    iui_shader_set_dynamic_scale(ctx, true, 34.0f, 0.35f);
    app->top_opacity_sig     = iui_tsig_f32(ctx, app->sim.top_opacity);
    app->hero_opacity_sig    = iui_tsig_f32(ctx, app->sim.hero_opacity);
    app->shader_open_sig     = iui_tsig_bool(ctx, false);
    app->shader_wide_sig     = iui_tsig_bool(ctx, false);
    app->shader_wide_lbl_sig = iui_tsig_str(ctx, "Wide");
    app->shader_badge_sig    = iui_tsig_str(ctx, "Ready");
    app->shader_tone_sig     = iui_tsig_i32(ctx, (int32_t)IUI_TONE_SUCCESS);
    app->shader_diag_sig     = iui_tsig_str(ctx, "Edit GLSL and press Compile or Ctrl+Enter to hot-swap live");
#ifdef __wasm__
    app->shader_lang_sig  = iui_tsig_i32(ctx, 0);
#endif

    sb_doc_cleanup_t *dc = (sb_doc_cleanup_t *)iui_scope_alloc(ctx, sizeof(sb_doc_cleanup_t));
    if (dc) {
        dc->ctx = ctx;
        dc->app = app;
        iui_on_cleanup(ctx, sb_cleanup_shader_doc, dc);
    }

    /* Built-in lazy Command Palette (Ctrl+K) & Element Inspector (Ctrl+Shift+I) */
    iui_palette_t *pal = iui_win_palette(ctx, win);
    iui_palette_add_cmd(pal, 1u, "Scene", "Replay 3D Shatter Intro", "Replay", sb_on_palette_cmd, app);
    iui_palette_add_cmd(pal, 2u, "Scene", "Jump to Settled Hero",    "Settle", sb_on_palette_cmd, app);
    iui_palette_add_cmd(pal, 5u, "Scene", "Toggle Live Shader Editor", "Shader", sb_on_palette_cmd, app);
    iui_palette_add_cmd(pal, 3u, "Links", "Open Ignite UI (ignite-ui.dev)", "Web", sb_on_palette_cmd, app);
    iui_palette_add_cmd(pal, 4u, "Links", "Open Stonebreak Labs on GitHub", "GitHub", sb_on_palette_cmd, app);
    (void)iui_win_inspector(ctx, win);
    iui_tooltip_mgr_t *tips = iui_win_tooltips(ctx, win);

    IUI_MOUNT(ctx, root) {
        IUI_BOX(&(iui_box_t){
            .layout = { .dir = IUI_DIR_COL, .fill = true,
                        .align_x = IUI_STRETCH, .align_y = IUI_SPACE_BETWEEN,
                        .scroll_y = true, .auto_gutter = true },
            .style  = { .bg_tok = IUI_TOK_NONE },
            .role   = IUI_A11Y_ROLE_REGION, .a11y_label = "Stonebreak Labs",
        }) {
            app->root_box = iui_builder_parent(ctx);
            iui_node_on_layout(ctx, app->root_box, sb_on_root_layout, app);
            iui_node_on(ctx, app->root_box, IUI_EV_POINTER_MOVE, true, sb_on_pointer_move, app);
            iui_node_on(ctx, app->root_box, IUI_EV_POINTER_LEAVE, true, sb_on_pointer_leave, app);
            iui_node_on(ctx, app->root_box, IUI_EV_KEY_DOWN, false, sb_on_root_keydown, app);

            /* 1. Full-Viewport Real-Time 3D SDF Raymarcher Canvas (edge-to-edge behind UI, draggable 360-deg orbit) */
            app->canvas_node = IUI_SHADER_CANVAS(&(iui_shader_canvas_spec_t){
                .shader              = app->hero_shader,
                .position            = IUI_POS_ABSOLUTE,
                .inset_left          = iui_px(0.0f),
                .inset_top           = iui_px(0.0f),
                .w                   = iui_pct(100.0f),
                .h                   = iui_pct(100.0f),
                .z_index             = 0,
                .cursor              = IUI_CURSOR_GRAB,
                .animate_sig         = app->animate_sig.sig,
                .on_frame            = sb_on_frame,
                .on_frame_ud         = app,
                .initial_params      = init_params,
                .initial_param_count = IUI_SHADER_MAX_PARAMS,
                .decorative          = false,
                .a11y_label          = "Interactive 3D Stonebreak monolith — drag to orbit, double-click to reset",
            });
            iui_node_on(ctx, app->canvas_node, IUI_EV_POINTER_DOWN, false, sb_on_canvas_pointer_down, app);
            iui_node_on(ctx, app->canvas_node, IUI_EV_POINTER_MOVE, false, sb_on_canvas_pointer_move, app);
            iui_node_on(ctx, app->canvas_node, IUI_EV_POINTER_UP,   false, sb_on_canvas_pointer_up,   app);
            iui_node_on(ctx, app->canvas_node, IUI_EV_DBLCLICK,     false, sb_on_canvas_dblclick,     app);

            /* 2. Floating Top Bar (animates in cleanly as the monolith settles) */
            IUI_BOX(&(iui_box_t){
                .layout = { .dir = IUI_DIR_ROW, .align_x = IUI_SPACE_BETWEEN, .align_y = IUI_CENTER,
                            .wrap = true, .gap = iui_rem(0.65f),
                            .pad = iui_pad_xy_rem(1.35f, 0.95f),
                            .w = iui_pct(100.0f), .no_shrink = true },
                .style  = { .bg_tok = IUI_TOK_NONE, .z_index = 10,
                            .opacity_sig = app->top_opacity_sig.sig },
                .role   = IUI_A11Y_ROLE_TOOLBAR, .a11y_label = "Stonebreak Labs Header",
            }) {
                iui_node_set_pointer_events(ctx, iui_builder_parent(ctx), IUI_PE_NONE);
                IUI_ROW(&(iui_row_t){ .gap = iui_rem(0.55f), .align_y = IUI_CENTER }) {
                    (void)sb_build_brand_crest(ctx, 1.55f);
                    IUI_TEXT("Stonebreak Labs", &(iui_text_t){
                        .role = IUI_TYPE_H3, .fg_tok = IUI_TOK_FG_PRIMARY,
                    });
                }

                IUI_ROW(&(iui_row_t){ .gap = iui_rem(0.45f), .wrap = true, .align_y = IUI_CENTER }) {
                    iui_node_set_pointer_events(ctx, iui_builder_parent(ctx), IUI_PE_NONE);
                    iui_node_t built_btn = IUI_BUTTON(&(iui_btn_t){
                        .label      = "Built with Ignite UI",
                        .a11y_label = "Built with Ignite UI — visit ignite-ui.dev",
                        .icon       = IUI_ICON_ZAP,
                        .variant    = IUI_BTN_TINTED,
                        .tone       = IUI_TONE_ACCENT,
                        .on_click   = sb_on_open_ignite,
                        .ud         = app,
                    });
                    if (!iui_node_is_null(built_btn)) {
                        const iui_style_t *bst = iui_node_get_style(ctx, built_btn);
                        if (bst) {
                            const iui_tokens_t *btok = iui_ctx_tokens(ctx);
                            iui_style_t pill = *bst;
                            pill.radius       = iui_radii_all(999.0f);
                            pill.bg_tok       = IUI_TOK_NONE;
                            pill.bg_kind      = IUI_BG_SOLID;
                            pill.bg_color     = iui_rgba_a(btok->accent, 0.14f); /* iui-lint-ok: translucent cyan pill tint derived from accent token */
                            pill.border_w     = 1.0f;
                            pill.border_tok   = IUI_TOK_NONE;
                            pill.border_color = iui_rgba_a(btok->accent, 0.64f); /* iui-lint-ok: WCAG 1.4.11 >= 3:1 cyan pill border derived from accent token */
                            pill.inner_rim    = 0.18f;
                            iui_node_set_style(ctx, built_btn, &pill);
                        }
                    }
                    iui_tooltip_attach(tips, built_btn,
                                       "Rendered in pure ISO C11 + WebAssembly via Ignite UI");

                    iui_node_t replay_btn = IUI_BUTTON(&(iui_btn_t){
                        .label      = "Replay",
                        .a11y_label = "Replay 3D shatter entrance",
                        .icon       = IUI_ICON_PLAY,
                        .variant    = IUI_BTN_GHOST,
                        .on_click   = sb_on_replay_click,
                        .ud         = app,
                    });
                    iui_tooltip_attach(tips, replay_btn, "Replay the 4-second 3D arrival sequence");

                    iui_node_t shader_btn = IUI_ICON_BUTTON(&(iui_icon_btn_t){
                        .icon       = IUI_ICON_SETTINGS,
                        .a11y_label = "Open live 3D shader viewer and compiler",
                        .variant    = IUI_BTN_GHOST,
                        .on_click   = sb_on_shader_toggle_click,
                        .ud         = app,
                    });
                    app->shader_btn = shader_btn;
                    iui_tooltip_attach(tips, shader_btn,
                                       "Live Shader Studio — View & compile the 3D shader");
                }
            }

            /* Flexible spacer so the full-bleed 3D monument owns the center of the viewport */
            IUI_BOX(&(iui_box_t){
                .layout = { .w = iui_pct(100.0f), .min_h = iui_rem(8.0f) },
                .style  = { .bg_tok = IUI_TOK_NONE },
            }) {
                iui_node_set_pointer_events(ctx, iui_builder_parent(ctx), IUI_PE_NONE);
            }

            /* 3. Bottom Frosted Obsidian Hero Dock (lush Kawase diffusion + subtle hairline rim) */
            IUI_BOX(&(iui_box_t){
                .layout = { .dir = IUI_DIR_COL, .align_x = IUI_CENTER,
                            .w = iui_pct(100.0f), .no_shrink = true,
                            .pad = iui_pad_xy_rem(0.75f, 0.72f) },
                .style  = { .bg_tok = IUI_TOK_NONE, .z_index = 10,
                            .opacity_sig = app->hero_opacity_sig.sig },
            }) {
                iui_node_set_pointer_events(ctx, iui_builder_parent(ctx), IUI_PE_NONE);
                iui_rgba_t dock_frost = iui_rgba_a(iui_ctx_tokens(ctx)->surface_card, 0.54f); /* iui-lint-ok: translucent frosted obsidian glass derived from surface_card token */
                IUI_BOX(&(iui_box_t){
                    .layout = { .dir = IUI_DIR_COL, .gap = iui_rem(0.85f),
                                .w = iui_pct(100.0f), .max_w = iui_rem(42.0f),
                                .pad = iui_pad_xy_rem(1.25f, 1.08f) },
                    .style  = { .bg_tok = IUI_TOK_NONE,
                                .bg_color = dock_frost,
                                .radius_rem = 0.75f,
                                .elev = IUI_ELEV_2,
                                .inner_rim = 0.145f,
                                .backdrop_blur = 36.0f,
                                .glass_crystal = false },
                    .role   = IUI_A11Y_ROLE_REGION, .a11y_label = "About Stonebreak Labs",
                }) {
                    IUI_ROW(&(iui_row_t){ .gap = iui_rem(0.50f), .wrap = true, .align_y = IUI_CENTER }) {
                        IUI_TEXT("Stonebreak Labs", &(iui_text_t){
                            .role = IUI_TYPE_H2, .fg_tok = IUI_TOK_FG_PRIMARY, .wrap = true,
                        });
                        IUI_BADGE(&(iui_badge_t){
                            .text = "Systems & Graphics",
                            .tone = IUI_TONE_ACCENT,
                        });
                        IUI_BADGE(&(iui_badge_t){
                            .text = "AI-Native Tooling",
                            .tone = IUI_TONE_WARNING,
                        });
                        IUI_BADGE(&(iui_badge_t){
                            .text = "Build-Time Verification",
                            .tone = IUI_TONE_SUCCESS,
                        });
                    }

                    /* Editorial tagline callout with molten-amber left accent bar */
                    {
                        iui_rgba_t quote_bg = iui_rgba_a(iui_ctx_tokens(ctx)->surface_elevated, 0.55f); /* iui-lint-ok: subtle translucent quote callout derived from surface_elevated token */
                        IUI_BOX(&(iui_box_t){
                            .layout = { .dir = IUI_DIR_ROW, .align_y = IUI_STRETCH,
                                        .gap = iui_rem(0.70f), .w = iui_pct(100.0f),
                                        .pad = iui_pad_xy_rem(0.85f, 0.62f) },
                            .style  = { .bg_tok = IUI_TOK_NONE, .bg_color = quote_bg,
                                        .radius_rem = 0.45f },
                        }) {
                            IUI_BOX(&(iui_box_t){
                                .layout = { .w = iui_px(3.0f), .no_shrink = true },
                                .style  = { .bg_tok = IUI_TOK_WARNING_FG, .radius_rem = 0.2f },
                            }) {}
                            IUI_BOX(&(iui_box_t){
                                .layout = { .dir = IUI_DIR_COL, .fill = true },
                                .style  = { .bg_tok = IUI_TOK_NONE },
                            }) {
                                IUI_TEXT("Hardware gets better every year, so why does software keep getting more bloated?",
                                         &(iui_text_t){
                                             .role       = IUI_TYPE_H3,
                                             .fg_tok     = IUI_TOK_FG_PRIMARY,
                                             .wrap       = true,
                                             .selectable = true,
                                         });
                            }
                        }
                    }

                    IUI_TEXT("An independent lab exploring handmade, AI-native systems software \xe2\x80\x94 collapsing the stack back to the machine with fast builds and strict build-time guarantees across performance, layout, accessibility, and correctness.",
                             &(iui_text_t){
                                 .role       = IUI_TYPE_BODY,
                                 .fg_tok     = IUI_TOK_FG_SECONDARY,
                                 .wrap       = true,
                                 .selectable = true,
                             });

                    IUI_BOX(&(iui_box_t){
                        .layout = { .dir = IUI_DIR_ROW, .gap = iui_rem(0.55f),
                                    .wrap = true, .align_y = IUI_CENTER,
                                    .w = iui_pct(100.0f),
                                    .pad = { .top = iui_rem(0.18f) } },
                        .style  = { .bg_tok = IUI_TOK_NONE },
                    }) {
                        IUI_BUTTON(&(iui_btn_t){
                            .label    = "Explore Ignite UI",
                            .icon     = IUI_ICON_ARROW_RIGHT,
                            .variant  = IUI_BTN_SOLID,
                            .on_click = sb_on_open_ignite,
                            .ud       = app,
                        });
                        IUI_BUTTON(&(iui_btn_t){
                            .label    = "GitHub",
                            .icon     = IUI_ICON_EXTERNAL_LINK,
                            .variant  = IUI_BTN_SURFACE,
                            .on_click = sb_on_open_github,
                            .ud       = app,
                        });
                        IUI_BUTTON(&(iui_btn_t){
                            .label    = "hello@stonebreak.dev",
                            .icon     = IUI_ICON_MESSAGE,
                            .variant  = IUI_BTN_GHOST,
                            .tone     = IUI_TONE_ACCENT,
                            .on_click = sb_on_open_email,
                            .ud       = app,
                        });
                    }

                    /* Whisper-clean quiet copyright & license caption */
                    IUI_BOX(&(iui_box_t){
                        .layout = { .dir = IUI_DIR_COL, .gap = iui_rem(0.42f),
                                    .w = iui_pct(100.0f),
                                    .pad = { .top = iui_rem(0.10f) } },
                        .style  = { .bg_tok = IUI_TOK_NONE },
                    }) {
                        IUI_BOX(&(iui_box_t){
                            .layout = { .w = iui_pct(100.0f), .h = iui_px(1.0f) },
                            .style  = { .bg_tok = IUI_TOK_BORDER_SUBTLE, .opacity = 0.55f },
                        }) {}
                        IUI_TEXT("\xC2\xA9 2026 Stonebreak Labs  \xC2\xB7  MIT License", &(iui_text_t){
                            .role = IUI_TYPE_SMALL, .fg_tok = IUI_TOK_FG_TERTIARY,
                            .wrap = true,
                        });
                    }
                }
            }

            /* 4. Portal-Root-Contained Frosted Glass Right Side Drawer (Live Shader Viewer & Compiler) */
            {
                iui_node_t drawer_host = IUI_SHOW(app->shader_open_sig.sig, sb_mount_shader_drawer, NULL, app);
                if (!iui_node_is_null(drawer_host)) {
                    iui_layout_in_t dli = iui_layout_in_default();
                    dli.pos         = IUI_POS_ABSOLUTE;
                    dli.inset_x     = iui_px(0.0f);
                    dli.inset_y     = iui_px(0.0f);
                    dli.width       = iui_pct(100.0f);
                    dli.height      = iui_pct(100.0f);
                    dli.dir         = IUI_DIR_ROW;
                    dli.justify     = IUI_END;
                    dli.align_items = IUI_STRETCH;
                    dli.pad         = iui_pad_rem(0.75f);
                    iui_node_set_layout(ctx, drawer_host, &dli);
                    iui_node_set_z_index(ctx, drawer_host, 600);
                    iui_node_set_pointer_events(ctx, drawer_host, IUI_PE_NONE);
                }
            }
        }
    }
}

#endif /* STONEBREAK_SCENE_H */
