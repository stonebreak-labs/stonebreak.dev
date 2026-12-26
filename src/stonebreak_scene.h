#ifndef STONEBREAK_SCENE_H
#define STONEBREAK_SCENE_H

#include <igni/short.h>
#include "stonebreak_shader.h"
#include <string.h>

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
    ig_sig_bool_t animate_sig;
    ig_sig_f32_t  top_opacity_sig;
    ig_sig_f32_t  hero_opacity_sig;
    ig_sig_bool_t shader_open_sig;
    ig_sig_bool_t shader_wide_sig;
    ig_sig_str_t  shader_wide_lbl_sig;
    sb_sim_t      sim;
    bool          shader_trapped;
    bool          start_settled;
} sb_app_t;

/* Official Stonebreak Labs multi-layer 4x MSAA vector crest (32x32 viewBox) */
static void sb_crest_add_layer(ig_ctx_t *ctx, ig_node_t host,
                               const ig_path_t *p, ig_rgba_t fill) {
    ig_node_t v = ig_node_create(ctx, IG_NODE_VECTOR);
    if (ig_node_is_null(v)) return;
    ig_node_append(ctx, host, v);
    ig_layout_in_t li = ig_layout_in_default();
    li.pos     = IG_POS_ABSOLUTE;
    li.inset_x = px(0.0f);
    li.inset_y = px(0.0f);
    li.width   = pct(100.0f);
    li.height  = pct(100.0f);
    ig_node_set_layout(ctx, v, &li);
    ig_node_set_pointer_events(ctx, v, IG_PE_NONE);
    ig_node_set_vector(ctx, v, p->cmds, p->count, fill,
                       ig_rgba(0.0f, 0.0f, 0.0f, 0.0f), 0.0f); /* ig-lint-ok: official Stonebreak Labs brand crest */
    ig_node_set_vector_viewbox(ctx, v, 32.0f, 32.0f);
}

