#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    char appName[128];
    char appVersion[128];
} IdeaAppInfo;

typedef struct {
    char logPath[228];
    uint32_t logLevel;
    uint32_t enableLog;
} IdeaLogInfo;

typedef struct {
    uint32_t videoPolicy;
    uint32_t shareAudio;
    uint32_t reserved;
} IdeaSharePolicy;

typedef void (*IdeaShareKeyCallback)(uint32_t eventId, uint32_t param1, uint32_t param2, const void *data);

typedef int (*fn_IdeaShareKeyInitialize)(const IdeaAppInfo *appInfo, IdeaShareKeyCallback cb);
typedef int (*fn_IdeaShareKeyUnInitialize)(void);
typedef int (*fn_IdeaShareKeySetLog)(const IdeaLogInfo *logInfo);
typedef int (*fn_IdeaShareKeySetPolicy)(const IdeaSharePolicy *policy);
typedef int (*fn_IdeaShareKeySetDisplayScreen)(uint32_t screenType);
typedef int (*fn_IdeaShareKeyPauseSharing)(void);
typedef int (*fn_IdeaShareKeyResumeSharing)(void);
typedef int (*fn_IdeaShareKeyStopPlay)(void);
typedef int (*fn_IdeaShareKeyGetShareStatus)(uint32_t *statusOut);

typedef struct libusb_context libusb_context;
typedef struct libusb_device_handle libusb_device_handle;
typedef int (*fn_libusb_init)(libusb_context **);
typedef void (*fn_libusb_exit)(libusb_context *);
typedef libusb_device_handle *(*fn_libusb_open_device_with_vid_pid)(libusb_context *, uint16_t, uint16_t);
typedef void (*fn_libusb_close)(libusb_device_handle *);

typedef enum {
    USB_STATE_ABSENT = 0,
    USB_STATE_NO_PERMISSION = 1,
    USB_STATE_OK = 2
} usb_key_state_t;

typedef struct {
    usb_key_state_t state;
    int busnum;
    int devnum;
    int err_no;
    bool has_hid_iface;
    char sysfs_name[256];
    char manufacturer[96];
    char product[96];
} usb_key_probe_t;

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_exit_sig = 0;
static volatile sig_atomic_t g_sig_count = 0;
static volatile sig_atomic_t g_is_sharing = 0;

static bool g_notify_enabled = true;
static bool g_share_audio_enabled = true;
static bool g_audio_route_enabled = true;

static pthread_mutex_t g_audio_mutex = PTHREAD_MUTEX_INITIALIZER;
static char g_saved_default_sink[256] = {0};
static bool g_sink_routed = false;

static pthread_mutex_t g_usb_mutex = PTHREAD_MUTEX_INITIALIZER;
static usb_key_probe_t g_last_usb_probe = { .state = USB_STATE_ABSENT };

static void handle_signal(int sig) {
    g_exit_sig = sig;
    g_running = 0;
    sig_atomic_t cnt = ++g_sig_count;
    if (cnt >= 2) {
        _exit(128 + sig);
    }
}

static void install_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

static void close_fds_from(int min_fd) {
    long max_fd = sysconf(_SC_OPEN_MAX);
    if (max_fd < 0 || max_fd > 4096) max_fd = 1024;
    for (int fd = min_fd; fd < (int)max_fd; fd++) {
        close(fd);
    }
}

static void send_desktop_notification(const char *title, const char *body) {
    if (!g_notify_enabled) return;
    if (access("/usr/bin/notify-send", X_OK) != 0) return;

    pid_t pid = fork();
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDWR | O_CLOEXEC);
        if (devnull >= 0) {
            dup2(devnull, 0);
            dup2(devnull, 1);
            dup2(devnull, 2);
            if (devnull > 2) close(devnull);
        }
        close_fds_from(3);
        execl("/usr/bin/notify-send", "notify-send",
              "-a", "IdeaShare Key",
              "-i", "com.huawei.ideashare",
              title, body, (char *)NULL);
        _exit(127);
    } else if (pid > 0) {
        int status = 0;
        waitpid(pid, &status, WNOHANG);
    }
}

