#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define PA_STREAM_RECORD 2

typedef void *(*fn_pa_context_load_module)(void *c, const char *name, const char *argument, void *cb, void *userdata);
typedef const char *(*fn_pa_proplist_gets)(const void *p, const char *key);
typedef void *(*fn_pa_simple_new)(const char *server, const char *name, int dir, const char *dev,
                                  const char *stream_name, const void *ss, const void *map,
                                  const void *attr, int *error);
typedef void *(*fn_pa_context_set_default_sink)(void *c, const char *name, void *cb, void *userdata);
typedef void *(*fn_pa_context_move_sink_input_by_name)(void *c, uint32_t idx, const char *sink_name,
                                                       void *cb, void *userdata);

static pthread_once_t g_init_once = PTHREAD_ONCE_INIT;
static pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_state_mutex = PTHREAD_MUTEX_INITIALIZER;

static FILE *g_log_fp = NULL;
static bool g_log_init_done = false;
static char g_last_virtual_sink[128] = {0};

static fn_pa_context_load_module real_pa_context_load_module = NULL;
static fn_pa_proplist_gets real_pa_proplist_gets = NULL;
static fn_pa_simple_new real_pa_simple_new = NULL;
static fn_pa_context_set_default_sink real_pa_context_set_default_sink = NULL;
static fn_pa_context_move_sink_input_by_name real_pa_context_move_sink_input_by_name = NULL;

static void *resolve_sym(void *h, const char *name) {
    if (h) {
        void *s = dlvsym(h, name, "PULSE_0");
        if (s) return s;
        s = dlsym(h, name);
        if (s) return s;
    }
    return dlsym(RTLD_NEXT, name);
}

static void init_real_pulse_syms(void) {
    void *hpulse = dlopen("/usr/lib64/libpulse.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!hpulse) hpulse = dlopen("libpulse.so.0", RTLD_LAZY | RTLD_LOCAL);
    void *hsimple = dlopen("/usr/lib64/libpulse-simple.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!hsimple) hsimple = dlopen("libpulse-simple.so.0", RTLD_LAZY | RTLD_LOCAL);

    real_pa_context_load_module = (fn_pa_context_load_module)resolve_sym(hpulse, "pa_context_load_module");
    real_pa_proplist_gets = (fn_pa_proplist_gets)resolve_sym(hpulse, "pa_proplist_gets");
    real_pa_context_set_default_sink = (fn_pa_context_set_default_sink)resolve_sym(hpulse, "pa_context_set_default_sink");
    real_pa_context_move_sink_input_by_name =
        (fn_pa_context_move_sink_input_by_name)resolve_sym(hpulse, "pa_context_move_sink_input_by_name");
    real_pa_simple_new = (fn_pa_simple_new)resolve_sym(hsimple, "pa_simple_new");
}

static void audio_log(const char *fmt, ...) {
    pthread_mutex_lock(&g_log_mutex);
    if (!g_log_init_done) {
        g_log_init_done = true;
        const char *home = getenv("HOME");
        if (home && home[0]) {
            char dir1[512], dir2[544], path[576];
            snprintf(dir1, sizeof(dir1), "%s/.log", home);
            mkdir(dir1, 0750);
            snprintf(dir2, sizeof(dir2), "%s/com.huawei.ideashare", dir1);
            mkdir(dir2, 0750);
            snprintf(path, sizeof(path), "%s/audio_bridge.log", dir2);
            g_log_fp = fopen(path, "ae");
        }
    }

    if (g_log_fp) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        struct tm tm_buf;
        localtime_r(&ts.tv_sec, &tm_buf);
        char tbuf[32];
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tm_buf);

        char msg[1024];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(msg, sizeof(msg), fmt, ap);
        va_end(ap);

        fprintf(g_log_fp, "[%s.%03ld][pid:%d] %s\n", tbuf, ts.tv_nsec / 1000000L, (int)getpid(), msg);
        fflush(g_log_fp);
    }
    pthread_mutex_unlock(&g_log_mutex);
}

static bool extract_kv_token(const char *args, const char *key, char *dst, size_t dst_sz) {
    if (!args || !key || !dst || dst_sz == 0) return false;
    const char *p = strstr(args, key);
    if (!p) return false;
    p += strlen(key);
    if (*p == '"' || *p == '\'') {
        char q = *p++;
        size_t i = 0;
        while (*p && *p != q && i + 1 < dst_sz) dst[i++] = *p++;
        dst[i] = '\0';
        return i > 0;
    }
    size_t i = 0;
    while (*p && *p != ' ' && *p != '\t' && i + 1 < dst_sz) dst[i++] = *p++;
    dst[i] = '\0';
    return i > 0;
}

