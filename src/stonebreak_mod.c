/*
 * stonebreak.dev — Hot-Reloadable igni Workbench Module (.so)
 *
 * Launch live co-development studio:
 *   make workbench
 */
#define _POSIX_C_SOURCE 200809L

#include "stonebreak_scene.h"
#include <igni/core/ig_workbench.h>

typedef struct {
    sb_app_t app;
    uint32_t reloads;
} sb_mod_state_t;

static void sb_mod_init(ig_ctx_t *ctx, void *st_raw) {
    (void)ctx;
    sb_mod_state_t *s = (sb_mod_state_t *)st_raw;
    memset(s, 0, sizeof(*s));
}

static void sb_mod_reload(ig_ctx_t *ctx, void *st_raw, uint32_t gen) {
    (void)ctx;
    sb_mod_state_t *s = (sb_mod_state_t *)st_raw;
    if (!s) return;
    s->reloads = gen;
}

static void sb_mod_mount(ig_ctx_t *ctx, ig_node_t root, void *st_raw) {
    sb_mod_state_t *s = (sb_mod_state_t *)st_raw;
    if (!s) return;
    ig_win_t win = ig_node_window(ctx, root);
    /* Start settled on hot-reloads > 0 so visual tweaks appear immediately without waiting 4s */
    s->app.start_settled = (s->reloads > 0u);
    sb_app_mount_into(ctx, win, root, &s->app);
}

static void sb_mod_on_route(ig_ctx_t *ctx, const char *hash, void *st_raw) {
    sb_mod_state_t *s = (sb_mod_state_t *)st_raw;
    if (!s || !hash) return;
    sb_apply_route(ctx, &s->app, hash);
}

static const ig_workbench_module_t k_stonebreak_mod = {
    .abi_version = IGNI_WORKBENCH_ABI_VERSION,
    .state_size  = (uint32_t)sizeof(sb_mod_state_t),
    .title       = "stonebreak.dev — Live 3D Hero",
    .on_init     = sb_mod_init,
    .on_mount    = sb_mod_mount,
    .on_reload   = sb_mod_reload,
    .on_route    = sb_mod_on_route,
};

IG_WORKBENCH_EXPORT const ig_workbench_module_t *ig_workbench_entry(void) {
    return &k_stonebreak_mod;
}