static bool read_sysfs_line(const char *path, char *out, size_t out_sz) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    ssize_t n = read(fd, out, out_sz - 1);
    close(fd);
    if (n <= 0) return false;
    out[n] = '\0';
    size_t len = strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r' || out[len - 1] == ' ')) {
        out[--len] = '\0';
    }
    return len > 0;
}

static bool verify_libusb_open_12d1_f001(void) {
    void *h = dlopen("libusb-1.0.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!h) return true;
    fn_libusb_init u_init = (fn_libusb_init)dlsym(h, "libusb_init");
    fn_libusb_exit u_exit = (fn_libusb_exit)dlsym(h, "libusb_exit");
    fn_libusb_open_device_with_vid_pid u_open =
        (fn_libusb_open_device_with_vid_pid)dlsym(h, "libusb_open_device_with_vid_pid");
    fn_libusb_close u_close = (fn_libusb_close)dlsym(h, "libusb_close");

    bool ok = false;
    if (u_init && u_exit && u_open && u_close) {
        libusb_context *ctx = NULL;
        if (u_init(&ctx) == 0) {
            libusb_device_handle *dev = u_open(ctx, 0x12d1, 0xf001);
            if (dev) {
                ok = true;
                u_close(dev);
            }
            u_exit(ctx);
        }
    }
    dlclose(h);
    return ok;
}

static usb_key_probe_t probe_usb_key_in_dir(const char *sysfs_usb_dir, const char *dev_usb_dir, bool check_libusb) {
    usb_key_probe_t res;
    memset(&res, 0, sizeof(res));
    res.state = USB_STATE_ABSENT;

    DIR *d = opendir(sysfs_usb_dir);
    if (!d) return res;

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (ent->d_name[0] == '.') continue;
        if (strchr(ent->d_name, ':') != NULL) continue;

        char path[512], vid[32], pid[32];
        if (strlen(ent->d_name) > 200) continue;
        snprintf(path, sizeof(path), "%s/%s/idVendor", sysfs_usb_dir, ent->d_name);
        if (!read_sysfs_line(path, vid, sizeof(vid))) continue;
        snprintf(path, sizeof(path), "%s/%s/idProduct", sysfs_usb_dir, ent->d_name);
        if (!read_sysfs_line(path, pid, sizeof(pid))) continue;

        if (strcasecmp(vid, "12d1") != 0 || strcasecmp(pid, "f001") != 0) continue;

        snprintf(res.sysfs_name, sizeof(res.sysfs_name), "%s", ent->d_name);
        char devdir_path[512];
        snprintf(devdir_path, sizeof(devdir_path), "%s/%s", sysfs_usb_dir, ent->d_name);
        DIR *sub = opendir(devdir_path);
        if (sub) {
            struct dirent *sent;
            size_t prefix_len = strlen(ent->d_name);
            while ((sent = readdir(sub)) != NULL) {
                if (strncmp(sent->d_name, ent->d_name, prefix_len) == 0 &&
                    sent->d_name[prefix_len] == ':') {
                    char cls_path[1024], cls[16];
                    snprintf(cls_path, sizeof(cls_path), "%s/%s/bInterfaceClass", devdir_path, sent->d_name);
                    if (read_sysfs_line(cls_path, cls, sizeof(cls)) && strcmp(cls, "03") == 0) {
                        res.has_hid_iface = true;
                        break;
                    }
                }
            }
            closedir(sub);
        }

        char numbuf[32];
        snprintf(path, sizeof(path), "%s/%s/busnum", sysfs_usb_dir, ent->d_name);
        if (read_sysfs_line(path, numbuf, sizeof(numbuf))) res.busnum = atoi(numbuf);
        snprintf(path, sizeof(path), "%s/%s/devnum", sysfs_usb_dir, ent->d_name);
        if (read_sysfs_line(path, numbuf, sizeof(numbuf))) res.devnum = atoi(numbuf);
        snprintf(path, sizeof(path), "%s/%s/manufacturer", sysfs_usb_dir, ent->d_name);
        if (!read_sysfs_line(path, res.manufacturer, sizeof(res.manufacturer))) {
            snprintf(res.manufacturer, sizeof(res.manufacturer), "Huawei");
        }
        snprintf(path, sizeof(path), "%s/%s/product", sysfs_usb_dir, ent->d_name);
        if (!read_sysfs_line(path, res.product, sizeof(res.product))) {
            snprintf(res.product, sizeof(res.product), "IdeaShare Key");
        }

        if (dev_usb_dir && res.busnum > 0 && res.devnum > 0) {
            char devnode[256];
            snprintf(devnode, sizeof(devnode), "%s/%03d/%03d", dev_usb_dir, res.busnum, res.devnum);
            int ufd = open(devnode, O_RDWR | O_CLOEXEC);
            if (ufd >= 0) {
                close(ufd);
                res.state = (!check_libusb || verify_libusb_open_12d1_f001())
                                ? USB_STATE_OK
                                : USB_STATE_NO_PERMISSION;
            } else {
                res.err_no = errno;
                res.state = USB_STATE_NO_PERMISSION;
            }
        } else {
            res.state = USB_STATE_OK;
        }
        break;
    }

    closedir(d);
    return res;
}

