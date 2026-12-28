#ifndef STONEBREAK_VIEWS_H
#define STONEBREAK_VIEWS_H

/* ==================== Brand Crest Component (4x MSAA Multi-Layer Vector) ==================== */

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

typedef struct {
    float size_rem;
} sb_crest_spec_t;

static void sb_crest_add_poly(ig_path_t *p, const float *pts, size_t n_pairs) {
    if (n_pairs < 2u) return;
    ig_path_move_to(p, pts[0], pts[1]);
    for (size_t i = 1u; i < n_pairs; i++) {
        ig_path_line_to(p, pts[i * 2u], pts[i * 2u + 1u]);
    }
    ig_path_close(p);
}

COMPONENT(sb_build_brand_crest, sb_crest_spec_t, ctx, s) {
    float sz = (s && s->size_rem > 0.0f) ? s->size_rem : 1.55f;
    BOX(.w = rem(sz), .h = rem(sz), .no_shrink = true, .pointer_events = IG_PE_NONE) {
        ig_node_t host = ig_builder_parent(ctx);
        ig_path_t p;
        ig_path_init(&p, ig_alloc_default());

        /* Basalt halves */
        static const float k_bl[12] = { 5.6f,15.6f, 9.8f,11.8f, 12.8f,17.2f, 13.6f,24.4f, 8.2f,23.6f, 5.2f,19.2f };
        static const float k_br[12] = { 26.4f,15.6f, 22.2f,11.8f, 19.2f,17.2f, 18.4f,24.4f, 23.8f,23.6f, 26.8f,19.2f };
        sb_crest_add_poly(&p, k_bl, 6u);
        sb_crest_add_poly(&p, k_br, 6u);
        sb_crest_add_layer(ctx, host, &p, ig_rgba_hex("#2a3038", 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */

        /* Lit upper basalt facets */
        static const float k_fl[10] = { 5.6f,15.6f, 9.8f,11.8f, 11.4f,15.4f, 8.5f,17.2f, 6.7f,16.5f };
        static const float k_fr[10] = { 26.4f,15.6f, 22.2f,11.8f, 20.6f,15.4f, 23.5f,17.2f, 25.3f,16.5f };
        p.count = 0u;
        sb_crest_add_poly(&p, k_fl, 5u);
        sb_crest_add_poly(&p, k_fr, 5u);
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

        /* Molten core flare, magma blade, upper & lower ice blades */
        static const float k_flare[12] = { 11.0f,25.8f, 14.0f,26.8f, 16.0f,23.5f, 18.0f,26.8f, 21.0f,25.8f, 16.0f,28.6f };
        static const float k_magma[20] = { 11.9f,3.4f, 15.2f,6.6f, 15.2f,13.0f, 13.4f,15.4f, 15.4f,18.0f, 15.4f,25.6f, 13.8f,18.6f, 11.2f,15.4f, 13.4f,12.2f, 13.6f,7.4f };
        static const float k_ice_u[14] = { 20.1f,3.4f, 18.4f,7.4f, 18.6f,12.4f, 16.0f,16.4f, 14.7f,15.2f, 16.8f,12.2f, 16.8f,6.6f };
        static const float k_ice_l[10] = { 19.4f,13.6f, 20.8f,15.3f, 18.2f,18.6f, 16.6f,25.6f, 16.6f,17.8f };
        static const struct { const float *pts; size_t n; const char *hex; } k_blades[4] = {
            { k_flare, 6u, "#ffb22e" },
            { k_magma, 10u, "#ff8c1a" },
            { k_ice_u, 7u, "#00d4ff" },
            { k_ice_l, 5u, "#00a3d9" },
        };
        for (size_t i = 0u; i < 4u; i++) {
            p.count = 0u;
            sb_crest_add_poly(&p, k_blades[i].pts, k_blades[i].n);
            sb_crest_add_layer(ctx, host, &p, ig_rgba_hex(k_blades[i].hex, 1.0f)); /* ig-lint-ok: official Stonebreak Labs brand crest */
        }

        ig_path_free(&p);
    }
}
#define SB_BRAND_CREST(...) CALL_COMPONENT(sb_build_brand_crest, sb_crest_spec_t, __VA_ARGS__)

/* ==================== Theme-Reactive Translucent Surface Memos ==================== */

static ig_rgba_t sb_drawer_frost_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    float alpha = ig_ctx_theme(ctx)->is_dark ? 0.84f : 0.94f;
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_popover, alpha); /* ig-lint-ok: frosted glass derived from surface_popover token */
}

