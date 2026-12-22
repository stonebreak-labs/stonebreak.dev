#ifndef STONEBREAK_COMPILER_H
#define STONEBREAK_COMPILER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint32_t *spirv_words;
    uint32_t  spirv_word_count;
    double    elapsed_ms;
    bool      ok;
    char      diag[512];
} sb_compile_res_t;

#ifndef __wasm__
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void sb_fd_set_nonblock(int fd) {
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl >= 0) (void)fcntl(fd, F_SETFL, fl | O_NONBLOCK);
}

static bool sb_buf_append(uint8_t **buf, size_t *len, size_t *cap,
                          const uint8_t *src, size_t n, size_t max_bytes) {
    if (n == 0u) return true;
    if (*len >= max_bytes) return true;
    if (n > max_bytes - *len) n = max_bytes - *len;
    if (*len + n > *cap) {
        size_t ncap = (*cap > 0u) ? (*cap * 2u) : 8192u;
        while (ncap < *len + n) ncap *= 2u;
        if (ncap > max_bytes) ncap = max_bytes;
        uint8_t *nb = (uint8_t *)realloc(*buf, ncap);
        if (!nb) return false;
        *buf = nb;
        *cap = ncap;
    }
    memcpy(*buf + *len, src, n);
    *len += n;
    return true;
}

static void sb_format_diag(const uint8_t *err_buf, size_t err_len,
                           char *out, size_t out_cap) {
    if (!out || out_cap == 0u) return;
    if (!err_buf || err_len == 0u) {
        snprintf(out, out_cap, "Shader compilation failed (no diagnostic output)");
        return;
    }
    size_t w = 0u;
    size_t i = 0u;
    while (i < err_len && (err_buf[i] == '\n' || err_buf[i] == '\r' || err_buf[i] == ' ')) i++;
    while (i < err_len && w + 1u < out_cap) {
        char c = (char)err_buf[i++];
        if (c == '\r') continue;
        if (c == '\n') {
            if (w > 0u && out[w - 1u] != ' ') out[w++] = ' ';
            if (w + 4u >= out_cap) break;
            continue;
        }
        out[w++] = c;
    }
    while (w > 0u && out[w - 1u] == ' ') w--;
    out[w] = '\0';
    if (w == 0u) {
        snprintf(out, out_cap, "Shader compilation failed");
    }
}

static double sb_mono_ms(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0.0;
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec * 1e-6;
}

/*
 * Compile GLSL 450 fragment source to SPIR-V directly via POSIX pipe() + fork() + execvp("glslc", ...).
 * Uses non-blocking poll() multiplexing across stdin/stdout/stderr so large shaders never deadlock.
 * Zero system(), zero popen(), zero /bin/sh.
 */