static bool sanitize_properties_arg(const char *argument, const char *prop_prefix,
                                    char *out, size_t out_sz, bool add_rate_channels) {
    const char *p = strstr(argument, prop_prefix);
    if (!p) {
        if (add_rate_channels && !strstr(argument, "rate=")) {
            snprintf(out, out_sz, "%s rate=48000 channels=2", argument);
            return true;
        }
        return false;
    }

    size_t prefix_len = (size_t)(p - argument) + strlen(prop_prefix);
    const char *val = argument + prefix_len;
    if (*val == '"' || *val == '\'') {
        if (add_rate_channels && !strstr(argument, "rate=")) {
            snprintf(out, out_sz, "%s rate=48000 channels=2", argument);
            return true;
        }
        return false;
    }

    const char *val_end = val;
    while (*val_end) {
        if (*val_end == ' ') {
            const char *eq = strchr(val_end + 1, '=');
            const char *sp = strchr(val_end + 1, ' ');
            if (eq && (!sp || eq < sp)) break;
        }
        val_end++;
    }

    size_t val_len = (size_t)(val_end - val);
    char clean_val[256];
    if (val_len >= sizeof(clean_val)) val_len = sizeof(clean_val) - 1;
    memcpy(clean_val, val, val_len);
    clean_val[val_len] = '\0';
    for (size_t i = 0; i < val_len; i++) {
        if (clean_val[i] == '"') clean_val[i] = '\'';
    }

    snprintf(out, out_sz, "%.*s\"%s\"%s%s",
             (int)prefix_len, argument,
             clean_val,
             val_end,
             (add_rate_channels && !strstr(argument, "rate=")) ? " rate=48000 channels=2" : "");
    return true;
}

__attribute__((visibility("default")))
int ideashare_fedora_pulsecommon_shim_version(void) {
    return 2;
}

__attribute__((visibility("default")))
void *pa_context_load_module(void *c, const char *name, const char *argument, void *cb, void *userdata) {
    pthread_once(&g_init_once, init_real_pulse_syms);
    if (!real_pa_context_load_module) return NULL;

    char rewritten[1024];
    const char *final_arg = argument;

    if (name && argument && strcmp(name, "module-null-sink") == 0 &&
        (strstr(argument, "IdeaShare") || strstr(argument, "IdeaSpeakerphone") || strstr(argument, "IdeaLoop"))) {
        char sname[128] = {0};
        if (extract_kv_token(argument, "sink_name=", sname, sizeof(sname))) {
            pthread_mutex_lock(&g_state_mutex);
            snprintf(g_last_virtual_sink, sizeof(g_last_virtual_sink), "%s", sname);
            pthread_mutex_unlock(&g_state_mutex);
        }
        if (sanitize_properties_arg(argument, "device.description=", rewritten, sizeof(rewritten), true)) {
            final_arg = rewritten;
        }
        audio_log("pa_context_load_module(%s, arg=[%s] -> [%s])", name, argument, final_arg);
    } else if (name && argument && strcmp(name, "module-virtual-source") == 0 &&
               (strstr(argument, "IdeaUltra") || strstr(argument, "IdeaShare"))) {
        if (sanitize_properties_arg(argument, "device.description=", rewritten, sizeof(rewritten), false)) {
            final_arg = rewritten;
        }
        audio_log("pa_context_load_module(%s, arg=[%s] -> [%s])", name, argument, final_arg);
    } else {
        audio_log("pa_context_load_module(%s, arg=[%s])",
                  name ? name : "(null)", argument ? argument : "(null)");
    }

    return real_pa_context_load_module(c, name, final_arg, cb, userdata);
}

static bool ci_contains(const char *hay, const char *needle) {
    if (!hay || !needle) return false;
    return strcasestr(hay, needle) != NULL;
}