static void sb_build_brand_crest(ig_ctx_t *ctx, ig_node_t parent, float size_rem) {
    MOUNT(ctx, parent) {
        BOX(.layout = { .w = rem(size_rem), .h = rem(size_rem), .no_shrink = true }) {
            ig_node_t host = ig_builder_parent(ctx);
            ig_node_set_pointer_events(ctx, host, IG_PE_NONE);

            ig_path_t p;
            ig_path_init(&p, ig_alloc_default());

            /* Basalt halves */
            ig_path_move_to(&p, 5.6f, 15.6f); ig_path_line_to(&p, 9.8f, 11.8f);
            ig_path_line_to(&p, 12.8f, 17.2f); ig_path_line_to(&p, 13.6f, 24.4f);
            ig_path_line_to(&p, 8.2f, 23.6f); ig_path_line_to(&p, 5.2f, 19.2f);
            ig_path_close(&p);
            ig_path_move_to(&p, 26.4f, 15.6f); ig_path_line_to(&p, 22.2f, 11.8f);
            ig_path_line_to(&p, 19.2f, 17.2f); ig_path_line_to(&p, 18.4f, 24.4f);
            ig_path_line_to(&p, 23.8f, 23.6f); ig_path_line_to(&p, 26.8f, 19.2f);
            ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#2a3038", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            /* Lit upper basalt facets */
            p.count = 0u;
            ig_path_move_to(&p, 5.6f, 15.6f); ig_path_line_to(&p, 9.8f, 11.8f);
            ig_path_line_to(&p, 11.4f, 15.4f); ig_path_line_to(&p, 8.5f, 17.2f);
            ig_path_line_to(&p, 6.7f, 16.5f); ig_path_close(&p);
            ig_path_move_to(&p, 26.4f, 15.6f); ig_path_line_to(&p, 22.2f, 11.8f);
            ig_path_line_to(&p, 20.6f, 15.4f); ig_path_line_to(&p, 23.5f, 17.2f);
            ig_path_line_to(&p, 25.3f, 16.5f); ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#485360", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            /* Molten lava crescent */
            p.count = 0u;
            ig_path_move_to(&p, 4.0f, 18.0f);
            ig_path_quad_to(&p, 9.0f, 29.2f, 16.0f, 29.4f);
            ig_path_quad_to(&p, 23.0f, 29.2f, 28.0f, 18.0f);
            ig_path_quad_to(&p, 23.2f, 24.8f, 18.4f, 25.2f);
            ig_path_line_to(&p, 16.0f, 22.0f);
            ig_path_line_to(&p, 13.6f, 25.2f);
            ig_path_quad_to(&p, 8.8f, 24.8f, 4.0f, 18.0f);
            ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#ff6d00", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            /* Molten core flare */
            p.count = 0u;
            ig_path_move_to(&p, 11.0f, 25.8f); ig_path_line_to(&p, 14.0f, 26.8f);
            ig_path_line_to(&p, 16.0f, 23.5f); ig_path_line_to(&p, 18.0f, 26.8f);
            ig_path_line_to(&p, 21.0f, 25.8f); ig_path_line_to(&p, 16.0f, 28.6f);
            ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#ffb22e", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            /* Left magma blade */
            p.count = 0u;
            ig_path_move_to(&p, 11.9f, 3.4f); ig_path_line_to(&p, 15.2f, 6.6f);
            ig_path_line_to(&p, 15.2f, 13.0f); ig_path_line_to(&p, 13.4f, 15.4f);
            ig_path_line_to(&p, 15.4f, 18.0f); ig_path_line_to(&p, 15.4f, 25.6f);
            ig_path_line_to(&p, 13.8f, 18.6f); ig_path_line_to(&p, 11.2f, 15.4f);
            ig_path_line_to(&p, 13.4f, 12.2f); ig_path_line_to(&p, 13.6f, 7.4f);
            ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#ff8c1a", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            /* Right upper ice blade */
            p.count = 0u;
            ig_path_move_to(&p, 20.1f, 3.4f); ig_path_line_to(&p, 18.4f, 7.4f);
            ig_path_line_to(&p, 18.6f, 12.4f); ig_path_line_to(&p, 16.0f, 16.4f);
            ig_path_line_to(&p, 14.7f, 15.2f); ig_path_line_to(&p, 16.8f, 12.2f);
            ig_path_line_to(&p, 16.8f, 6.6f); ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#00d4ff", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            /* Right lower ice shard */
            p.count = 0u;
            ig_path_move_to(&p, 19.4f, 13.6f); ig_path_line_to(&p, 20.8f, 15.3f);
            ig_path_line_to(&p, 18.2f, 18.6f); ig_path_line_to(&p, 16.6f, 25.6f);
            ig_path_line_to(&p, 16.6f, 17.8f); ig_path_close(&p);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#00a3d9", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

            ig_path_free(&p);
        }
    }
}

static void sb_sync_shader_and_ui(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app || !ig_node_is_alive(ctx, app->canvas_node)) return;
    float params[IG_SHADER_MAX_PARAMS];
    sb_sim_pack_params(ctx, &app->sim, params);
    ig_shader_canvas_set_params(ctx, app->canvas_node, params, IG_SHADER_MAX_PARAMS);
    /* Paint-only opacity updates (layout_passes_delta == 0!) */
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

static void sb_reset_orbit(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    app->sim.orbit_vel_yaw   = 0.0f;
    app->sim.orbit_vel_pitch = 0.0f;
    app->sim.orbit_yaw       = sb_wrap_angle_pi(app->sim.orbit_yaw);
    if (ig_sig_is_alive(ctx, app->animate_sig.sig) && ig_get(ctx, app->animate_sig)) {
        app->sim.resetting_orbit = true;
    } else {
        app->sim.orbit_yaw       = 0.0f;
        app->sim.orbit_pitch     = 0.0f;
        app->sim.resetting_orbit = false;
    }
    sb_sync_shader_and_ui(ctx, app);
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
    if (!app || !ev) return;
    if (ev->button != IG_MOUSE_LEFT) return;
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

static void sb_on_canvas_pointer_up(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!app || !ev || !app->sim.dragging) return;
    if (ev->button != IG_MOUSE_LEFT) return;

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
    if (!app || !ev) return;
    if (!ig_node_eq(ev->target, app->canvas_node)) return;
    sb_reset_orbit(ev->ctx, app);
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
    sb_reset_orbit(ctx, app);
}