static inline bool sb_compile_glsl450_native(const char *src, size_t src_len,
                                             sb_compile_res_t *res) {
    if (!res) return false;
    memset(res, 0, sizeof(*res));
    if (!src || src_len == 0u) {
        snprintf(res->diag, sizeof(res->diag), "Shader source is empty");
        return false;
    }

    double t0 = sb_mono_ms();
    int in_p[2]  = { -1, -1 };
    int out_p[2] = { -1, -1 };
    int err_p[2] = { -1, -1 };
    if (pipe(in_p) != 0 || pipe(out_p) != 0 || pipe(err_p) != 0) {
        if (in_p[0]  >= 0) close(in_p[0]);
        if (in_p[1]  >= 0) close(in_p[1]);
        if (out_p[0] >= 0) close(out_p[0]);
        if (out_p[1] >= 0) close(out_p[1]);
        if (err_p[0] >= 0) close(err_p[0]);
        if (err_p[1] >= 0) close(err_p[1]);
        snprintf(res->diag, sizeof(res->diag), "Failed to create compiler pipes");
        return false;
    }

    pid_t pid = fork();
    if (pid < 0) {
        close(in_p[0]);  close(in_p[1]);
        close(out_p[0]); close(out_p[1]);
        close(err_p[0]); close(err_p[1]);
        snprintf(res->diag, sizeof(res->diag), "Failed to fork glslc process");
        return false;
    }

    if (pid == 0) {
        (void)dup2(in_p[0],  STDIN_FILENO);
        (void)dup2(out_p[1], STDOUT_FILENO);
        (void)dup2(err_p[1], STDERR_FILENO);
        close(in_p[0]);  close(in_p[1]);
        close(out_p[0]); close(out_p[1]);
        close(err_p[0]); close(err_p[1]);
        char *const argv[] = {
            (char *)"glslc",
            (char *)"-fshader-stage=frag",
            (char *)"-Os",
            (char *)"-",
            (char *)"-o",
            (char *)"-",
            NULL
        };
        execvp("glslc", argv);
        _exit(127);
    }

    close(in_p[0]);
    close(out_p[1]);
    close(err_p[1]);
    sb_fd_set_nonblock(in_p[1]);
    sb_fd_set_nonblock(out_p[0]);
    sb_fd_set_nonblock(err_p[0]);

    uint8_t *out_buf = NULL;
    size_t   out_len = 0u, out_cap = 0u;
    uint8_t *err_buf = NULL;
    size_t   err_len = 0u, err_cap = 0u;
    size_t   in_off  = 0u;
    bool     in_open = true, out_open = true, err_open = true;
    bool     oom     = false;

    while (in_open || out_open || err_open) {
        struct pollfd pfds[3];
        int map[3];
        nfds_t nfds = 0u;
        if (in_open)  { pfds[nfds].fd = in_p[1];  pfds[nfds].events = POLLOUT; pfds[nfds].revents = 0; map[nfds++] = 0; }
        if (out_open) { pfds[nfds].fd = out_p[0]; pfds[nfds].events = POLLIN;  pfds[nfds].revents = 0; map[nfds++] = 1; }
        if (err_open) { pfds[nfds].fd = err_p[0]; pfds[nfds].events = POLLIN;  pfds[nfds].revents = 0; map[nfds++] = 2; }

        int pr = poll(pfds, nfds, 5000);
        if (pr < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (pr == 0) {
            snprintf(res->diag, sizeof(res->diag), "glslc timed out after 5000 ms");
            break;
        }

        for (nfds_t k = 0u; k < nfds; k++) {
            short rev = pfds[k].revents;
            if (rev == 0) continue;
            int which = map[k];
            if (which == 0) {
                if (rev & (POLLERR | POLLHUP)) {
                    close(in_p[1]);
                    in_open = false;
                } else if (rev & POLLOUT) {
                    ssize_t wn = write(in_p[1], src + in_off, src_len - in_off);
                    if (wn > 0) {
                        in_off += (size_t)wn;
                        if (in_off >= src_len) {
                            close(in_p[1]);
                            in_open = false;
                        }
                    } else if (wn < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                        close(in_p[1]);
                        in_open = false;
                    }
                }
            } else if (which == 1) {
                uint8_t tmp[4096];
                for (;;) {
                    ssize_t rn = read(out_p[0], tmp, sizeof(tmp));
                    if (rn > 0) {
                        if (!sb_buf_append(&out_buf, &out_len, &out_cap, tmp, (size_t)rn, 4u * 1024u * 1024u)) {
                            oom = true;
                        }
                    } else if (rn == 0) {
                        close(out_p[0]);
                        out_open = false;
                        break;
                    } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    } else if (errno != EINTR) {
                        close(out_p[0]);
                        out_open = false;
                        break;
                    }
                }
            } else if (which == 2) {
                uint8_t tmp[1024];
                for (;;) {
                    ssize_t rn = read(err_p[0], tmp, sizeof(tmp));
                    if (rn > 0) {
                        (void)sb_buf_append(&err_buf, &err_len, &err_cap, tmp, (size_t)rn, 16u * 1024u);
                    } else if (rn == 0) {
                        close(err_p[0]);
                        err_open = false;
                        break;
                    } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        break;
                    } else if (errno != EINTR) {
                        close(err_p[0]);
                        err_open = false;
                        break;
                    }
                }
            }
        }
    }

    if (in_open)  close(in_p[1]);
    if (out_open) close(out_p[0]);
    if (err_open) close(err_p[0]);

    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    res->elapsed_ms = sb_mono_ms() - t0;

    if (oom) {
        free(out_buf);
        free(err_buf);
        snprintf(res->diag, sizeof(res->diag), "Out of memory collecting SPIR-V output");
        return false;
    }

    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
            snprintf(res->diag, sizeof(res->diag), "glslc not found in PATH");
        } else if (res->diag[0] == '\0') {
            sb_format_diag(err_buf, err_len, res->diag, sizeof(res->diag));
        }
        free(out_buf);
        free(err_buf);
        return false;
    }

    if (!out_buf || out_len < 20u || (out_len % 4u) != 0u) {
        snprintf(res->diag, sizeof(res->diag), "Invalid SPIR-V output size (%zu bytes)", out_len);
        free(out_buf);
        free(err_buf);
        return false;
    }

    uint32_t magic = 0u;
    memcpy(&magic, out_buf, sizeof(uint32_t));
    if (magic != 0x07230203u) {
        snprintf(res->diag, sizeof(res->diag), "Invalid SPIR-V magic (0x%08x)", magic);
        free(out_buf);
        free(err_buf);
        return false;
    }

    uint32_t words = (uint32_t)(out_len / 4u);
    uint32_t *aligned = (uint32_t *)malloc((size_t)words * sizeof(uint32_t));
    if (!aligned) {
        free(out_buf);
        free(err_buf);
        snprintf(res->diag, sizeof(res->diag), "Out of memory allocating SPIR-V buffer");
        return false;
    }
    memcpy(aligned, out_buf, (size_t)words * sizeof(uint32_t));
    free(out_buf);
    free(err_buf);

    res->spirv_words      = aligned;
    res->spirv_word_count = words;
    res->ok               = true;
    snprintf(res->diag, sizeof(res->diag), "Compiled in %.0f ms (%.1f KB SPIR-V)",
             res->elapsed_ms, (double)out_len / 1024.0);
    return true;
}
#endif /* !__wasm__ */

#endif /* STONEBREAK_COMPILER_H */