static usb_key_probe_t probe_usb_key_device(bool check_libusb) {
    const char *sys_env = getenv("IDEASHARE_KEY_SYSFS_USB");
    const char *dev_env = getenv("IDEASHARE_KEY_DEV_USB");
    return probe_usb_key_in_dir(sys_env && sys_env[0] ? sys_env : "/sys/bus/usb/devices",
                                dev_env && dev_env[0] ? dev_env : "/dev/bus/usb",
                                check_libusb);
}

static void format_hhmmss(char *buf, size_t sz) {
    time_t now = time(NULL);
    struct tm tm_buf;
    localtime_r(&now, &tm_buf);
    strftime(buf, sz, "%H:%M:%S", &tm_buf);
}

static void print_usb_probe_status(const usb_key_probe_t *p, bool is_hotplug_event) {
    char tbuf[16];
    format_hhmmss(tbuf, sizeof(tbuf));

    if (p->state == USB_STATE_OK) {
        fprintf(stdout,
                "[%s] [IdeaShareKey][USB] Detected %s %s (12d1:f001) at bus %03d dev %03d [HID=%s] - access OK!\n",
                tbuf, p->manufacturer, p->product, p->busnum, p->devnum,
                p->has_hid_iface ? "yes" : "no");
        if (is_hotplug_event) {
            send_desktop_notification("IdeaShare Key", "Llave USB IdeaShare conectada y lista para proyectar.");
        }
    } else if (p->state == USB_STATE_NO_PERMISSION) {
        fprintf(stdout,
                "[%s] [IdeaShareKey][USB] Detected 12d1:f001 at bus %03d dev %03d (%s) WITHOUT read/write permission (%s)!\n"
                "                          Run: sudo ideashare-diag --fix-firewall  or replug after installing 99-huawei-ideashare.rules\n",
                tbuf, p->busnum, p->devnum, p->product,
                p->err_no ? strerror(p->err_no) : "EACCES");
        if (is_hotplug_event) {
            send_desktop_notification("IdeaShare Key", "Llave USB detectada sin permisos en /dev/bus/usb.");
        }
    } else {
        if (is_hotplug_event) {
            fprintf(stdout,
                    "[%s] [IdeaShareKey][USB] Huawei IdeaShare Key (12d1:f001) unplugged (waiting for dongle...)\n",
                    tbuf);
            send_desktop_notification("IdeaShare Key", "Llave USB IdeaShare desconectada.");
        } else {
            fprintf(stdout,
                    "[%s] [IdeaShareKey][USB] Huawei IdeaShare Key (12d1:f001) NOT connected (waiting for hotplug...)\n",
                    tbuf);
        }
    }
    fflush(stdout);
}