static void sb_jump_settled(ig_ctx_t *ctx, sb_app_t *app) {
    if (!ctx || !app) return;
    app->sim.sim_time = SB_SETTLED_TIME_SEC;
    sb_sync_shader_and_ui(ctx, app);
}

static void sb_on_replay_click(ig_ev_t *ev, void *ud) {
    sb_replay_intro(ev->ctx, (sb_app_t *)ud);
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

static void sb_on_shader_wide_click(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app || !ig_sig_is_alive(ev->ctx, app->shader_wide_sig.sig)) return;
    bool wide = !ig_get(ev->ctx, app->shader_wide_sig);
    BATCH(ev->ctx) {
        ig_set(ev->ctx, app->shader_wide_sig, wide);
        if (ig_sig_is_alive(ev->ctx, app->shader_wide_lbl_sig.sig)) {
            ig_set(ev->ctx, app->shader_wide_lbl_sig, wide ? "Split" : "Wide");
        }
    }
    sb_apply_drawer_sizing(ev->ctx, app);
    sb_update_hero_x_target(ev->ctx, app);
}

static void sb_on_shader_toggle_click(ig_ev_t *ev, void *ud) {
    sb_toggle_shader_drawer(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_shader_close_click(ig_ev_t *ev, void *ud) {
    sb_close_shader_drawer(ev->ctx, (sb_app_t *)ud);
}

static void sb_on_drawer_keydown(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app) return;
    if (ev->key == IG_KEY_ESCAPE) {
        if (ig_sig_is_alive(ev->ctx, app->shader_open_sig.sig) && ig_get(ev->ctx, app->shader_open_sig)) {
            ev->stop_propagation = true;
            ev->prevent_default  = true;
            sb_close_shader_drawer(ev->ctx, app);
        }
    }
}

static void sb_on_root_keydown(ig_ev_t *ev, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ev || !app) return;
    if (ev->key == IG_KEY_ESCAPE && !ev->prevent_default) {
        if (ig_sig_is_alive(ev->ctx, app->shader_open_sig.sig) && ig_get(ev->ctx, app->shader_open_sig)) {
            ev->stop_propagation = true;
            sb_close_shader_drawer(ev->ctx, app);
        }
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

static ig_rgba_t sb_drawer_frost_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    float alpha = ig_ctx_theme(ctx)->is_dark ? 0.84f : 0.94f;
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_popover, alpha); /* ig-lint-ok: translucent frosted glass derived from surface_popover token */
}

static ig_rgba_t sb_topbar_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    if (ig_ctx_theme(ctx)->is_dark) {
        return ig_rgba(0.0f, 0.0f, 0.0f, 0.0f); /* ig-lint-ok: transparent dark header over obsidian 3D hero */
    }
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_card, 0.90f); /* ig-lint-ok: frosted light alabaster header bar derived from surface_card token */
}

static ig_rgba_t sb_dock_frost_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    float alpha = ig_ctx_theme(ctx)->is_dark ? 0.54f : 0.90f;
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_card, alpha); /* ig-lint-ok: translucent frosted glass derived from surface_card token */
}

static ig_rgba_t sb_quote_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    float alpha = ig_ctx_theme(ctx)->is_dark ? 0.55f : 0.88f;
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_elevated, alpha); /* ig-lint-ok: subtle translucent quote callout derived from surface_elevated token */
}

