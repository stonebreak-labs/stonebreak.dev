#ifndef __wasm__
#define _POSIX_C_SOURCE 200809L
#endif

#include <igniteui/igniteui.h>
#include "stonebreak_scene.h"

static sb_app_t *g_app = NULL;
static char      g_pending_route[64] = { 0 };

static void mount_stonebreak(iui_ctx_t *ctx, iui_win_t win, void *ud) {
    (void)ud;
    sb_app_t *app = (sb_app_t *)iui_scope_calloc(ctx, 1u, sizeof(sb_app_t));
    if (!app) return;
    g_app = app;
    sb_app_mount_into(ctx, win, iui_win_root(ctx, win), app);
    if (g_pending_route[0] != '\0') {
        sb_apply_route(ctx, app, g_pending_route);
        g_pending_route[0] = '\0';
    }
}

static void on_route_stonebreak(iui_ctx_t *ctx, const char *hash, void *ud) {
    (void)ud;
    if (!hash) return;
    if (g_app) {
        sb_apply_route(ctx, g_app, hash);
    } else {
        size_t n = strlen(hash);
        if (n >= sizeof(g_pending_route)) n = sizeof(g_pending_route) - 1u;
        memcpy(g_pending_route, hash, n);
        g_pending_route[n] = '\0';
    }
}

int main(int argc, char **argv) {
    iui_app_desc_t desc = {
        .title     = "Stonebreak Labs",
        .app_id    = "dev.stonebreak.home",
        .default_w = 1280.0f,
        .default_h = 760.0f,
        .on_mount  = mount_stonebreak,
        .on_route  = on_route_stonebreak,
    };
    return iui_app_run(&desc, argc, argv);
}