static void *usb_hotplug_monitor_thread(void *arg) {
    (void)arg;
    while (g_running) {
        usleep(500000);
        if (!g_running) break;

        usb_key_probe_t cur = probe_usb_key_device(false);
        pthread_mutex_lock(&g_usb_mutex);
        bool changed = (cur.state != g_last_usb_probe.state) ||
                       (cur.state != USB_STATE_ABSENT &&
                        (cur.busnum != g_last_usb_probe.busnum || cur.devnum != g_last_usb_probe.devnum));
        if (changed) {
            g_last_usb_probe = cur;
        }
        pthread_mutex_unlock(&g_usb_mutex);

        if (changed) {
            print_usb_probe_status(&cur, true);
        }
    }
    return NULL;
}

static int run_pactl_capture(char *const argv[], char *out, size_t out_sz) {
    if (access("/usr/bin/pactl", X_OK) != 0) return -1;
    int pfd[2] = {-1, -1};
    if (out && out_sz > 0) {
        if (pipe2(pfd, O_CLOEXEC) != 0) return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        if (pfd[0] >= 0) { close(pfd[0]); close(pfd[1]); }
        return -1;
    }
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDWR | O_CLOEXEC);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            if (pfd[1] >= 0) {
                dup2(pfd[1], STDOUT_FILENO);
            } else {
                dup2(devnull, STDOUT_FILENO);
            }
            dup2(devnull, STDERR_FILENO);
            if (devnull > 2) close(devnull);
        }
        if (pfd[0] >= 0) close(pfd[0]);
        if (pfd[1] >= 0) close(pfd[1]);
        close_fds_from(3);
        execv("/usr/bin/pactl", argv);
        _exit(127);
    }

    if (pfd[1] >= 0) close(pfd[1]);
    if (out && out_sz > 0) {
        size_t total = 0;
        ssize_t n;
        while (total + 1 < out_sz && (n = read(pfd[0], out + total, out_sz - 1 - total)) > 0) {
            total += (size_t)n;
        }
        out[total] = '\0';
        close(pfd[0]);
    }

    int status = 0;
    while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static bool find_key_virtual_sink(char *sink_out, size_t sink_sz) {
    char buf[4096];
    char *const argv[] = { "pactl", "list", "short", "sinks", NULL };
    if (run_pactl_capture(argv, buf, sizeof(buf)) != 0) return false;

    const char *candidates[] = { "IdeaSpeakerphone_Key", "IdeaShare", "IdeaLoop.speaker" };
    for (size_t c = 0; c < sizeof(candidates) / sizeof(candidates[0]); c++) {
        char *copy = strdup(buf);
        if (!copy) return false;
        char *saveptr = NULL;
        for (char *line = strtok_r(copy, "\n", &saveptr); line; line = strtok_r(NULL, "\n", &saveptr)) {
            char *t1 = strchr(line, '\t');
            if (!t1) continue;
            char *name = t1 + 1;
            char *t2 = strchr(name, '\t');
            if (t2) *t2 = '\0';
            if (strstr(name, candidates[c]) != NULL) {
                snprintf(sink_out, sink_sz, "%s", name);
                free(copy);
                return true;
            }
        }
        free(copy);
    }
    return false;
}

static void move_all_sink_inputs_to(const char *target_sink) {
    char buf[8192];
    char *const argv[] = { "pactl", "list", "short", "sink-inputs", NULL };
    if (run_pactl_capture(argv, buf, sizeof(buf)) != 0) return;

    char *saveptr = NULL;
    for (char *line = strtok_r(buf, "\n", &saveptr); line; line = strtok_r(NULL, "\n", &saveptr)) {
        char *t1 = strchr(line, '\t');
        if (!t1) continue;
        *t1 = '\0';
        const char *idx = line;
        if (idx[0] == '\0') continue;
        char *const mv_argv[] = { "pactl", "move-sink-input", (char *)idx, (char *)target_sink, NULL };
        run_pactl_capture(mv_argv, NULL, 0);
    }
}