static void sb_sync_built_btn_theme(ig_ctx_t *ctx, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    if (!app || !ig_node_is_alive(ctx, app->built_btn)) return;
    const ig_style_t *bst = ig_node_get_style(ctx, app->built_btn);
    if (!bst) return;
    const ig_tokens_t *btok = ig_ctx_tokens(ctx);
    bool is_dark = ig_ctx_theme(ctx)->is_dark;
    ig_style_t pill   = *bst;
    pill.radius       = ig_radii_all(999.0f);
    pill.bg_tok       = IG_TOK_NONE;
    pill.bg_kind      = IG_BG_SOLID;
    pill.bg_color     = ig_rgba_a(btok->accent, is_dark ? 0.14f : 0.12f); /* ig-lint-ok: translucent cyan pill tint derived from accent token */
    pill.border_w     = 1.0f;
    pill.border_tok   = IG_TOK_NONE;
    pill.border_color = ig_rgba_a(btok->accent, is_dark ? 0.64f : 0.72f); /* ig-lint-ok: WCAG 1.4.11 >= 3:1 cyan pill border derived from accent token */
    pill.inner_rim    = 0.18f;
    ig_node_set_style(ctx, app->built_btn, &pill);

    if (ig_node_is_alive(ctx, app->topbar_node)) {
        const ig_style_t *tst = ig_node_get_style(ctx, app->topbar_node);
        if (tst) {
            ig_style_t bar = *tst;
            bar.elev = is_dark ? IG_ELEV_0 : IG_ELEV_1;
            ig_node_set_style(ctx, app->topbar_node, &bar);
        }
    }
}

static void sb_shader_header_extra(ig_ctx_t *ctx, ig_node_t actions_row, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app) return;
    ig_tooltip_mgr_t *tips = ig_win_tooltips(ctx, app->win);

    MOUNT(ctx, actions_row) {
        ig_node_t wide_btn = BUTTON(
            .label        = "Wide",
            .label_sig    = app->shader_wide_lbl_sig.sig,
            .a11y_label   = "Toggle wide or split shader editor layout",
            .icon         = IG_ICON_WINDOW,
            .variant      = IG_BTN_SURFACE,
            .on_click     = sb_on_shader_wide_click,
            .ud           = app,
            .show_from_bp = FROM_BP(IG_BP_LG));
        ig_tooltip_attach(tips, wide_btn, "Switch between side-by-side Split and Wide code view");

        ig_node_t close_btn = ICON_BUTTON(
            .icon       = IG_ICON_CLOSE,
            .a11y_label = "Close live shader editor",
            .tooltip    = "Close shader editor (Esc)",
            .variant    = IG_BTN_GHOST,
            .on_click   = sb_on_shader_close_click,
            .ud         = app);
        app->shader_close_btn = close_btn;
    }
}

static void sb_mount_shader_drawer(ig_ctx_t *ctx, ig_node_t parent, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app) return;
    if (ig_doc_is_null(app->shader_doc) || !ig_doc_is_alive(ctx, app->shader_doc)) {
        const ig_shader_desc_t *hero_desc = ig_shader_get_desc(ctx, app->hero_shader);
        const char *hero_src = (hero_desc && hero_desc->glsl450_src && hero_desc->glsl450_src[0])
                               ? hero_desc->glsl450_src
                               : ig_shader_desc_stonebreak_hero(SB_HERO_SHADER_NAME).glsl450_src;
        app->shader_doc = ig_doc_create(ctx, hero_src ? hero_src : "");
    }
    ig_sig_t frost_bg_sig = ig_memo_rgba(ctx, sb_drawer_frost_bg_memo, NULL);

    MOUNT(ctx, parent) {
        BOX(.layout = { .dir = IG_DIR_COL, .gap = rem(0.55f),
                        .w = pct(54.0f), .min_w = rem(32.0f), .max_w = rem(58.0f),
                        .h = pct(100.0f), .pad = pad_rem(0.85f),
                        .clip_overflow = true },
            .style  = { .bg_tok = IG_TOK_NONE, .bg_sig = frost_bg_sig,
                        .radius_rem = 0.75f, .elev = IG_ELEV_3,
                        .inner_rim = 0.145f, .backdrop_blur = 36.0f,
                        .glass_crystal = false, .z_index = 600 },
            .role   = IG_A11Y_ROLE_DIALOG,
            .a11y_label = "Live Shader Editor") {
            ig_node_t panel = ig_builder_parent(ctx);
            app->shader_panel = panel;
            sb_apply_drawer_sizing(ctx, app);
            ig_node_on(ctx, panel, IG_EV_KEY_DOWN, true, sb_on_drawer_keydown, app);

            /* Reusable Single-Source Igni Shader Playground driving the full-bleed 3D monolith */
            (void)SHADER_PLAYGROUND_EDITOR(
                .shader_name               = SB_HERO_SHADER_NAME,
                .doc                       = app->shader_doc,
                .initial_shader            = app->hero_shader,
                .external_canvas           = app->canvas_node,
                .animate_sig               = app->animate_sig.sig,
                .header_extra              = sb_shader_header_extra,
                .header_extra_ud           = app,
                .frameless                 = true,
                .hide_title                = true,
                .persist_shader_on_unmount = true,
                .w                         = pct(100.0f),
                .h                         = ig_grow(1.0f),
                .a11y_label                = "Stonebreak 3D GLSL 450 Shader Playground");
        }
    }

    if (!app->shader_trapped && ig_node_is_alive(ctx, app->shader_panel)) {
        ig_focus_trap_push(ctx, app->shader_panel, app->shader_btn);
        app->shader_trapped = true;
    }
    if (ig_node_is_alive(ctx, app->shader_close_btn)) {
        ig_focus_set(ctx, app->shader_close_btn);
    }
}