__attribute__((visibility("default")))
const char *pa_proplist_gets(const void *p, const char *key) {
    pthread_once(&g_init_once, init_real_pulse_syms);
    if (!real_pa_proplist_gets) return NULL;

    const char *res = real_pa_proplist_gets(p, key);
    if (res && res[0] != '\0') return res;

    if (p && key && strcmp(key, "device.form_factor") == 0) {
        const char *env = getenv("IDEASHARE_ULTRASOUND_MIC_FIX");
        if (env && strcmp(env, "0") == 0) return res;

        const char *mclass = real_pa_proplist_gets(p, "media.class");
        const char *nname = real_pa_proplist_gets(p, "node.name");
        const char *dname = real_pa_proplist_gets(p, "device.name");
        const char *desc = real_pa_proplist_gets(p, "device.description");
        const char *pdesc = real_pa_proplist_gets(p, "device.profile.description");
        const char *prod = real_pa_proplist_gets(p, "device.product.name");
        const char *bus = real_pa_proplist_gets(p, "device.bus");
        const char *api = real_pa_proplist_gets(p, "device.api");
        const char *acard = real_pa_proplist_gets(p, "alsa.card");

        if (mclass && strstr(mclass, "Audio/Sink") != NULL && strstr(mclass, "Source") == NULL) {
            return res;
        }

        bool looks_like_alsa_source =
            (acard && acard[0] != '\0') ||
            (api && strcmp(api, "alsa") == 0) ||
            (mclass && strstr(mclass, "Audio/Source") != NULL) ||
            (nname && strncmp(nname, "alsa_input.", 11) == 0);

        if (looks_like_alsa_source) {
            bool is_excluded =
                ci_contains(nname, "monitor") || ci_contains(dname, "monitor") ||
                ci_contains(nname, "dummy") || ci_contains(nname, "virt") ||
                ci_contains(desc, "Monitor of") ||
                ci_contains(desc, "IdeaShare") || ci_contains(nname, "IdeaShare") ||
                ci_contains(desc, "IdeaLoop") || ci_contains(nname, "IdeaLoop") ||
                ci_contains(desc, "IdeaSpeakerphone") || ci_contains(nname, "IdeaSpeakerphone") ||
                ci_contains(desc, "IdeaUltra") || ci_contains(nname, "IdeaUltra") ||
                ci_contains(bus, "usb") || ci_contains(bus, "bluetooth") ||
                ci_contains(nname, "usb-") || ci_contains(nname, "bluez") ||
                ci_contains(dname, "usb-") || ci_contains(dname, "bluez") ||
                ci_contains(pdesc, "HDMI") || ci_contains(pdesc, "DisplayPort") ||
                ci_contains(desc, "HDMI") || ci_contains(desc, "DisplayPort");

            if (!is_excluded) {
                static pthread_mutex_t mic_log_mtx = PTHREAD_MUTEX_INITIALIZER;
                static int logged = 0;
                pthread_mutex_lock(&mic_log_mtx);
                if (logged < 8) {
                    logged++;
                    audio_log("Synthesizing device.form_factor=\"internal\" for ultrasonic mic "
                              "(alsa.card=%s bus=%s prod=%s prof=%s desc=%s)",
                              acard ? acard : "-", bus ? bus : "-", prod ? prod : "-",
                              pdesc ? pdesc : "-", desc ? desc : "-");
                }
                pthread_mutex_unlock(&mic_log_mtx);
                return "internal";
            }
        }
    }

    return res;
}

__attribute__((visibility("default")))
void *pa_context_set_default_sink(void *c, const char *name, void *cb, void *userdata) {
    pthread_once(&g_init_once, init_real_pulse_syms);
    audio_log("pa_context_set_default_sink(%s)", name ? name : "(null)");
    return real_pa_context_set_default_sink ? real_pa_context_set_default_sink(c, name, cb, userdata) : NULL;
}

__attribute__((visibility("default")))
void *pa_context_move_sink_input_by_name(void *c, uint32_t idx, const char *sink_name, void *cb, void *userdata) {
    pthread_once(&g_init_once, init_real_pulse_syms);
    audio_log("pa_context_move_sink_input_by_name(idx=%u -> %s)", idx, sink_name ? sink_name : "(null)");
    return real_pa_context_move_sink_input_by_name
               ? real_pa_context_move_sink_input_by_name(c, idx, sink_name, cb, userdata)
               : NULL;
}

__attribute__((visibility("default")))
void *pa_simple_new(const char *server, const char *name, int dir, const char *dev,
                    const char *stream_name, const void *ss, const void *map,
                    const void *attr, int *error) {
    pthread_once(&g_init_once, init_real_pulse_syms);
    if (!real_pa_simple_new) return NULL;

    int local_err = 0;
    int *ep = error ? error : &local_err;
    void *s = real_pa_simple_new(server, name, dir, dev, stream_name, ss, map, attr, ep);
    if (s) {
        audio_log("pa_simple_new(name=%s dir=%d dev=%s stream=%s) -> OK",
                  name ? name : "?", dir, dev ? dev : "(default)", stream_name ? stream_name : "?");
        return s;
    }

    audio_log("pa_simple_new(name=%s dir=%d dev=%s stream=%s) -> FAILED err=%d",
              name ? name : "?", dir, dev ? dev : "(default)", stream_name ? stream_name : "?", *ep);

    if (dir == PA_STREAM_RECORD && dev &&
        (strstr(dev, "alsa_input.") != NULL || strstr(dev, "IdeaUltra") != NULL)) {
        return s;
    }

    if (dir == PA_STREAM_RECORD && dev &&
        (strstr(dev, ".monitor") || strstr(dev, "IdeaLoop") || strstr(dev, "IdeaShare") || strstr(dev, "IdeaSpeakerphone"))) {
        char alt[160] = {0};
        pthread_mutex_lock(&g_state_mutex);
        if (g_last_virtual_sink[0]) {
            snprintf(alt, sizeof(alt), "%s.monitor", g_last_virtual_sink);
        }
        pthread_mutex_unlock(&g_state_mutex);

        if (alt[0] && strcmp(alt, dev) != 0) {
            *ep = 0;
            s = real_pa_simple_new(server, name, dir, alt, stream_name, ss, map, attr, ep);
            audio_log("pa_simple_new fallback(%s) -> %s (err=%d)", alt, s ? "OK" : "FAIL", *ep);
            if (s) return s;
        }
        *ep = 0;
        s = real_pa_simple_new(server, name, dir, NULL, stream_name, ss, map, attr, ep);
        audio_log("pa_simple_new fallback(default) -> %s (err=%d)", s ? "OK" : "FAIL", *ep);
    }

    return s;
}