static void route_audio_for_key_share(bool enable) {
    if (!g_audio_route_enabled) return;

    pthread_mutex_lock(&g_audio_mutex);
    if (enable) {
        if (!g_share_audio_enabled) {
            pthread_mutex_unlock(&g_audio_mutex);
            return;
        }
        char key_sink[256] = {0};
        if (!find_key_virtual_sink(key_sink, sizeof(key_sink))) {
            pthread_mutex_unlock(&g_audio_mutex);
            return;
        }

        char cur_default[256] = {0};
        char *const get_argv[] = { "pactl", "get-default-sink", NULL };
        if (run_pactl_capture(get_argv, cur_default, sizeof(cur_default)) == 0) {
            size_t len = strlen(cur_default);
            while (len > 0 && (cur_default[len - 1] == '\n' || cur_default[len - 1] == '\r')) {
                cur_default[--len] = '\0';
            }
        }

        if (cur_default[0] != '\0' && strcmp(cur_default, key_sink) != 0 &&
            strstr(cur_default, "IdeaShare") == NULL && strstr(cur_default, "IdeaSpeakerphone") == NULL) {
            snprintf(g_saved_default_sink, sizeof(g_saved_default_sink), "%s", cur_default);
        }

        char *const set_argv[] = { "pactl", "set-default-sink", key_sink, NULL };
        if (run_pactl_capture(set_argv, NULL, 0) == 0) {
            g_sink_routed = true;
            move_all_sink_inputs_to(key_sink);
            fprintf(stdout, "[IdeaShareKey] PipeWire audio routed -> %s (saved previous: %s)\n",
                    key_sink, g_saved_default_sink[0] ? g_saved_default_sink : "<none>");
            fflush(stdout);
        }
    } else if (g_sink_routed) {
        if (g_saved_default_sink[0] != '\0') {
            char *const set_argv[] = { "pactl", "set-default-sink", g_saved_default_sink, NULL };
            run_pactl_capture(set_argv, NULL, 0);
            move_all_sink_inputs_to(g_saved_default_sink);
            fprintf(stdout, "[IdeaShareKey] Restored PipeWire default sink -> %s\n", g_saved_default_sink);
            fflush(stdout);
        }
        g_sink_routed = false;
    }
    pthread_mutex_unlock(&g_audio_mutex);
}

static void on_key_event(uint32_t eventId, uint32_t param1, uint32_t param2, const void *data) {
    (void)data;
    const char *desc = "Event";
    switch (eventId) {
        case 0:
            if (param1 == 300 || param2 == 300) {
                desc = "IdeaShare Key is unpaired. Pair it with an IdeaHub endpoint first.";
                send_desktop_notification("IdeaShare Key", "Llave no emparejada. Empareje la llave en el IdeaHub.");
            } else if (param1 == 301) {
                g_is_sharing = 0;
                route_audio_for_key_share(false);
                desc = "Media/encoder negotiation failed (error 301)";
                send_desktop_notification("IdeaShare Key", "Error al iniciar la captura/codificacion de video (301).");
            } else {
                desc = "Error / Status notification";
            }
            break;
        case 1:
            desc = "IdeaShare Key connected to endpoint (press Key button to project)";
            send_desktop_notification("IdeaShare Key", "Conectado al IdeaHub. Presione el boton de la llave para proyectar.");
            break;
        case 3:
            g_is_sharing = 0;
            route_audio_for_key_share(false);
            desc = "Disconnected from endpoint";
            break;
        case 4:
            g_is_sharing = 1;
            route_audio_for_key_share(true);
            desc = "Projection playback active";
            break;
        case 5:
            g_is_sharing = 0;
            route_audio_for_key_share(false);
            desc = "Projection stopped";
            send_desktop_notification("IdeaShare Key", "Proyeccion detenida.");
            break;
        case 14:
            g_is_sharing = 0;
            route_audio_for_key_share(false);
            desc = "Connection closed";
            break;
        case 17:
            desc = "Reconnecting to endpoint";
            break;
        case 20:
            desc = "Share status update";
            break;
        case 22:
            desc = "Encoder info updated";
            break;
        case 23:
            desc = "Remote mouse feature";
            break;
        case 29:
            desc = "DataProjection engine initialized";
            break;
        case 34:
            desc = "Remote mouse style update";
            break;
        case 101:
            g_is_sharing = 1;
            route_audio_for_key_share(true);
            desc = "Key button pressed - starting projection";
            send_desktop_notification("IdeaShare Key", "Iniciando proyeccion (seleccione pantalla si GNOME lo solicita).");
            break;
        case 102:
            desc = "IdeaShare Key connecting to endpoint";
            break;
        case 103:
            desc = "Key diagnostics finished";
            break;
        default:
            break;
    }
    fprintf(stdout, "[IdeaShareKey] Callback event=%u param1=%u param2=%u (%s)\n",
            eventId, param1, param2, desc);
    fflush(stdout);
}