static void sb_on_palette_cmd(ig_ctx_t *ctx, uint32_t cmd_id, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (cmd_id == 1u) {
        sb_replay_intro(ctx, app);
    } else if (cmd_id == 2u) {
        sb_jump_settled(ctx, app);
    } else if (cmd_id == 3u) {
        (void)ig_open_url(ctx, "https://igni.stonebreak.dev/");
    } else if (cmd_id == 4u) {
        (void)ig_open_url(ctx, "https://github.com/stonebreak-labs");
    } else if (cmd_id == 5u) {
        sb_toggle_shader_drawer(ctx, app);
    }
}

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

static void sb_mount_topbar(ig_ctx_t *ctx, sb_app_t *app,
                            ig_sig_t topbar_bg_sig, ig_tooltip_mgr_t *tips) {
    ig_node_t parent = ig_builder_parent(ctx);
    MOUNT(ctx, parent) {
        /* Floating Top Bar (animates in cleanly as the monolith settles) */
        BOX(.layout = { .dir = IG_DIR_ROW, .align_x = IG_SPACE_BETWEEN, .align_y = IG_CENTER,
                        .wrap = true, .gap = rem(0.65f),
                        .pad = pad_xy_rem(1.35f, 0.95f),
                        .w = pct(100.0f), .no_shrink = true },
            .style  = { .bg_tok = IG_TOK_NONE, .bg_sig = topbar_bg_sig, .z_index = 10,
                        .opacity_sig = app->top_opacity_sig.sig },
            .role   = IG_A11Y_ROLE_BANNER, .a11y_label = "Stonebreak Labs Header") {
            app->topbar_node = ig_builder_parent(ctx);
            ig_node_set_pointer_events(ctx, app->topbar_node, IG_PE_NONE);
            ROW(.gap = rem(0.55f)) {
                sb_build_brand_crest(ctx, ig_builder_parent(ctx), 1.55f);
                TEXT("Stonebreak Labs", .role = IG_TYPE_H3, .fg_tok = IG_TOK_FG_PRIMARY);
            }

            ROW(.gap = rem(0.45f), .wrap = true) {
                ig_node_set_pointer_events(ctx, ig_builder_parent(ctx), IG_PE_NONE);
                ig_node_t built_btn = BUTTON(
                    .label      = "Built with Igni " IGNI_VERSION_TAG,
                    .a11y_label = "Built with Igni " IGNI_VERSION_TAG " — visit igni.stonebreak.dev",
                    .href       = "https://igni.stonebreak.dev/",
                    .icon       = IG_ICON_ZAP,
                    .variant    = IG_BTN_TINTED,
                    .tone       = IG_TONE_ACCENT);
                app->built_btn = built_btn;
                (void)ig_effect_create(ctx, sb_sync_built_btn_theme, app);
                ig_tooltip_attach(tips, built_btn,
                                  "Rendered in pure ISO C11 + WebAssembly via Igni " IGNI_VERSION_TAG);

                ig_node_t replay_btn = BUTTON(
                    .label      = "Replay",
                    .a11y_label = "Replay 3D shatter entrance",
                    .icon       = IG_ICON_PLAY,
                    .variant    = IG_BTN_GHOST,
                    .on_click   = sb_on_replay_click,
                    .ud         = app);
                ig_tooltip_attach(tips, replay_btn, "Replay the 4-second 3D arrival sequence");

                ig_node_t shader_btn = ICON_BUTTON(
                    .icon       = IG_ICON_SETTINGS,
                    .a11y_label = "Open live 3D shader viewer and compiler",
                    .tooltip    = "Live Shader Studio — View & compile the 3D shader",
                    .variant    = IG_BTN_GHOST,
                    .on_click   = sb_on_shader_toggle_click,
                    .ud         = app);
                app->shader_btn = shader_btn;
            }
        }
    }
}