static ig_rgba_t sb_topbar_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    if (ig_ctx_theme(ctx)->is_dark) {
        return ig_rgba(0.0f, 0.0f, 0.0f, 0.0f); /* ig-lint-ok: transparent dark header over obsidian 3D hero */
    }
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_card, 0.90f); /* ig-lint-ok: frosted light alabaster header derived from surface_card token */
}

static ig_rgba_t sb_dock_frost_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    float alpha = ig_ctx_theme(ctx)->is_dark ? 0.54f : 0.90f;
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_card, alpha); /* ig-lint-ok: frosted glass derived from surface_card token */
}

static ig_rgba_t sb_quote_bg_memo(ig_ctx_t *ctx, void *ud) {
    (void)ud;
    (void)ig_sig_get_i32(ctx, ig_theme_signal(ctx));
    float alpha = ig_ctx_theme(ctx)->is_dark ? 0.55f : 0.88f;
    return ig_rgba_a(ig_ctx_tokens(ctx)->surface_elevated, alpha); /* ig-lint-ok: translucent quote callout derived from surface_elevated token */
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

/* ==================== Live Shader Studio Drawer ==================== */

static void sb_shader_header_extra(ig_ctx_t *ctx, ig_node_t actions_row, void *ud) {
    sb_app_t *app = (sb_app_t *)ud;
    if (!ctx || !app) return;
    ig_tooltip_mgr_t *tips = ig_win_tooltips(ctx, app->win);
    ig_sig_t wide_lbl_sig = MEMO_SELECT_STR(ctx, app->shader_wide_sig, "Split", "Wide");

    MOUNT(ctx, actions_row) {
        ig_node_t wide_btn = BUTTON(
            .label        = "Wide",
            .label_sig    = wide_lbl_sig,
            .a11y_label   = "Toggle wide or split shader editor layout",
            .icon         = IG_ICON_WINDOW,
            .variant      = IG_BTN_SURFACE,
            .on_click     = sb_on_shader_wide_click,
            .ud           = app,
            .show_from_bp = FROM_BP(IG_BP_LG));
        ig_tooltip_attach(tips, wide_btn, "Switch between side-by-side Split and Wide code view");

        app->shader_close_btn = ICON_BUTTON(
            .icon       = IG_ICON_CLOSE,
            .a11y_label = "Close live shader editor",
            .tooltip    = "Close shader editor (Esc)",
            .variant    = IG_BTN_GHOST,
            .flat       = true,
            .on_click   = sb_on_shader_close_click,
            .ud         = app);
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
        BOX(.dir = IG_DIR_COL, .gap = rem(0.55f),
            .w = pct(54.0f), .min_w = rem(32.0f), .max_w = rem(58.0f),
            .h = pct(100.0f), .pad = pad_rem(0.85f), .clip_overflow = true,
            .bg_tok = IG_TOK_NONE, .bg_sig = frost_bg_sig,
            .radius_rem = 0.75f, .elev = IG_ELEV_3,
            .inner_rim = 0.145f, .backdrop_blur = 36.0f,
            .glass_crystal = false, .z_index = 600,
            .enter_trans = IG_TRANS_SLIDE_LEFT,
            .role = IG_A11Y_ROLE_DIALOG, .a11y_label = "Live Shader Studio") {
            app->shader_panel = ig_builder_parent(ctx);
            sb_apply_drawer_sizing(ctx, app);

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

/* ==================== Top Bar & Frosted Hero Dock Views ==================== */

static void sb_mount_topbar(ig_ctx_t *ctx, sb_app_t *app,
                            ig_sig_t topbar_bg_sig, ig_tooltip_mgr_t *tips) {
    ig_sig_t anim_icon_sig  = MEMO_SELECT_I32(ctx, app->animate_sig, IG_ICON_PAUSE, IG_ICON_PLAY);
    ig_sig_t theme_icon_sig = MEMO_SELECT_I32(ctx, ig_theme_is_dark_signal(ctx), IG_ICON_SUN, IG_ICON_MOON);
    char tip_buf[96];

    VIEW(ctx) {
        BOX(.dir = IG_DIR_ROW, .align_x = IG_SPACE_BETWEEN, .align_y = IG_CENTER,
            .wrap = true, .gap = rem(0.65f), .pad = pad_xy_rem(1.35f, 0.95f),
            .w = pct(100.0f), .no_shrink = true,
            .bg_tok = IG_TOK_NONE, .bg_sig = topbar_bg_sig, .z_index = 10,
            .opacity_sig = app->top_opacity_sig.sig, .pointer_events = IG_PE_NONE,
            .role = IG_A11Y_ROLE_BANNER, .a11y_label = "Stonebreak Labs Header") {
            app->topbar_node = ig_builder_parent(ctx);

            ROW(.gap = rem(0.55f)) {
                SB_BRAND_CREST(.size_rem = 1.55f);
                TEXT("Stonebreak Labs", .role = IG_TYPE_H3, .fg_tok = IG_TOK_FG_PRIMARY);
            }

            BOX(.dir = IG_DIR_ROW, .align_y = IG_CENTER, .gap = rem(0.35f), .wrap = true,
                .bg_tok = IG_TOK_NONE, .pointer_events = IG_PE_NONE) {
                app->built_btn = BUTTON(
                    .label      = "Built with Igni " IGNI_VERSION_TAG,
                    .a11y_label = "Built with Igni " IGNI_VERSION_TAG " — visit igni.stonebreak.dev",
                    .href       = "https://igni.stonebreak.dev/",
                    .icon       = IG_ICON_ZAP,
                    .variant    = IG_BTN_TINTED,
                    .tone       = IG_TONE_ACCENT);
                (void)ig_effect_create(ctx, sb_sync_built_btn_theme, app);
                ig_tooltip_attach(tips, app->built_btn,
                                  "Rendered in pure ISO C11 + WebAssembly via Igni " IGNI_VERSION_TAG);

                ig_node_t replay_btn = BUTTON(
                    .label      = "Replay",
                    .a11y_label = "Replay 3D shatter entrance",
                    .icon       = IG_ICON_PLAY,
                    .variant    = IG_BTN_GHOST,
                    .flat       = true,
                    .on_click   = sb_on_replay_click,
                    .ud         = app);
                ig_tooltip_attach(tips, replay_btn,
                                  ig_keymap_format_tooltip(app->keymap, SB_CMD_REPLAY, tip_buf, sizeof(tip_buf)));

                (void)ICON_BUTTON(
                    .icon       = IG_ICON_PAUSE,
                    .icon_sig   = anim_icon_sig,
                    .a11y_label = "Pause or resume 3D shader animation",
                    .tooltip    = ig_keymap_format_tooltip(app->keymap, SB_CMD_TOGGLE_ANIM, tip_buf, sizeof(tip_buf)),
                    .variant    = IG_BTN_GHOST,
                    .flat       = true,
                    .on_click   = sb_on_anim_toggle_click,
                    .ud         = app);

                (void)ICON_BUTTON(
                    .icon       = IG_ICON_SUN,
                    .icon_sig   = theme_icon_sig,
                    .a11y_label = "Toggle dark or light theme",
                    .tooltip    = ig_keymap_format_tooltip(app->keymap, SB_CMD_TOGGLE_THEME, tip_buf, sizeof(tip_buf)),
                    .variant    = IG_BTN_GHOST,
                    .flat       = true,
                    .on_click   = sb_on_theme_toggle_click,
                    .ud         = app);

                app->shader_btn = ICON_BUTTON(
                    .icon       = IG_ICON_CODE,
                    .a11y_label = "Open live 3D shader studio and compiler",
                    .tooltip    = ig_keymap_format_tooltip(app->keymap, SB_CMD_TOGGLE_SHADER, tip_buf, sizeof(tip_buf)),
                    .variant    = IG_BTN_GHOST,
                    .flat       = true,
                    .active_sig = app->shader_open_sig.sig,
                    .on_click   = sb_on_shader_toggle_click,
                    .ud         = app);
            }
        }
    }
}

static void sb_mount_hero_dock(ig_ctx_t *ctx, sb_app_t *app,
                               ig_sig_t dock_bg_sig, ig_sig_t quote_bg_sig) {
    ig_sig_t dock_vis_sig = MEMO_NOT(ctx, app->shader_open_sig);
    VIEW(ctx) {
        BOX(.dir = IG_DIR_COL, .align_x = IG_CENTER,
            .w = pct(100.0f), .no_shrink = true, .pad = pad_xy_rem(0.75f, 0.72f),
            .bg_tok = IG_TOK_NONE, .z_index = 10,
            .visible_sig = dock_vis_sig,
            .opacity_sig = app->hero_opacity_sig.sig, .pointer_events = IG_PE_NONE) {
            BOX(.dir = IG_DIR_COL, .gap = rem(0.85f),
                .w = pct(100.0f), .max_w = rem(42.0f), .pad = pad_xy_rem(1.25f, 1.08f),
                .bg_tok = IG_TOK_NONE, .bg_sig = dock_bg_sig,
                .radius_rem = 0.75f, .elev = IG_ELEV_2,
                .inner_rim = 0.145f, .backdrop_blur = 36.0f,
                .glass_crystal = false, .role = IG_A11Y_ROLE_NONE) {
                BOX(.dir = IG_DIR_COL, .gap = rem(0.85f), .w = pct(100.0f),
                    .bg_tok = IG_TOK_NONE,
                    .role = IG_A11Y_ROLE_MAIN, .a11y_label = "About Stonebreak Labs") {
                    ROW(.gap = rem(0.50f), .wrap = true) {
                        TEXT("Stonebreak Labs", .role = IG_TYPE_H2, .fg_tok = IG_TOK_FG_PRIMARY, .wrap = true);
                        BADGE(.text = "Systems & Graphics",      .tone = IG_TONE_ACCENT);
                        BADGE(.text = "AI-Native Tooling",       .tone = IG_TONE_WARNING);
                        BADGE(.text = "Build-Time Verification", .tone = IG_TONE_SUCCESS);
                    }

                    /* Editorial tagline callout with molten-amber left accent bar */
                    BOX(.dir = IG_DIR_ROW, .align_y = IG_STRETCH, .gap = rem(0.70f),
                        .w = pct(100.0f), .pad = pad_xy_rem(0.85f, 0.62f),
                        .bg_tok = IG_TOK_NONE, .bg_sig = quote_bg_sig, .radius_rem = 0.45f) {
                        BOX(.w = px(3.0f), .no_shrink = true,
                            .bg_tok = IG_TOK_WARNING_FG, .radius_rem = 0.2f) {}
                        COL(.fill = true) {
                            TEXT("Hardware gets better every year, so why does software keep getting more bloated?",
                                 .role = IG_TYPE_H3, .fg_tok = IG_TOK_FG_PRIMARY,
                                 .wrap = true, .selectable = true);
                        }
                    }

                    TEXT("Modern software assumes you must trade machine speed for developer ergonomics. Stonebreak is an independent lab exploring the opposite: bare-metal C11 and direct GPU control, shaped by AI-native workflows and verified at build time.",
                         .role = IG_TYPE_BODY, .fg_tok = IG_TOK_FG_SECONDARY,
                         .wrap = true, .selectable = true);

                    BOX(.dir = IG_DIR_ROW, .gap = rem(0.55f), .wrap = true,
                        .w = pct(100.0f), .pad = { .top = rem(0.18f) },
                        .bg_tok = IG_TOK_NONE,
                        .role = IG_A11Y_ROLE_NAVIGATION, .a11y_label = "Primary Links") {
                        BUTTON(.label = "Explore Igni", .href = "https://igni.stonebreak.dev/",
                               .icon = IG_ICON_ARROW_RIGHT, .variant = IG_BTN_SOLID);
                        BUTTON(.label = "GitHub", .href = "https://github.com/stonebreak-labs",
                               .icon = IG_ICON_EXTERNAL_LINK, .variant = IG_BTN_SURFACE);
                        BUTTON(.label = "hello@stonebreak.dev", .href = "mailto:hello@stonebreak.dev",
                               .icon = IG_ICON_MESSAGE, .variant = IG_BTN_GHOST, .tone = IG_TONE_ACCENT);
                    }
                }

                /* Quiet copyright, license & interactive hint footer */
                BOX(.dir = IG_DIR_COL, .gap = rem(0.42f),
                    .w = pct(100.0f), .pad = { .top = rem(0.10f) },
                    .bg_tok = IG_TOK_NONE,
                    .role = IG_A11Y_ROLE_CONTENTINFO, .a11y_label = "Site Footer") {
                    BOX(.w = pct(100.0f), .h = px(1.0f),
                        .bg_tok = IG_TOK_BORDER_SUBTLE, .opacity = 0.55f) {}
                    BOX(.dir = IG_DIR_ROW, .align_x = IG_SPACE_BETWEEN, .align_y = IG_CENTER,
                        .wrap = true, .gap = rem(0.50f), .w = pct(100.0f), .bg_tok = IG_TOK_NONE) {
                        TEXT("\xC2\xA9 2026 Stonebreak Labs  \xC2\xB7  MIT License",
                             .role = IG_TYPE_SMALL, .fg_tok = IG_TOK_FG_TERTIARY, .wrap = true);
                        TEXT("Drag to orbit \xC2\xB7 Scroll to zoom \xC2\xB7 Ctrl+K commands",
                             .role = IG_TYPE_SMALL, .fg_tok = IG_TOK_FG_TERTIARY,
                             .wrap = true, .show_from_bp = FROM_BP(IG_BP_MD));
                    }
                }
            }
        }
    }
}

#endif /* STONEBREAK_VIEWS_H */