static void ensure_dir(const char *path) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);
}

static void print_usage(const char *argv0) {
    printf("IdeaShare Key for Fedora (Huawei 12d1:f001 USB Transmitter)\n\n"
           "Usage: %s [options]\n"
           "  --daemon            Run non-interactively (for background / desktop launcher)\n"
           "  --no-audio          Disable PC audio sharing\n"
           "  --no-audio-route    Disable automatic PipeWire default-sink routing\n"
           "  --fluency           Prefer fluency over clarity video policy\n"
           "  --verbose           Enable verbose SDK logging (logLevel=3)\n"
           "  --log-level <0..4>  Set SDK log level (default: 1 = ERROR only)\n"
           "  --no-notify         Disable desktop notifications\n"
           "  --full-uninit       Run SDK UnInitialize+dlclose on exit (debug only)\n"
           "  --check-usb         Check USB dongle presence/permissions and exit\n"
           "  --help              Show this help\n",
           argv0);
}

int main(int argc, char **argv) {
    bool daemon_mode = false;
    bool share_audio = true;
    uint32_t video_policy = 0;
    bool check_only = false;
    bool full_uninit = false;
    uint32_t log_level = 1;

    const char *env_ll = getenv("IDEASHARE_KEY_LOG_LEVEL");
    if (env_ll && env_ll[0] >= '0' && env_ll[0] <= '4' && env_ll[1] == '\0') {
        log_level = (uint32_t)(env_ll[0] - '0');
    }
    const char *env_route = getenv("IDEASHARE_KEY_AUDIO_ROUTE");
    if (env_route && strcmp(env_route, "0") == 0) {
        g_audio_route_enabled = false;
    }

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--daemon") == 0) daemon_mode = true;
        else if (strcmp(argv[i], "--no-audio") == 0) { share_audio = false; g_audio_route_enabled = false; }
        else if (strcmp(argv[i], "--no-audio-route") == 0) g_audio_route_enabled = false;
        else if (strcmp(argv[i], "--fluency") == 0) video_policy = 1;
        else if (strcmp(argv[i], "--verbose") == 0) log_level = 3;
        else if (strcmp(argv[i], "--log-level") == 0 && i + 1 < argc) {
            int lv = atoi(argv[++i]);
            if (lv >= 0 && lv <= 4) log_level = (uint32_t)lv;
        }
        else if (strcmp(argv[i], "--no-notify") == 0) g_notify_enabled = false;
        else if (strcmp(argv[i], "--full-uninit") == 0) full_uninit = true;
        else if (strcmp(argv[i], "--check-usb") == 0) check_only = true;
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
    }
    g_share_audio_enabled = share_audio;

    if (check_only) {
        usb_key_probe_t p = probe_usb_key_device(true);
        print_usb_probe_status(&p, false);
        return (p.state == USB_STATE_OK) ? 0 : 1;
    }

    install_signal_handlers();

    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    char log_base[200], log_dir[220];
    snprintf(log_base, sizeof(log_base), "%s/.log/com.huawei.ideashare", home);
    snprintf(log_dir, sizeof(log_dir), "%s/key", log_base);
    ensure_dir(log_dir);

    fprintf(stdout, "============================================================\n");
    fprintf(stdout, "  Huawei IdeaShare Key - Fedora Port (USB HID 12d1:f001)\n");
    fprintf(stdout, "  Session: %s | Wayland PipeWire Bridge: %s | SDK LogLevel: %u\n",
            getenv("XDG_SESSION_TYPE") ? getenv("XDG_SESSION_TYPE") : "unknown",
            (getenv("IDEASHARE_WAYLAND_CAPTURE") && strcmp(getenv("IDEASHARE_WAYLAND_CAPTURE"), "0") == 0)
                ? "disabled" : "auto",
            log_level);
    fprintf(stdout, "  Logs: %s/{key,wayland_capture.log,audio_bridge.log,telemetry.log}\n", log_base);
    fprintf(stdout, "============================================================\n");
    fflush(stdout);

    usb_key_probe_t init_probe = probe_usb_key_device(true);
    pthread_mutex_lock(&g_usb_mutex);
    g_last_usb_probe = init_probe;
    pthread_mutex_unlock(&g_usb_mutex);
    print_usb_probe_status(&init_probe, false);

    void *sdk = dlopen("libideashare_data_projection_client.so", RTLD_NOW | RTLD_GLOBAL);
    if (!sdk) {
        fprintf(stderr, "[IdeaShareKey] ERROR: Cannot load libideashare_data_projection_client.so: %s\n", dlerror());
        return 1;
    }

    fn_IdeaShareKeyInitialize fn_init = (fn_IdeaShareKeyInitialize)dlsym(sdk, "IdeaShareKeyInitialize");
    fn_IdeaShareKeyUnInitialize fn_uninit = (fn_IdeaShareKeyUnInitialize)dlsym(sdk, "IdeaShareKeyUnInitialize");
    fn_IdeaShareKeySetLog fn_setlog = (fn_IdeaShareKeySetLog)dlsym(sdk, "IdeaShareKeySetLog");
    fn_IdeaShareKeySetPolicy fn_setpolicy = (fn_IdeaShareKeySetPolicy)dlsym(sdk, "IdeaShareKeySetPolicy");
    fn_IdeaShareKeyPauseSharing fn_pause = (fn_IdeaShareKeyPauseSharing)dlsym(sdk, "IdeaShareKeyPauseSharing");
    fn_IdeaShareKeyResumeSharing fn_resume = (fn_IdeaShareKeyResumeSharing)dlsym(sdk, "IdeaShareKeyResumeSharing");
    fn_IdeaShareKeyStopPlay fn_stop = (fn_IdeaShareKeyStopPlay)dlsym(sdk, "IdeaShareKeyStopPlay");
    fn_IdeaShareKeyGetShareStatus fn_status = (fn_IdeaShareKeyGetShareStatus)dlsym(sdk, "IdeaShareKeyGetShareStatus");

    if (!fn_init || !fn_uninit) {
        fprintf(stderr, "[IdeaShareKey] ERROR: IdeaShareKeyInitialize / IdeaShareKeyUnInitialize not found in SDK\n");
        dlclose(sdk);
        return 1;
    }

    if (fn_setlog) {
        IdeaLogInfo log_info;
        memset(&log_info, 0, sizeof(log_info));
        snprintf(log_info.logPath, sizeof(log_info.logPath), "%s", log_dir);
        log_info.logLevel = log_level;
        log_info.enableLog = 1;
        fn_setlog(&log_info);
    }

    IdeaAppInfo app_info;
    memset(&app_info, 0, sizeof(app_info));
    snprintf(app_info.appName, sizeof(app_info.appName), "IdeaShareKey");
    snprintf(app_info.appVersion, sizeof(app_info.appVersion), "7.06.1.03-fedora");

    fprintf(stdout, "[IdeaShareKey] Initializing Huawei IdeaShare Key engine...\n");
    fflush(stdout);

    int rc = fn_init(&app_info, on_key_event);
    if (rc != 0) {
        fprintf(stderr, "[IdeaShareKey] ERROR: IdeaShareKeyInitialize returned %d\n", rc);
        _exit(1);
    }

    install_signal_handlers();

    if (fn_setpolicy) {
        IdeaSharePolicy pol;
        memset(&pol, 0, sizeof(pol));
        pol.videoPolicy = video_policy;
        pol.shareAudio = share_audio ? 1 : 0;
        fn_setpolicy(&pol);
    }

    pthread_t hotplug_tid;
    bool hotplug_started = (pthread_create(&hotplug_tid, NULL, usb_hotplug_monitor_thread, NULL) == 0);

    fprintf(stdout, "[IdeaShareKey] Ready! USB hotplug monitor active (12d1:f001). Press Key button when connected.\n");
    if (init_probe.state == USB_STATE_OK) {
        send_desktop_notification("IdeaShare Key", "Servicio listo con llave USB conectada.");
    }

    if (!daemon_mode && isatty(STDIN_FILENO)) {
        fprintf(stdout, "Interactive commands: [p]ause, [r]esume, [s]top, [a]udio toggle, [i]nfo, [q]uit\n");
        fflush(stdout);
        while (g_running) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(STDIN_FILENO, &rfds);
            struct timeval tv = { .tv_sec = 0, .tv_usec = 500000 };
            int sel = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);
            if (sel < 0 && errno == EINTR) {
                continue;
            }
            if (sel > 0 && FD_ISSET(STDIN_FILENO, &rfds)) {
                int c = getchar();
                if (c == EOF || c == 'q' || c == 'Q') {
                    g_running = 0;
                } else if (c == 'p' && fn_pause) {
                    printf("[IdeaShareKey] PauseSharing -> %d\n", fn_pause());
                } else if (c == 'r' && fn_resume) {
                    printf("[IdeaShareKey] ResumeSharing -> %d\n", fn_resume());
                } else if (c == 's' && fn_stop) {
                    g_is_sharing = 0;
                    route_audio_for_key_share(false);
                    printf("[IdeaShareKey] StopPlay -> %d\n", fn_stop());
                } else if (c == 'a' && fn_setpolicy) {
                    share_audio = !share_audio;
                    g_share_audio_enabled = share_audio;
                    route_audio_for_key_share(share_audio && g_is_sharing);
                    IdeaSharePolicy pol = { video_policy, share_audio ? 1u : 0u, 0u };
                    printf("[IdeaShareKey] ShareAudio=%d -> %d\n", share_audio, fn_setpolicy(&pol));
                } else if (c == 'i') {
                    usb_key_probe_t p = probe_usb_key_device(false);
                    print_usb_probe_status(&p, false);
                    if (fn_status) {
                        uint32_t st = 0;
                        int sr = fn_status(&st);
                        printf("[IdeaShareKey] ShareStatus=%u (ret=%d) sharing=%d\n", st, sr, (int)g_is_sharing);
                    }
                }
                fflush(stdout);
            }
        }
    } else {
        while (g_running) {
            sleep(1);
        }
    }

    if (hotplug_started) {
        pthread_join(hotplug_tid, NULL);
    }

    if (g_exit_sig) {
        fprintf(stdout, "\n[IdeaShareKey] Signal %d received, shutting down cleanly...\n", (int)g_exit_sig);
    } else {
        fprintf(stdout, "[IdeaShareKey] Shutting down cleanly...\n");
    }
    fflush(stdout);

    route_audio_for_key_share(false);

    if (g_is_sharing && fn_stop) {
        fn_stop();
        usleep(150000);
    }

    if (full_uninit) {
        fn_uninit();
        dlclose(sdk);
        return 0;
    }

    fflush(NULL);
    _exit(0);
}