static void sb_mount_hero_dock(ig_ctx_t *ctx, sb_app_t *app,
                               ig_sig_t dock_bg_sig, ig_sig_t quote_bg_sig) {
    ig_node_t parent = ig_builder_parent(ctx);
    MOUNT(ctx, parent) {
        /* Bottom Frosted Obsidian Hero Dock (lush Kawase diffusion + subtle hairline rim) */
        BOX(.layout = { .dir = IG_DIR_COL, .align_x = IG_CENTER,
                        .w = pct(100.0f), .no_shrink = true,
                        .pad = pad_xy_rem(0.75f, 0.72f) },
            .style  = { .bg_tok = IG_TOK_NONE, .z_index = 10,
                        .opacity_sig = app->hero_opacity_sig.sig }) {
            ig_node_set_pointer_events(ctx, ig_builder_parent(ctx), IG_PE_NONE);
            BOX(.layout = { .dir = IG_DIR_COL, .gap = rem(0.85f),
                            .w = pct(100.0f), .max_w = rem(42.0f),
                            .pad = pad_xy_rem(1.25f, 1.08f) },
                .style  = { .bg_tok = IG_TOK_NONE, .bg_sig = dock_bg_sig,
                            .radius_rem = 0.75f, .elev = IG_ELEV_2,
                            .inner_rim = 0.145f, .backdrop_blur = 36.0f,
                            .glass_crystal = false },
                .role   = IG_A11Y_ROLE_NONE) {
                BOX(.layout = { .dir = IG_DIR_COL, .gap = rem(0.85f), .w = pct(100.0f) },
                    .style  = { .bg_tok = IG_TOK_NONE },
                    .role   = IG_A11Y_ROLE_MAIN, .a11y_label = "About Stonebreak Labs") {
                    ROW(.gap = rem(0.50f), .wrap = true) {
                        TEXT("Stonebreak Labs", .role = IG_TYPE_H2, .fg_tok = IG_TOK_FG_PRIMARY, .wrap = true);
                        BADGE(.text = "Systems & Graphics",      .tone = IG_TONE_ACCENT);
                        BADGE(.text = "AI-Native Tooling",       .tone = IG_TONE_WARNING);
                        BADGE(.text = "Build-Time Verification", .tone = IG_TONE_SUCCESS);
                    }

                    /* Editorial tagline callout with molten-amber left accent bar */
                    BOX(.layout = { .dir = IG_DIR_ROW, .align_y = IG_STRETCH,
                                    .gap = rem(0.70f), .w = pct(100.0f),
                                    .pad = pad_xy_rem(0.85f, 0.62f) },
                        .style  = { .bg_tok = IG_TOK_NONE, .bg_sig = quote_bg_sig,
                                    .radius_rem = 0.45f }) {
                        BOX(.layout = { .w = px(3.0f), .no_shrink = true },
                            .style  = { .bg_tok = IG_TOK_WARNING_FG, .radius_rem = 0.2f }) {}
                        COL(.fill = true) {
                            TEXT("Hardware gets better every year, so why does software keep getting more bloated?",
                                 .role = IG_TYPE_H3, .fg_tok = IG_TOK_FG_PRIMARY,
                                 .wrap = true, .selectable = true);
                        }
                    }

                    TEXT("An independent lab exploring handmade, AI-native systems software \xe2\x80\x94 collapsing the stack back to the machine with fast builds and strict build-time guarantees across performance, layout, accessibility, and correctness.",
                         .role = IG_TYPE_BODY, .fg_tok = IG_TOK_FG_SECONDARY,
                         .wrap = true, .selectable = true);

                    BOX(.layout = { .dir = IG_DIR_ROW, .gap = rem(0.55f), .wrap = true,
                                    .w = pct(100.0f), .pad = { .top = rem(0.18f) } },
                        .style  = { .bg_tok = IG_TOK_NONE },
                        .role   = IG_A11Y_ROLE_NAVIGATION, .a11y_label = "Primary Links") {
                        BUTTON(.label = "Explore Igni", .href = "https://igni.stonebreak.dev/",
                               .icon = IG_ICON_ARROW_RIGHT, .variant = IG_BTN_SOLID);
                        BUTTON(.label = "GitHub", .href = "https://github.com/stonebreak-labs",
                               .icon = IG_ICON_EXTERNAL_LINK, .variant = IG_BTN_SURFACE);
                        BUTTON(.label = "hello@stonebreak.dev", .href = "mailto:hello@stonebreak.dev",
                               .icon = IG_ICON_MESSAGE, .variant = IG_BTN_GHOST, .tone = IG_TONE_ACCENT);
                    }
                }

                /* Whisper-clean quiet copyright & license caption */
                BOX(.layout = { .dir = IG_DIR_COL, .gap = rem(0.42f),
                                .w = pct(100.0f), .pad = { .top = rem(0.10f) } },
                    .style  = { .bg_tok = IG_TOK_NONE },
                    .role   = IG_A11Y_ROLE_CONTENTINFO, .a11y_label = "Site Footer") {
                    BOX(.layout = { .w = pct(100.0f), .h = px(1.0f) },
                        .style  = { .bg_tok = IG_TOK_BORDER_SUBTLE, .opacity = 0.55f }) {}
                    TEXT("\xC2\xA9 2026 Stonebreak Labs  \xC2\xB7  MIT License",
                         .role = IG_TYPE_SMALL, .fg_tok = IG_TOK_FG_TERTIARY, .wrap = true);
                }
            }
        }
    }
}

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
    app->sim.hero_x_sh       = 0.0f;
    app->sim.target_hero_x   = 0.0f;
    app->sim.sim_time        = (reduced || software_gpu || app->start_settled) ? SB_SETTLED_TIME_SEC : 0.0;

    float init_params[IG_SHADER_MAX_PARAMS];
    sb_sim_pack_params(ctx, &app->sim, init_params);

    app->hero_shader         = sb_hero_shader_register(ctx);
    app->shader_doc          = IG_DOC_NULL;
    app->topbar_node         = IG_NODE_NULL;
    app->built_btn           = IG_NODE_NULL;
    app->shader_panel        = IG_NODE_NULL;
    app->shader_close_btn    = IG_NODE_NULL;
    app->animate_sig         = ig_tsig_bool(ctx, !(reduced || software_gpu));
    /* Keep 1.0x native whenever >= 30 FPS; kick in DRS below 30 FPS down to 0.35x */
    ig_shader_set_dynamic_scale(ctx, true, 34.0f, 0.35f);
    app->top_opacity_sig     = ig_tsig_f32(ctx, app->sim.top_opacity);
    app->hero_opacity_sig    = ig_tsig_f32(ctx, app->sim.hero_opacity);
    app->shader_open_sig     = ig_tsig_bool(ctx, false);
    app->shader_wide_sig     = ig_tsig_bool(ctx, false);
    app->shader_wide_lbl_sig = ig_tsig_str(ctx, "Wide");

    ig_sig_t topbar_bg_sig = ig_memo_rgba(ctx, sb_topbar_bg_memo, NULL);
    ig_sig_t dock_bg_sig   = ig_memo_rgba(ctx, sb_dock_frost_bg_memo, NULL);
    ig_sig_t quote_bg_sig  = ig_memo_rgba(ctx, sb_quote_bg_memo, NULL);

    sb_cleanup_t *cl = (sb_cleanup_t *)ig_scope_alloc(ctx, sizeof(sb_cleanup_t));
    if (cl) {
        cl->ctx = ctx;
        cl->app = app;
        ig_on_cleanup(ctx, sb_cleanup_app, cl);
    }

    /* Built-in lazy Command Palette (Ctrl+K), Find-in-Page (Ctrl+F) & Element Inspector (Ctrl+Shift+I) */
    ig_palette_t *pal = ig_win_palette(ctx, win);
    ig_palette_add_cmd(pal, 1u, "Scene", "Replay 3D Shatter Intro", "Replay", sb_on_palette_cmd, app);
    ig_palette_add_cmd(pal, 2u, "Scene", "Jump to Settled Hero",    "Settle", sb_on_palette_cmd, app);
    ig_palette_add_cmd(pal, 5u, "Scene", "Toggle Live Shader Editor", "Shader", sb_on_palette_cmd, app);
    ig_palette_add_cmd(pal, 3u, "Links", "Open Igni (igni.stonebreak.dev)", "Web", sb_on_palette_cmd, app);
    ig_palette_add_cmd(pal, 4u, "Links", "Open Stonebreak Labs on GitHub", "GitHub", sb_on_palette_cmd, app);
    (void)ig_win_find(ctx, win);
    (void)ig_win_inspector(ctx, win);
    ig_tooltip_mgr_t *tips = ig_win_tooltips(ctx, win);

    MOUNT(ctx, root) {
        BOX(.layout = { .dir = IG_DIR_COL, .fill = true,
                        .align_x = IG_STRETCH, .align_y = IG_SPACE_BETWEEN,
                        .scroll_y = true, .auto_gutter = true },
            .style  = { .bg_tok = IG_TOK_NONE },
            .role   = IG_A11Y_ROLE_NONE, .a11y_label = "Stonebreak Labs") {
            app->root_box = ig_builder_parent(ctx);
            ig_node_on_layout(ctx, app->root_box, sb_on_root_layout, app);
            ig_node_on(ctx, app->root_box, IG_EV_POINTER_MOVE, true, sb_on_pointer_move, app);
            ig_node_on(ctx, app->root_box, IG_EV_POINTER_LEAVE, true, sb_on_pointer_leave, app);
            ig_node_on(ctx, app->root_box, IG_EV_KEY_DOWN, false, sb_on_root_keydown, app);

            /* 1. Full-Viewport Real-Time 3D SDF Raymarcher Canvas (edge-to-edge behind UI, draggable 360-deg orbit) */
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
                .a11y_label          = "Interactive 3D Stonebreak monolith — drag to orbit, double-click to reset");
            ig_node_on(ctx, app->canvas_node, IG_EV_POINTER_DOWN, false, sb_on_canvas_pointer_down, app);
            ig_node_on(ctx, app->canvas_node, IG_EV_POINTER_MOVE, false, sb_on_canvas_pointer_move, app);
            ig_node_on(ctx, app->canvas_node, IG_EV_POINTER_UP,   false, sb_on_canvas_pointer_up,   app);
            ig_node_on(ctx, app->canvas_node, IG_EV_DBLCLICK,     false, sb_on_canvas_dblclick,     app);

            /* 2. Floating Top Bar */
            sb_mount_topbar(ctx, app, topbar_bg_sig, tips);

            /* Flexible spacer so the full-bleed 3D monument owns the center of the viewport */
            BOX(.layout = { .w = pct(100.0f), .min_h = rem(8.0f) },
                .style  = { .bg_tok = IG_TOK_NONE }) {
                ig_node_set_pointer_events(ctx, ig_builder_parent(ctx), IG_PE_NONE);
            }

            /* 3. Bottom Frosted Obsidian Hero Dock */
            sb_mount_hero_dock(ctx, app, dock_bg_sig, quote_bg_sig);

            /* 4. Portal-Root-Contained Frosted Glass Right Side Drawer (Live Shader Viewer & Compiler) */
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
