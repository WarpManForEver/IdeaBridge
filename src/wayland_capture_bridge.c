#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

struct ideashare_dma_buf_sync {
    uint64_t flags;
};
#define DMA_BUF_SYNC_READ       (1ULL << 0)
#define DMA_BUF_SYNC_START      (0ULL << 2)
#define DMA_BUF_SYNC_END        (1ULL << 2)
#define DMA_BUF_IOCTL_SYNC      _IOW('b', 0, struct ideashare_dma_buf_sync)

typedef unsigned long XID;
typedef XID Drawable;
typedef XID Window;
typedef int Bool;
typedef void Display;
typedef void Visual;

typedef struct _XImage {
    int width, height;
    int xoffset;
    int format;
    char *data;
    int byte_order;
    int bitmap_unit;
    int bitmap_bit_order;
    int bitmap_pad;
    int depth;
    int bytes_per_line;
    int bits_per_pixel;
    unsigned long red_mask;
    unsigned long green_mask;
    unsigned long blue_mask;
    void *obdata;
} XImage;

typedef Bool (*fn_XShmGetImage)(Display *, Drawable, XImage *, int, int, unsigned long);
typedef XImage *(*fn_XGetImage)(Display *, Drawable, int, int, unsigned int, unsigned int, unsigned long, int);
typedef Bool (*fn_XShmDetach)(Display *, void *);
typedef int (*fn_XCloseDisplay)(Display *);
typedef Window (*fn_XDefaultRootWindow)(Display *);
typedef int (*fn_XDefaultScreen)(Display *);
typedef int (*fn_XScreenCount)(Display *);
typedef Window (*fn_XRootWindow)(Display *, int);
typedef Visual *(*fn_XDefaultVisual)(Display *, int);
typedef int (*fn_XDefaultDepth)(Display *, int);
typedef XImage *(*fn_XCreateImage)(Display *, Visual *, unsigned int, int, int, char *, unsigned int, unsigned int, int, int);

#define DBUS_BUS_SESSION            0
#define DBUS_TYPE_INVALID           ((int)'\0')
#define DBUS_TYPE_BOOLEAN           ((int)'b')
#define DBUS_TYPE_UINT32            ((int)'u')
#define DBUS_TYPE_STRING            ((int)'s')
#define DBUS_TYPE_OBJECT_PATH       ((int)'o')
#define DBUS_TYPE_ARRAY             ((int)'a')
#define DBUS_TYPE_VARIANT           ((int)'v')
#define DBUS_TYPE_STRUCT            ((int)'r')
#define DBUS_TYPE_DICT_ENTRY        ((int)'e')
#define DBUS_TYPE_UNIX_FD           ((int)'h')

typedef uint32_t dbus_bool_t;
typedef struct {
    const char *name;
    const char *message;
    unsigned int dummy[16];
} DBusErrorBuf;
typedef struct { char opaque[256]; } DBusIterBuf;
typedef void DBusConnection;
typedef void DBusMessage;

typedef void (*fn_dbus_error_init)(DBusErrorBuf *);
typedef void (*fn_dbus_error_free)(DBusErrorBuf *);
typedef dbus_bool_t (*fn_dbus_error_is_set)(const DBusErrorBuf *);
typedef DBusConnection *(*fn_dbus_bus_get_private)(int, DBusErrorBuf *);
typedef DBusConnection *(*fn_dbus_connection_open_private)(const char *, DBusErrorBuf *);
typedef dbus_bool_t (*fn_dbus_bus_register)(DBusConnection *, DBusErrorBuf *);
typedef void (*fn_dbus_connection_close)(DBusConnection *);
typedef void (*fn_dbus_connection_unref)(DBusConnection *);
typedef const char *(*fn_dbus_bus_get_unique_name)(DBusConnection *);
typedef void (*fn_dbus_bus_add_match)(DBusConnection *, const char *, DBusErrorBuf *);
typedef DBusMessage *(*fn_dbus_message_new_method_call)(const char *, const char *, const char *, const char *);
typedef void (*fn_dbus_message_unref)(DBusMessage *);
typedef void (*fn_dbus_message_iter_init_append)(DBusMessage *, DBusIterBuf *);
typedef dbus_bool_t (*fn_dbus_message_iter_append_basic)(DBusIterBuf *, int, const void *);
typedef dbus_bool_t (*fn_dbus_message_iter_open_container)(DBusIterBuf *, int, const char *, DBusIterBuf *);
typedef dbus_bool_t (*fn_dbus_message_iter_close_container)(DBusIterBuf *, DBusIterBuf *);
typedef DBusMessage *(*fn_dbus_connection_send_with_reply_and_block)(DBusConnection *, DBusMessage *, int, DBusErrorBuf *);
typedef dbus_bool_t (*fn_dbus_connection_read_write)(DBusConnection *, int);
typedef DBusMessage *(*fn_dbus_connection_pop_message)(DBusConnection *);
typedef dbus_bool_t (*fn_dbus_message_is_signal)(DBusMessage *, const char *, const char *);
typedef const char *(*fn_dbus_message_get_path)(DBusMessage *);
typedef dbus_bool_t (*fn_dbus_message_iter_init)(DBusMessage *, DBusIterBuf *);
typedef int (*fn_dbus_message_iter_get_arg_type)(DBusIterBuf *);
typedef void (*fn_dbus_message_iter_get_basic)(DBusIterBuf *, void *);
typedef void (*fn_dbus_message_iter_recurse)(DBusIterBuf *, DBusIterBuf *);
typedef dbus_bool_t (*fn_dbus_message_iter_next)(DBusIterBuf *);

struct dbus_api {
    void *handle;
    fn_dbus_error_init error_init;
    fn_dbus_error_free error_free;
    fn_dbus_error_is_set error_is_set;
    fn_dbus_bus_get_private bus_get_private;
    fn_dbus_connection_open_private connection_open_private;
    fn_dbus_bus_register bus_register;
    fn_dbus_connection_close connection_close;
    fn_dbus_connection_unref connection_unref;
    fn_dbus_bus_get_unique_name bus_get_unique_name;
    fn_dbus_bus_add_match bus_add_match;
    fn_dbus_message_new_method_call message_new_method_call;
    fn_dbus_message_unref message_unref;
    fn_dbus_message_iter_init_append iter_init_append;
    fn_dbus_message_iter_append_basic iter_append_basic;
    fn_dbus_message_iter_open_container iter_open_container;
    fn_dbus_message_iter_close_container iter_close_container;
    fn_dbus_connection_send_with_reply_and_block send_with_reply_and_block;
    fn_dbus_connection_read_write read_write;
    fn_dbus_connection_pop_message pop_message;
    fn_dbus_message_is_signal message_is_signal;
    fn_dbus_message_get_path message_get_path;
    fn_dbus_message_iter_init iter_init;
    fn_dbus_message_iter_get_arg_type iter_get_arg_type;
    fn_dbus_message_iter_get_basic iter_get_basic;
    fn_dbus_message_iter_recurse iter_recurse;
    fn_dbus_message_iter_next iter_next;
};

#define PW_DIRECTION_INPUT          0
#define PW_STREAM_FLAG_AUTOCONNECT  (1 << 0)
#define PW_STREAM_FLAG_MAP_BUFFERS  (1 << 2)
#define PW_VERSION_STREAM_EVENTS    2

#define SPA_TYPE_None               1
#define SPA_TYPE_Id                 3
#define SPA_TYPE_Int                4
#define SPA_TYPE_Rectangle          10
#define SPA_TYPE_Fraction           11
#define SPA_TYPE_Object             15
#define SPA_TYPE_Choice             19

#define SPA_CHOICE_None             0
#define SPA_CHOICE_Range            1
#define SPA_CHOICE_Enum             3
#define SPA_CHOICE_Flags            4

#define SPA_TYPE_OBJECT_Format          0x40003
#define SPA_TYPE_OBJECT_ParamBuffers    0x40004

#define SPA_PARAM_EnumFormat            3
#define SPA_PARAM_Format                4
#define SPA_PARAM_Buffers               5

#define SPA_PARAM_BUFFERS_buffers       1
#define SPA_PARAM_BUFFERS_blocks        2
#define SPA_PARAM_BUFFERS_size          3
#define SPA_PARAM_BUFFERS_stride        4
#define SPA_PARAM_BUFFERS_align         5
#define SPA_PARAM_BUFFERS_dataType      6

#define SPA_FORMAT_mediaType            1
#define SPA_FORMAT_mediaSubtype         2
#define SPA_FORMAT_VIDEO_format         0x20001
#define SPA_FORMAT_VIDEO_size           0x20003
#define SPA_FORMAT_VIDEO_framerate      0x20004
#define SPA_FORMAT_VIDEO_maxFramerate   0x20005

#define SPA_MEDIA_TYPE_video            2
#define SPA_MEDIA_SUBTYPE_raw           1

#define SPA_VIDEO_FORMAT_RGBx           7
#define SPA_VIDEO_FORMAT_BGRx           8
#define SPA_VIDEO_FORMAT_RGBA           11
#define SPA_VIDEO_FORMAT_BGRA           12

#define SPA_DATA_MemPtr                 1
#define SPA_DATA_MemFd                  2
#define SPA_DATA_DmaBuf                 3

struct spa_list {
    struct spa_list *next;
    struct spa_list *prev;
};

struct spa_callbacks {
    const void *funcs;
    void *data;
};

struct spa_hook {
    struct spa_list link;
    struct spa_callbacks cb;
    void (*removed)(struct spa_hook *hook);
    void *priv;
};

struct spa_pod {
    uint32_t size;
    uint32_t type;
};

struct spa_rectangle {
    uint32_t width;
    uint32_t height;
};

struct spa_fraction {
    uint32_t num;
    uint32_t denom;
};

struct spa_chunk {
    uint32_t offset;
    uint32_t size;
    int32_t stride;
    int32_t flags;
};

struct spa_data {
    uint32_t type;
    uint32_t flags;
    int64_t fd;
    uint32_t mapoffset;
    uint32_t maxsize;
    void *data;
    struct spa_chunk *chunk;
};

struct spa_buffer {
    uint32_t n_metas;
    uint32_t n_datas;
    void *metas;
    struct spa_data *datas;
};

struct pw_buffer {
    struct spa_buffer *buffer;
    void *user_data;
    uint64_t size;
    uint64_t requested;
    uint64_t time;
};

struct pw_stream_events {
    uint32_t version;
    void (*destroy)(void *data);
    void (*state_changed)(void *data, int old_state, int state, const char *error);
    void (*control_info)(void *data, uint32_t id, const void *control);
    void (*io_changed)(void *data, uint32_t id, void *area, uint32_t size);
    void (*param_changed)(void *data, uint32_t id, const struct spa_pod *param);
    void (*add_buffer)(void *data, struct pw_buffer *buffer);
    void (*remove_buffer)(void *data, struct pw_buffer *buffer);
    void (*process)(void *data);
    void (*drained)(void *data);
    void (*command)(void *data, const void *command);
    void (*trigger_done)(void *data);
};

typedef void pw_thread_loop;
typedef void pw_loop;
typedef void pw_context;
typedef void pw_core;
typedef void pw_properties;
typedef void pw_stream;

typedef void (*fn_pw_init)(int *, char ***);
typedef pw_thread_loop *(*fn_pw_thread_loop_new)(const char *, const void *);
typedef void (*fn_pw_thread_loop_destroy)(pw_thread_loop *);
typedef int (*fn_pw_thread_loop_start)(pw_thread_loop *);
typedef void (*fn_pw_thread_loop_stop)(pw_thread_loop *);
typedef void (*fn_pw_thread_loop_lock)(pw_thread_loop *);
typedef void (*fn_pw_thread_loop_unlock)(pw_thread_loop *);
typedef pw_loop *(*fn_pw_thread_loop_get_loop)(pw_thread_loop *);
typedef pw_context *(*fn_pw_context_new)(pw_loop *, pw_properties *, size_t);
typedef void (*fn_pw_context_destroy)(pw_context *);
typedef pw_core *(*fn_pw_context_connect_fd)(pw_context *, int, pw_properties *, size_t);
typedef int (*fn_pw_core_disconnect)(pw_core *);
typedef pw_properties *(*fn_pw_properties_new)(const char *, ...);
typedef pw_stream *(*fn_pw_stream_new)(pw_core *, const char *, pw_properties *);
typedef void (*fn_pw_stream_destroy)(pw_stream *);
typedef void (*fn_pw_stream_add_listener)(pw_stream *, struct spa_hook *, const struct pw_stream_events *, void *);
typedef int (*fn_pw_stream_connect)(pw_stream *, int, uint32_t, int, const struct spa_pod **, uint32_t);
typedef int (*fn_pw_stream_update_params)(pw_stream *, const struct spa_pod **, uint32_t);
typedef int (*fn_pw_stream_disconnect)(pw_stream *);
typedef struct pw_buffer *(*fn_pw_stream_dequeue_buffer)(pw_stream *);
typedef int (*fn_pw_stream_queue_buffer)(pw_stream *, struct pw_buffer *);
typedef const char *(*fn_pw_stream_state_as_string)(int);

struct pw_api {
    void *handle;
    fn_pw_init init;
    fn_pw_thread_loop_new thread_loop_new;
    fn_pw_thread_loop_destroy thread_loop_destroy;
    fn_pw_thread_loop_start thread_loop_start;
    fn_pw_thread_loop_stop thread_loop_stop;
    fn_pw_thread_loop_lock thread_loop_lock;
    fn_pw_thread_loop_unlock thread_loop_unlock;
    fn_pw_thread_loop_get_loop thread_loop_get_loop;
    fn_pw_context_new context_new;
    fn_pw_context_destroy context_destroy;
    fn_pw_context_connect_fd context_connect_fd;
    fn_pw_core_disconnect core_disconnect;
    fn_pw_properties_new properties_new;
    fn_pw_stream_new stream_new;
    fn_pw_stream_destroy stream_destroy;
    fn_pw_stream_add_listener stream_add_listener;
    fn_pw_stream_connect stream_connect;
    fn_pw_stream_update_params stream_update_params;
    fn_pw_stream_disconnect stream_disconnect;
    fn_pw_stream_dequeue_buffer stream_dequeue_buffer;
    fn_pw_stream_queue_buffer stream_queue_buffer;
    fn_pw_stream_state_as_string stream_state_as_string;
};

static struct dbus_api g_dbus;
static struct pw_api g_pw;

static fn_XShmGetImage real_XShmGetImage = NULL;
static fn_XGetImage real_XGetImage = NULL;
static fn_XShmDetach real_XShmDetach = NULL;
static fn_XCloseDisplay real_XCloseDisplay = NULL;
static fn_XDefaultRootWindow real_XDefaultRootWindow = NULL;
static fn_XDefaultScreen real_XDefaultScreen = NULL;
static fn_XScreenCount real_XScreenCount = NULL;
static fn_XRootWindow real_XRootWindow = NULL;
static fn_XDefaultVisual real_XDefaultVisual = NULL;
static fn_XDefaultDepth real_XDefaultDepth = NULL;
static fn_XCreateImage real_XCreateImage = NULL;

static pthread_mutex_t g_ctrl_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_frame_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_buf_lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
static pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_tel_mutex = PTHREAD_MUTEX_INITIALIZER;

static FILE *g_log_fp = NULL;
static bool g_log_init_done = false;
static FILE *g_tel_fp = NULL;
static bool g_tel_init_done = false;
static int g_tel_enabled = -1;
static int g_tel_interval_sec = 5;
static int g_debug_stderr = -1;
static int g_wayland_mode = -1;

static bool g_session_attempted = false;
static bool g_session_starting = false;
static bool g_session_active = false;
static bool g_session_failed = false;
static bool g_cancel_requested = false;
static uint64_t g_session_gen = 0;
static Display *g_capture_dpy = NULL;
static Display *g_probe_dpy = NULL;
static uint32_t g_err_log_count = 0;

static DBusConnection *g_dbus_conn = NULL;
static char g_portal_session_handle[256] = {0};
static int g_pw_fd = -1;
static uint32_t g_pw_node_id = 0;

static pw_thread_loop *g_pw_loop = NULL;
static pw_context *g_pw_ctx = NULL;
static pw_core *g_pw_core = NULL;
static pw_stream *g_pw_stream = NULL;
static struct spa_hook g_pw_listener;

static uint8_t *g_frame_buf[2] = { NULL, NULL };
static size_t g_frame_cap[2] = { 0, 0 };
static uint32_t g_frame_w[2] = { 0, 0 };
static uint32_t g_frame_h[2] = { 0, 0 };
static bool g_has_slot[2] = { false, false };
static int g_front_idx = 0;
static uint32_t g_video_format = 0;
static uint32_t g_video_w = 0;
static uint32_t g_video_h = 0;
static uint32_t g_last_data_type = 0;
static uint64_t g_frame_count = 0;

static uint32_t *g_scale_xlut = NULL;
static uint32_t g_scale_xlut_sw = 0;
static uint32_t g_scale_xlut_dw = 0;

struct pwcap_telemetry {
    uint64_t window_start_ns;
    uint64_t last_xshm_ns;
    uint64_t ema_dt_us;
    uint32_t pw_frames;
    uint32_t pw_skipped;
    uint64_t pw_copy_us_sum;
    uint32_t pw_copy_us_max;
    uint32_t xshm_frames;
    uint64_t xshm_dt_sum_us;
    uint32_t xshm_dt_max_us;
    uint32_t xshm_intervals;
    uint64_t xshm_copy_us_sum;
    uint32_t xshm_copy_us_max;
    uint32_t xshm_jitter_us_max;
    uint32_t dst_w;
    uint32_t dst_h;
    uint64_t prev_tx_drops;
    bool has_prev_tx_drops;
};
static struct pwcap_telemetry g_tel = {0};

static inline uint64_t monotonic_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static uint32_t get_target_fps(void) {
    const char *env = getenv("IDEASHARE_PWCAP_FPS");
    if (env && env[0]) {
        int fps = atoi(env);
        if (fps >= 15 && fps <= 60) return (uint32_t)fps;
    }
    return 30;
}

static uint64_t read_udp_port_sendq(uint16_t port) {
    FILE *fp = fopen("/proc/net/udp", "re");
    if (!fp) return 0;
    char line[512];
    uint64_t max_txq = 0;
    bool first = true;
    while (fgets(line, sizeof(line), fp)) {
        if (first) { first = false; continue; }
        unsigned int lport = 0;
        unsigned long long txq = 0;
        if (sscanf(line, " %*d: %*x:%x %*x:%*x %*x %llx:%*x", &lport, &txq) == 2) {
            if (lport == port && (uint64_t)txq > max_txq) {
                max_txq = (uint64_t)txq;
            }
        }
    }
    fclose(fp);
    return max_txq;
}

static bool is_virtual_iface_name(const char *ifname) {
    if (!ifname || !ifname[0]) return true;
    return strcmp(ifname, "lo") == 0 ||
           strncmp(ifname, "tailscale", 9) == 0 ||
           strncmp(ifname, "vmnet", 5) == 0 ||
           strncmp(ifname, "docker", 6) == 0 ||
           strncmp(ifname, "virbr", 5) == 0 ||
           strncmp(ifname, "veth", 4) == 0 ||
           strncmp(ifname, "br-", 3) == 0;
}

static void read_active_nic_tx_drops(char *iface_out, size_t iface_sz, uint64_t *drops_out) {
    snprintf(iface_out, iface_sz, "none");
    *drops_out = 0;

    FILE *fp = fopen("/proc/net/route", "re");
    if (!fp) return;
    char line[512];
    bool first = true;
    char chosen[64] = {0};
    while (fgets(line, sizeof(line), fp)) {
        if (first) { first = false; continue; }
        char ifname[64] = {0};
        unsigned long dest = 1;
        unsigned int flags = 0;
        if (sscanf(line, "%63s %lx %*x %x", ifname, &dest, &flags) >= 3) {
            if (is_virtual_iface_name(ifname)) continue;
            if ((flags & 0x1) == 0) continue;
            if (dest == 0) {
                snprintf(chosen, sizeof(chosen), "%s", ifname);
                break;
            }
            if (chosen[0] == '\0') {
                snprintf(chosen, sizeof(chosen), "%s", ifname);
            }
        }
    }
    fclose(fp);

    if (chosen[0] == '\0') return;
    snprintf(iface_out, iface_sz, "%s", chosen);

    char spath[128];
    snprintf(spath, sizeof(spath), "/sys/class/net/%s/statistics/tx_dropped", chosen);
    FILE *sfp = fopen(spath, "re");
    if (sfp) {
        unsigned long long v = 0;
        if (fscanf(sfp, "%llu", &v) == 1) *drops_out = (uint64_t)v;
        fclose(sfp);
    }
}

static void telemetry_init_locked(void) {
    if (g_tel_init_done) return;
    g_tel_init_done = true;

    const char *env = getenv("IDEASHARE_TELEMETRY");
    g_tel_enabled = (env && strcmp(env, "0") == 0) ? 0 : 1;

    const char *iv = getenv("IDEASHARE_TELEMETRY_INTERVAL_SEC");
    if (iv && iv[0]) {
        int v = atoi(iv);
        if (v >= 1 && v <= 60) g_tel_interval_sec = v;
    }

    if (!g_tel_enabled) return;

    const char *home = getenv("HOME");
    if (home && home[0]) {
        char dir1[512], dir2[544], path[576];
        snprintf(dir1, sizeof(dir1), "%s/.log", home);
        mkdir(dir1, 0750);
        snprintf(dir2, sizeof(dir2), "%s/com.huawei.ideashare", dir1);
        mkdir(dir2, 0750);
        snprintf(path, sizeof(path), "%s/telemetry.log", dir2);
        g_tel_fp = fopen(path, "ae");
    }
}

static void telemetry_maybe_flush_locked(uint64_t now_ns) {
    if (!g_tel_init_done) telemetry_init_locked();
    if (!g_tel_enabled || !g_tel_fp) return;

    if (g_tel.window_start_ns == 0) {
        g_tel.window_start_ns = now_ns;
        return;
    }
    uint64_t elapsed_ns = now_ns - g_tel.window_start_ns;
    if (elapsed_ns < (uint64_t)g_tel_interval_sec * 1000000000ULL) return;

    double sec = (double)elapsed_ns / 1e9;
    double pw_fps = sec > 0.0 ? (double)g_tel.pw_frames / sec : 0.0;
    double xshm_fps = sec > 0.0 ? (double)g_tel.xshm_frames / sec : 0.0;
    uint32_t pw_avg = g_tel.pw_frames ? (uint32_t)(g_tel.pw_copy_us_sum / g_tel.pw_frames) : 0;
    uint32_t xshm_avg = g_tel.xshm_frames ? (uint32_t)(g_tel.xshm_copy_us_sum / g_tel.xshm_frames) : 0;
    uint32_t xshm_dt_avg = g_tel.xshm_intervals ? (uint32_t)(g_tel.xshm_dt_sum_us / g_tel.xshm_intervals) : 0;

    uint64_t udp2222_sendq = read_udp_port_sendq(2222);
    char net_iface[64] = {0};
    uint64_t tx_drops = 0, tx_drop_delta = 0;
    read_active_nic_tx_drops(net_iface, sizeof(net_iface), &tx_drops);
    if (g_tel.has_prev_tx_drops && tx_drops >= g_tel.prev_tx_drops) {
        tx_drop_delta = tx_drops - g_tel.prev_tx_drops;
    }
    g_tel.prev_tx_drops = tx_drops;
    g_tel.has_prev_tx_drops = true;

    struct timespec rts;
    clock_gettime(CLOCK_REALTIME, &rts);
    struct tm tm_buf;
    localtime_r(&rts.tv_sec, &tm_buf);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%dT%H:%M:%S", &tm_buf);

    fprintf(g_tel_fp,
            "{\"ts\":\"%s.%03ld\",\"pid\":%d,\"win_s\":%.2f,"
            "\"pw_frames\":%u,\"pw_fps\":%.1f,\"pw_skipped\":%u,\"pw_copy_avg_us\":%u,\"pw_copy_max_us\":%u,"
            "\"xshm_frames\":%u,\"xshm_fps\":%.1f,\"xshm_copy_avg_us\":%u,\"xshm_copy_max_us\":%u,"
            "\"xshm_dt_avg_us\":%u,\"xshm_dt_max_us\":%u,\"xshm_jitter_max_us\":%u,"
            "\"udp2222_sendq\":%llu,\"net_iface\":\"%s\",\"net_tx_drops\":%llu,\"net_tx_drop_delta\":%llu,"
            "\"src\":\"%ux%u\",\"dst\":\"%ux%u\",\"fmt\":%u,\"data_type\":%u}\n",
            tbuf, rts.tv_nsec / 1000000L, (int)getpid(), sec,
            g_tel.pw_frames, pw_fps, g_tel.pw_skipped, pw_avg, g_tel.pw_copy_us_max,
            g_tel.xshm_frames, xshm_fps, xshm_avg, g_tel.xshm_copy_us_max,
            xshm_dt_avg, g_tel.xshm_dt_max_us, g_tel.xshm_jitter_us_max,
            (unsigned long long)udp2222_sendq, net_iface,
            (unsigned long long)tx_drops, (unsigned long long)tx_drop_delta,
            g_video_w, g_video_h, g_tel.dst_w, g_tel.dst_h,
            g_video_format, g_last_data_type);
    fflush(g_tel_fp);

    g_tel.window_start_ns = now_ns;
    g_tel.pw_frames = 0;
    g_tel.pw_skipped = 0;
    g_tel.pw_copy_us_sum = 0;
    g_tel.pw_copy_us_max = 0;
    g_tel.xshm_frames = 0;
    g_tel.xshm_dt_sum_us = 0;
    g_tel.xshm_dt_max_us = 0;
    g_tel.xshm_intervals = 0;
    g_tel.xshm_copy_us_sum = 0;
    g_tel.xshm_copy_us_max = 0;
    g_tel.xshm_jitter_us_max = 0;
}

static void telemetry_record_pw(uint32_t copy_us, bool skipped, uint32_t data_type) {
    uint64_t now_ns = monotonic_ns();
    pthread_mutex_lock(&g_tel_mutex);
    if (skipped) {
        g_tel.pw_skipped++;
    } else {
        g_tel.pw_frames++;
        g_tel.pw_copy_us_sum += copy_us;
        if (copy_us > g_tel.pw_copy_us_max) g_tel.pw_copy_us_max = copy_us;
        g_last_data_type = data_type;
    }
    telemetry_maybe_flush_locked(now_ns);
    pthread_mutex_unlock(&g_tel_mutex);
}

static void telemetry_record_xshm(uint32_t copy_us, uint32_t dst_w, uint32_t dst_h) {
    uint64_t now_ns = monotonic_ns();
    pthread_mutex_lock(&g_tel_mutex);
    if (g_tel.last_xshm_ns != 0) {
        uint64_t dt_us = (now_ns - g_tel.last_xshm_ns) / 1000ULL;
        g_tel.xshm_dt_sum_us += dt_us;
        g_tel.xshm_intervals++;
        if (dt_us > g_tel.xshm_dt_max_us) g_tel.xshm_dt_max_us = (uint32_t)dt_us;

        if (g_tel.ema_dt_us == 0) {
            g_tel.ema_dt_us = dt_us;
        } else {
            uint64_t dev = (dt_us > g_tel.ema_dt_us) ? (dt_us - g_tel.ema_dt_us) : (g_tel.ema_dt_us - dt_us);
            if (dev > g_tel.xshm_jitter_us_max) g_tel.xshm_jitter_us_max = (uint32_t)dev;
            g_tel.ema_dt_us = (g_tel.ema_dt_us * 7ULL + dt_us) / 8ULL;
        }
    }
    g_tel.last_xshm_ns = now_ns;
    g_tel.xshm_frames++;
    g_tel.xshm_copy_us_sum += copy_us;
    if (copy_us > g_tel.xshm_copy_us_max) g_tel.xshm_copy_us_max = copy_us;
    g_tel.dst_w = dst_w;
    g_tel.dst_h = dst_h;
    telemetry_maybe_flush_locked(now_ns);
    pthread_mutex_unlock(&g_tel_mutex);
}

static void pwcap_log(const char *fmt, ...) {
    pthread_mutex_lock(&g_log_mutex);
    if (!g_log_init_done) {
        g_log_init_done = true;
        const char *env = getenv("IDEASHARE_PWCAP_DEBUG");
        g_debug_stderr = (env && env[0] && env[0] != '0') ? 1 : 0;

        const char *home = getenv("HOME");
        if (home && home[0]) {
            char dir1[512], dir2[544], path[576];
            snprintf(dir1, sizeof(dir1), "%s/.log", home);
            mkdir(dir1, 0750);
            snprintf(dir2, sizeof(dir2), "%s/com.huawei.ideashare", dir1);
            mkdir(dir2, 0750);
            snprintf(path, sizeof(path), "%s/wayland_capture.log", dir2);
            g_log_fp = fopen(path, "ae");
        }
    }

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

    if (g_log_fp) {
        fprintf(g_log_fp, "[%s.%03ld][pid:%d] %s\n", tbuf, ts.tv_nsec / 1000000L, (int)getpid(), msg);
        fflush(g_log_fp);
    }
    if (g_debug_stderr) {
        fprintf(stderr, "[IdeaShare-WaylandCap] %s\n", msg);
    }
    pthread_mutex_unlock(&g_log_mutex);
}

static bool is_wayland_capture_enabled(void) {
    if (g_wayland_mode >= 0) return g_wayland_mode != 0;
    const char *override = getenv("IDEASHARE_WAYLAND_CAPTURE");
    if (override) {
        if (strcmp(override, "0") == 0 || strcasecmp(override, "false") == 0) {
            g_wayland_mode = 0;
            return false;
        }
        if (strcmp(override, "1") == 0 || strcasecmp(override, "true") == 0) {
            g_wayland_mode = 1;
            return true;
        }
    }
    const char *sess = getenv("XDG_SESSION_TYPE");
    const char *wdisp = getenv("WAYLAND_DISPLAY");
    if ((sess && strcasecmp(sess, "wayland") == 0) || (wdisp && wdisp[0] != '\0')) {
        g_wayland_mode = 1;
    } else {
        g_wayland_mode = 0;
    }
    pwcap_log("Wayland capture mode=%d (XDG_SESSION_TYPE=%s WAYLAND_DISPLAY=%s)",
              g_wayland_mode, sess ? sess : "(null)", wdisp ? wdisp : "(null)");
    return g_wayland_mode != 0;
}

static void resolve_x11_syms(void) {
    if (!real_XShmGetImage)
        real_XShmGetImage = (fn_XShmGetImage)dlsym(RTLD_NEXT, "XShmGetImage");
    if (!real_XGetImage)
        real_XGetImage = (fn_XGetImage)dlsym(RTLD_NEXT, "XGetImage");
    if (!real_XShmDetach)
        real_XShmDetach = (fn_XShmDetach)dlsym(RTLD_NEXT, "XShmDetach");
    if (!real_XCloseDisplay)
        real_XCloseDisplay = (fn_XCloseDisplay)dlsym(RTLD_NEXT, "XCloseDisplay");

    if (!real_XShmGetImage || !real_XShmDetach) {
        void *xext = dlopen("libXext.so.6", RTLD_LAZY | RTLD_LOCAL);
        if (xext) {
            if (!real_XShmGetImage) real_XShmGetImage = (fn_XShmGetImage)dlsym(xext, "XShmGetImage");
            if (!real_XShmDetach) real_XShmDetach = (fn_XShmDetach)dlsym(xext, "XShmDetach");
        }
    }
    if (!real_XDefaultRootWindow || !real_XCreateImage) {
        void *x11 = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
        if (x11) {
            if (!real_XGetImage) real_XGetImage = (fn_XGetImage)dlsym(x11, "XGetImage");
            if (!real_XCloseDisplay) real_XCloseDisplay = (fn_XCloseDisplay)dlsym(x11, "XCloseDisplay");
            if (!real_XDefaultRootWindow) real_XDefaultRootWindow = (fn_XDefaultRootWindow)dlsym(x11, "XDefaultRootWindow");
            if (!real_XDefaultScreen) real_XDefaultScreen = (fn_XDefaultScreen)dlsym(x11, "XDefaultScreen");
            if (!real_XScreenCount) real_XScreenCount = (fn_XScreenCount)dlsym(x11, "XScreenCount");
            if (!real_XRootWindow) real_XRootWindow = (fn_XRootWindow)dlsym(x11, "XRootWindow");
            if (!real_XDefaultVisual) real_XDefaultVisual = (fn_XDefaultVisual)dlsym(x11, "XDefaultVisual");
            if (!real_XDefaultDepth) real_XDefaultDepth = (fn_XDefaultDepth)dlsym(x11, "XDefaultDepth");
            if (!real_XCreateImage) real_XCreateImage = (fn_XCreateImage)dlsym(x11, "XCreateImage");
        }
    }
}

static bool is_root_window(Display *dpy, Drawable d) {
    if (!dpy) return false;
    if (real_XDefaultRootWindow && d == real_XDefaultRootWindow(dpy)) return true;
    if (real_XScreenCount && real_XRootWindow) {
        int n = real_XScreenCount(dpy);
        for (int i = 0; i < n; i++) {
            if (d == real_XRootWindow(dpy, i)) return true;
        }
    }
    return false;
}

static bool load_dbus_api(void) {
    if (g_dbus.handle) return true;
    void *h = dlopen("libdbus-1.so.3", RTLD_LAZY | RTLD_LOCAL);
    if (!h) {
        pwcap_log("dlopen(libdbus-1.so.3) failed: %s", dlerror());
        return false;
    }
#define LOAD_DBUS(field, sym) \
    do { g_dbus.field = dlsym(h, #sym); if (!g_dbus.field) { pwcap_log("missing dbus sym %s", #sym); return false; } } while (0)
    LOAD_DBUS(error_init, dbus_error_init);
    LOAD_DBUS(error_free, dbus_error_free);
    LOAD_DBUS(error_is_set, dbus_error_is_set);
    LOAD_DBUS(bus_get_private, dbus_bus_get_private);
    LOAD_DBUS(connection_open_private, dbus_connection_open_private);
    LOAD_DBUS(bus_register, dbus_bus_register);
    LOAD_DBUS(connection_close, dbus_connection_close);
    LOAD_DBUS(connection_unref, dbus_connection_unref);
    LOAD_DBUS(bus_get_unique_name, dbus_bus_get_unique_name);
    LOAD_DBUS(bus_add_match, dbus_bus_add_match);
    LOAD_DBUS(message_new_method_call, dbus_message_new_method_call);
    LOAD_DBUS(message_unref, dbus_message_unref);
    LOAD_DBUS(iter_init_append, dbus_message_iter_init_append);
    LOAD_DBUS(iter_append_basic, dbus_message_iter_append_basic);
    LOAD_DBUS(iter_open_container, dbus_message_iter_open_container);
    LOAD_DBUS(iter_close_container, dbus_message_iter_close_container);
    LOAD_DBUS(send_with_reply_and_block, dbus_connection_send_with_reply_and_block);
    LOAD_DBUS(read_write, dbus_connection_read_write);
    LOAD_DBUS(pop_message, dbus_connection_pop_message);
    LOAD_DBUS(message_is_signal, dbus_message_is_signal);
    LOAD_DBUS(message_get_path, dbus_message_get_path);
    LOAD_DBUS(iter_init, dbus_message_iter_init);
    LOAD_DBUS(iter_get_arg_type, dbus_message_iter_get_arg_type);
    LOAD_DBUS(iter_get_basic, dbus_message_iter_get_basic);
    LOAD_DBUS(iter_recurse, dbus_message_iter_recurse);
    LOAD_DBUS(iter_next, dbus_message_iter_next);
#undef LOAD_DBUS
    g_dbus.handle = h;
    return true;
}

static bool load_pw_api(void) {
    if (g_pw.handle) return true;
    void *h = dlopen("libpipewire-0.3.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!h) {
        pwcap_log("dlopen(libpipewire-0.3.so.0) failed: %s", dlerror());
        return false;
    }
#define LOAD_PW(field, sym) \
    do { g_pw.field = dlsym(h, #sym); if (!g_pw.field) { pwcap_log("missing pw sym %s", #sym); return false; } } while (0)
    LOAD_PW(init, pw_init);
    LOAD_PW(thread_loop_new, pw_thread_loop_new);
    LOAD_PW(thread_loop_destroy, pw_thread_loop_destroy);
    LOAD_PW(thread_loop_start, pw_thread_loop_start);
    LOAD_PW(thread_loop_stop, pw_thread_loop_stop);
    LOAD_PW(thread_loop_lock, pw_thread_loop_lock);
    LOAD_PW(thread_loop_unlock, pw_thread_loop_unlock);
    LOAD_PW(thread_loop_get_loop, pw_thread_loop_get_loop);
    LOAD_PW(context_new, pw_context_new);
    LOAD_PW(context_destroy, pw_context_destroy);
    LOAD_PW(context_connect_fd, pw_context_connect_fd);
    LOAD_PW(core_disconnect, pw_core_disconnect);
    LOAD_PW(properties_new, pw_properties_new);
    LOAD_PW(stream_new, pw_stream_new);
    LOAD_PW(stream_destroy, pw_stream_destroy);
    LOAD_PW(stream_add_listener, pw_stream_add_listener);
    LOAD_PW(stream_connect, pw_stream_connect);
    LOAD_PW(stream_update_params, pw_stream_update_params);
    LOAD_PW(stream_disconnect, pw_stream_disconnect);
    LOAD_PW(stream_dequeue_buffer, pw_stream_dequeue_buffer);
    LOAD_PW(stream_queue_buffer, pw_stream_queue_buffer);
    LOAD_PW(stream_state_as_string, pw_stream_state_as_string);
#undef LOAD_PW
    g_pw.handle = h;
    return true;
}

static DBusConnection *open_session_bus(void) {
    DBusErrorBuf err;
    g_dbus.error_init(&err);

    DBusConnection *conn = g_dbus.bus_get_private(DBUS_BUS_SESSION, &err);
    if (conn && !g_dbus.error_is_set(&err)) {
        pwcap_log("Connected to session D-Bus via dbus_bus_get_private");
        return conn;
    }

    pwcap_log("dbus_bus_get_private failed (%s: %s), trying direct unix socket fallback",
              err.name ? err.name : "?", err.message ? err.message : "?");
    if (conn) {
        g_dbus.connection_close(conn);
        g_dbus.connection_unref(conn);
    }
    g_dbus.error_free(&err);
    g_dbus.error_init(&err);

    char addr_buf[256];
    const char *env_addr = getenv("DBUS_SESSION_BUS_ADDRESS");
    if (env_addr && env_addr[0]) {
        snprintf(addr_buf, sizeof(addr_buf), "%s", env_addr);
    } else {
        const char *rt = getenv("XDG_RUNTIME_DIR");
        if (rt && rt[0]) {
            snprintf(addr_buf, sizeof(addr_buf), "unix:path=%s/bus", rt);
        } else {
            snprintf(addr_buf, sizeof(addr_buf), "unix:path=/run/user/%u/bus", (unsigned int)getuid());
        }
    }

    conn = g_dbus.connection_open_private(addr_buf, &err);
    if (!conn || g_dbus.error_is_set(&err)) {
        pwcap_log("dbus_connection_open_private(%s) failed: %s",
                  addr_buf, err.message ? err.message : "unknown");
        g_dbus.error_free(&err);
        if (conn) g_dbus.connection_unref(conn);
        return NULL;
    }

    if (!g_dbus.bus_register(conn, &err) || g_dbus.error_is_set(&err)) {
        pwcap_log("dbus_bus_register(%s) failed: %s",
                  addr_buf, err.message ? err.message : "unknown");
        g_dbus.error_free(&err);
        g_dbus.connection_close(conn);
        g_dbus.connection_unref(conn);
        return NULL;
    }

    pwcap_log("Connected to session D-Bus via direct address %s", addr_buf);
    return conn;
}

static void dbus_append_dict_str(DBusIterBuf *dict, const char *key, const char *val) {
    DBusIterBuf entry, var;
    g_dbus.iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
    g_dbus.iter_append_basic(&entry, DBUS_TYPE_STRING, &key);
    g_dbus.iter_open_container(&entry, DBUS_TYPE_VARIANT, "s", &var);
    g_dbus.iter_append_basic(&var, DBUS_TYPE_STRING, &val);
    g_dbus.iter_close_container(&entry, &var);
    g_dbus.iter_close_container(dict, &entry);
}

static void dbus_append_dict_u32(DBusIterBuf *dict, const char *key, uint32_t val) {
    DBusIterBuf entry, var;
    g_dbus.iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
    g_dbus.iter_append_basic(&entry, DBUS_TYPE_STRING, &key);
    g_dbus.iter_open_container(&entry, DBUS_TYPE_VARIANT, "u", &var);
    g_dbus.iter_append_basic(&var, DBUS_TYPE_UINT32, &val);
    g_dbus.iter_close_container(&entry, &var);
    g_dbus.iter_close_container(dict, &entry);
}

static void dbus_append_dict_bool(DBusIterBuf *dict, const char *key, dbus_bool_t val) {
    DBusIterBuf entry, var;
    g_dbus.iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry);
    g_dbus.iter_append_basic(&entry, DBUS_TYPE_STRING, &key);
    g_dbus.iter_open_container(&entry, DBUS_TYPE_VARIANT, "b", &var);
    g_dbus.iter_append_basic(&var, DBUS_TYPE_BOOLEAN, &val);
    g_dbus.iter_close_container(&entry, &var);
    g_dbus.iter_close_container(dict, &entry);
}

static void make_sender_token(const char *unique_name, char *out, size_t out_sz) {
    size_t j = 0;
    for (size_t i = 0; unique_name[i] && j + 1 < out_sz; i++) {
        if (unique_name[i] == ':') continue;
        out[j++] = (unique_name[i] == '.') ? '_' : unique_name[i];
    }
    out[j] = '\0';
}

static DBusMessage *portal_wait_response(DBusConnection *conn, const char *req_path, int timeout_sec, uint64_t my_gen) {
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);

    while (1) {
        pthread_mutex_lock(&g_ctrl_mutex);
        bool cancelled = (g_cancel_requested || g_session_gen != my_gen);
        pthread_mutex_unlock(&g_ctrl_mutex);
        if (cancelled) {
            pwcap_log("portal_wait_response cancelled while waiting on %s", req_path);
            return NULL;
        }

        DBusMessage *msg;
        while ((msg = g_dbus.pop_message(conn)) != NULL) {
            if (g_dbus.message_is_signal(msg, "org.freedesktop.portal.Request", "Response")) {
                const char *p = g_dbus.message_get_path(msg);
                if (p && strcmp(p, req_path) == 0) {
                    return msg;
                }
            }
            g_dbus.message_unref(msg);
        }

        clock_gettime(CLOCK_MONOTONIC, &now);
        if ((now.tv_sec - start.tv_sec) >= timeout_sec) {
            pwcap_log("portal_wait_response timeout (%ds) on %s", timeout_sec, req_path);
            return NULL;
        }
        if (!g_dbus.read_write(conn, 200)) {
            pwcap_log("portal_wait_response: D-Bus connection closed while waiting on %s", req_path);
            return NULL;
        }
    }
}

static bool portal_start_screencast(uint64_t my_gen, DBusConnection **conn_out,
                                    char *session_out, size_t session_sz,
                                    uint32_t *node_id_out, int *pw_fd_out) {
    *conn_out = NULL;
    DBusConnection *conn = open_session_bus();
    if (!conn) return false;

    DBusErrorBuf err;
    g_dbus.error_init(&err);

    const char *uname = g_dbus.bus_get_unique_name(conn);
    if (!uname) {
        g_dbus.connection_close(conn);
        g_dbus.connection_unref(conn);
        return false;
    }

    char sender_tok[128];
    make_sender_token(uname, sender_tok, sizeof(sender_tok));
    unsigned int pid = (unsigned int)getpid();
    static unsigned int seq = 0;

    g_dbus.bus_add_match(conn, "type='signal',interface='org.freedesktop.portal.Request',member='Response'", &err);
    g_dbus.error_free(&err);

    char tok1[64], sess_tok[64], req_path1[256];
    snprintf(tok1, sizeof(tok1), "ideashare_cs_%u_%u", pid, ++seq);
    snprintf(sess_tok, sizeof(sess_tok), "ideashare_sess_%u_%u", pid, seq);
    snprintf(req_path1, sizeof(req_path1), "/org/freedesktop/portal/desktop/request/%s/%s", sender_tok, tok1);

    DBusMessage *m = g_dbus.message_new_method_call(
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.ScreenCast",
        "CreateSession");
    DBusIterBuf args, dict;
    g_dbus.iter_init_append(m, &args);
    g_dbus.iter_open_container(&args, DBUS_TYPE_ARRAY, "{sv}", &dict);
    dbus_append_dict_str(&dict, "handle_token", tok1);
    dbus_append_dict_str(&dict, "session_handle_token", sess_tok);
    g_dbus.iter_close_container(&args, &dict);

    DBusMessage *reply = g_dbus.send_with_reply_and_block(conn, m, 10000, &err);
    g_dbus.message_unref(m);
    if (!reply || g_dbus.error_is_set(&err)) {
        pwcap_log("CreateSession call failed: %s", err.message ? err.message : "unknown");
        g_dbus.error_free(&err);
        if (reply) g_dbus.message_unref(reply);
        g_dbus.connection_close(conn);
        g_dbus.connection_unref(conn);
        return false;
    }
    DBusIterBuf riter;
    if (g_dbus.iter_init(reply, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_OBJECT_PATH) {
        const char *rp = NULL;
        g_dbus.iter_get_basic(&riter, &rp);
        if (rp) snprintf(req_path1, sizeof(req_path1), "%s", rp);
    }
    g_dbus.message_unref(reply);

    DBusMessage *sig = portal_wait_response(conn, req_path1, 15, my_gen);
    if (!sig) goto fail;

    uint32_t resp_code = 99;
    session_out[0] = '\0';
    if (g_dbus.iter_init(sig, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_UINT32) {
        g_dbus.iter_get_basic(&riter, &resp_code);
        if (resp_code == 0 && g_dbus.iter_next(&riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_ARRAY) {
            DBusIterBuf arr;
            g_dbus.iter_recurse(&riter, &arr);
            while (g_dbus.iter_get_arg_type(&arr) == DBUS_TYPE_DICT_ENTRY) {
                DBusIterBuf ent, var;
                g_dbus.iter_recurse(&arr, &ent);
                const char *k = NULL;
                g_dbus.iter_get_basic(&ent, &k);
                if (k && strcmp(k, "session_handle") == 0 && g_dbus.iter_next(&ent)) {
                    g_dbus.iter_recurse(&ent, &var);
                    const char *sh = NULL;
                    g_dbus.iter_get_basic(&var, &sh);
                    if (sh) snprintf(session_out, session_sz, "%s", sh);
                }
                g_dbus.iter_next(&arr);
            }
        }
    }
    g_dbus.message_unref(sig);
    if (resp_code != 0 || session_out[0] == '\0') {
        pwcap_log("CreateSession response failed: code=%u", resp_code);
        goto fail;
    }
    pwcap_log("Portal session created: %s", session_out);

    char tok2[64], req_path2[256];
    snprintf(tok2, sizeof(tok2), "ideashare_ss_%u_%u", pid, ++seq);
    snprintf(req_path2, sizeof(req_path2), "/org/freedesktop/portal/desktop/request/%s/%s", sender_tok, tok2);

    m = g_dbus.message_new_method_call(
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.ScreenCast",
        "SelectSources");
    const char *sh_ptr = session_out;
    g_dbus.iter_init_append(m, &args);
    g_dbus.iter_append_basic(&args, DBUS_TYPE_OBJECT_PATH, &sh_ptr);
    g_dbus.iter_open_container(&args, DBUS_TYPE_ARRAY, "{sv}", &dict);
    dbus_append_dict_str(&dict, "handle_token", tok2);
    dbus_append_dict_u32(&dict, "types", 3);
    dbus_append_dict_bool(&dict, "multiple", 0);
    dbus_append_dict_u32(&dict, "cursor_mode", 2);
    g_dbus.iter_close_container(&args, &dict);

    reply = g_dbus.send_with_reply_and_block(conn, m, 10000, &err);
    g_dbus.message_unref(m);
    if (!reply || g_dbus.error_is_set(&err)) {
        pwcap_log("SelectSources call failed: %s", err.message ? err.message : "unknown");
        g_dbus.error_free(&err);
        if (reply) g_dbus.message_unref(reply);
        goto fail;
    }
    if (g_dbus.iter_init(reply, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_OBJECT_PATH) {
        const char *rp = NULL;
        g_dbus.iter_get_basic(&riter, &rp);
        if (rp) snprintf(req_path2, sizeof(req_path2), "%s", rp);
    }
    g_dbus.message_unref(reply);

    sig = portal_wait_response(conn, req_path2, 15, my_gen);
    if (!sig) goto fail;
    resp_code = 99;
    if (g_dbus.iter_init(sig, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_UINT32) {
        g_dbus.iter_get_basic(&riter, &resp_code);
    }
    g_dbus.message_unref(sig);
    if (resp_code != 0) {
        pwcap_log("SelectSources response failed: code=%u", resp_code);
        goto fail;
    }

    char tok3[64], req_path3[256];
    snprintf(tok3, sizeof(tok3), "ideashare_st_%u_%u", pid, ++seq);
    snprintf(req_path3, sizeof(req_path3), "/org/freedesktop/portal/desktop/request/%s/%s", sender_tok, tok3);

    m = g_dbus.message_new_method_call(
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.ScreenCast",
        "Start");
    const char *parent_win = "";
    g_dbus.iter_init_append(m, &args);
    g_dbus.iter_append_basic(&args, DBUS_TYPE_OBJECT_PATH, &sh_ptr);
    g_dbus.iter_append_basic(&args, DBUS_TYPE_STRING, &parent_win);
    g_dbus.iter_open_container(&args, DBUS_TYPE_ARRAY, "{sv}", &dict);
    dbus_append_dict_str(&dict, "handle_token", tok3);
    g_dbus.iter_close_container(&args, &dict);

    pwcap_log("Invoking ScreenCast.Start (waiting for user selection in GNOME/KDE dialog)...");
    reply = g_dbus.send_with_reply_and_block(conn, m, 10000, &err);
    g_dbus.message_unref(m);
    if (!reply || g_dbus.error_is_set(&err)) {
        pwcap_log("Start call failed: %s", err.message ? err.message : "unknown");
        g_dbus.error_free(&err);
        if (reply) g_dbus.message_unref(reply);
        goto fail;
    }
    if (g_dbus.iter_init(reply, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_OBJECT_PATH) {
        const char *rp = NULL;
        g_dbus.iter_get_basic(&riter, &rp);
        if (rp) snprintf(req_path3, sizeof(req_path3), "%s", rp);
    }
    g_dbus.message_unref(reply);

    sig = portal_wait_response(conn, req_path3, 120, my_gen);
    if (!sig) goto fail;

    resp_code = 99;
    uint32_t node_id = 0;
    if (g_dbus.iter_init(sig, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_UINT32) {
        g_dbus.iter_get_basic(&riter, &resp_code);
        if (resp_code == 0 && g_dbus.iter_next(&riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_ARRAY) {
            DBusIterBuf arr;
            g_dbus.iter_recurse(&riter, &arr);
            while (g_dbus.iter_get_arg_type(&arr) == DBUS_TYPE_DICT_ENTRY) {
                DBusIterBuf ent, var;
                g_dbus.iter_recurse(&arr, &ent);
                const char *k = NULL;
                g_dbus.iter_get_basic(&ent, &k);
                if (k && strcmp(k, "streams") == 0 && g_dbus.iter_next(&ent)) {
                    g_dbus.iter_recurse(&ent, &var);
                    if (g_dbus.iter_get_arg_type(&var) == DBUS_TYPE_ARRAY) {
                        DBusIterBuf streams;
                        g_dbus.iter_recurse(&var, &streams);
                        if (g_dbus.iter_get_arg_type(&streams) == DBUS_TYPE_STRUCT) {
                            DBusIterBuf st;
                            g_dbus.iter_recurse(&streams, &st);
                            if (g_dbus.iter_get_arg_type(&st) == DBUS_TYPE_UINT32) {
                                g_dbus.iter_get_basic(&st, &node_id);
                            }
                        }
                    }
                }
                g_dbus.iter_next(&arr);
            }
        }
    }
    g_dbus.message_unref(sig);
    if (resp_code != 0 || node_id == 0) {
        pwcap_log("Start cancelled or returned no stream (code=%u node=%u)", resp_code, node_id);
        goto fail;
    }

    m = g_dbus.message_new_method_call(
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.ScreenCast",
        "OpenPipeWireRemote");
    g_dbus.iter_init_append(m, &args);
    g_dbus.iter_append_basic(&args, DBUS_TYPE_OBJECT_PATH, &sh_ptr);
    g_dbus.iter_open_container(&args, DBUS_TYPE_ARRAY, "{sv}", &dict);
    g_dbus.iter_close_container(&args, &dict);

    reply = g_dbus.send_with_reply_and_block(conn, m, 10000, &err);
    g_dbus.message_unref(m);
    if (!reply || g_dbus.error_is_set(&err)) {
        pwcap_log("OpenPipeWireRemote failed: %s", err.message ? err.message : "unknown");
        g_dbus.error_free(&err);
        if (reply) g_dbus.message_unref(reply);
        goto fail;
    }

    int fd = -1;
    if (g_dbus.iter_init(reply, &riter) && g_dbus.iter_get_arg_type(&riter) == DBUS_TYPE_UNIX_FD) {
        g_dbus.iter_get_basic(&riter, &fd);
    }
    g_dbus.message_unref(reply);
    if (fd < 0) {
        pwcap_log("OpenPipeWireRemote returned invalid fd");
        goto fail;
    }

    *conn_out = conn;
    *node_id_out = node_id;
    *pw_fd_out = fd;
    pwcap_log("Portal ScreenCast ready: node_id=%u pw_fd=%d", node_id, fd);
    return true;

fail:
    if (session_out[0]) {
        DBusMessage *cm = g_dbus.message_new_method_call(
            "org.freedesktop.portal.Desktop", session_out, "org.freedesktop.portal.Session", "Close");
        if (cm) {
            DBusMessage *cr = g_dbus.send_with_reply_and_block(conn, cm, 2000, &err);
            g_dbus.message_unref(cm);
            if (cr) g_dbus.message_unref(cr);
            g_dbus.error_free(&err);
        }
        session_out[0] = '\0';
    }
    g_dbus.connection_close(conn);
    g_dbus.connection_unref(conn);
    return false;
}

struct pod_buf {
    uint8_t data[1024];
    uint32_t off;
};

static void pod_align8(struct pod_buf *b) {
    while (b->off & 7) b->data[b->off++] = 0;
}

static void pod_write(struct pod_buf *b, const void *src, uint32_t len) {
    memcpy(b->data + b->off, src, len);
    b->off += len;
}

static void pod_u32(struct pod_buf *b, uint32_t v) { pod_write(b, &v, 4); }
static void pod_i32(struct pod_buf *b, int32_t v)  { pod_write(b, &v, 4); }

static uint32_t pod_begin_object(struct pod_buf *b, uint32_t obj_type, uint32_t obj_id) {
    uint32_t start = b->off;
    pod_u32(b, 0);
    pod_u32(b, SPA_TYPE_Object);
    pod_u32(b, obj_type);
    pod_u32(b, obj_id);
    return start;
}

static void pod_end_container(struct pod_buf *b, uint32_t start) {
    uint32_t sz = b->off - start - 8;
    memcpy(b->data + start, &sz, 4);
    pod_align8(b);
}

static void pod_prop_id(struct pod_buf *b, uint32_t key, uint32_t id_val) {
    pod_u32(b, key);
    pod_u32(b, 0);
    pod_u32(b, 4);
    pod_u32(b, SPA_TYPE_Id);
    pod_u32(b, id_val);
    pod_align8(b);
}

static void pod_prop_int(struct pod_buf *b, uint32_t key, int32_t val) {
    pod_u32(b, key);
    pod_u32(b, 0);
    pod_u32(b, 4);
    pod_u32(b, SPA_TYPE_Int);
    pod_i32(b, val);
    pod_align8(b);
}

static void pod_prop_range_int(struct pod_buf *b, uint32_t key, int32_t def_v, int32_t min_v, int32_t max_v) {
    pod_u32(b, key);
    pod_u32(b, 0);
    uint32_t cstart = b->off;
    pod_u32(b, 0);
    pod_u32(b, SPA_TYPE_Choice);
    pod_u32(b, SPA_CHOICE_Range);
    pod_u32(b, 0);
    pod_u32(b, 4);
    pod_u32(b, SPA_TYPE_Int);
    pod_i32(b, def_v);
    pod_i32(b, min_v);
    pod_i32(b, max_v);
    pod_end_container(b, cstart);
}

static void pod_prop_flags_int(struct pod_buf *b, uint32_t key, int32_t mask) {
    pod_u32(b, key);
    pod_u32(b, 0);
    uint32_t cstart = b->off;
    pod_u32(b, 0);
    pod_u32(b, SPA_TYPE_Choice);
    pod_u32(b, SPA_CHOICE_Flags);
    pod_u32(b, 0);
    pod_u32(b, 4);
    pod_u32(b, SPA_TYPE_Int);
    pod_i32(b, mask);
    pod_end_container(b, cstart);
}

static void pod_prop_enum_ids(struct pod_buf *b, uint32_t key, const uint32_t *vals, uint32_t count) {
    pod_u32(b, key);
    pod_u32(b, 0);
    uint32_t cstart = b->off;
    pod_u32(b, 0);
    pod_u32(b, SPA_TYPE_Choice);
    pod_u32(b, SPA_CHOICE_Enum);
    pod_u32(b, 0);
    pod_u32(b, 4);
    pod_u32(b, SPA_TYPE_Id);
    pod_u32(b, vals[0]);
    for (uint32_t i = 0; i < count; i++) pod_u32(b, vals[i]);
    pod_end_container(b, cstart);
}

static void pod_prop_range_rect(struct pod_buf *b, uint32_t key,
                                uint32_t def_w, uint32_t def_h,
                                uint32_t min_w, uint32_t min_h,
                                uint32_t max_w, uint32_t max_h) {
    pod_u32(b, key);
    pod_u32(b, 0);
    uint32_t cstart = b->off;
    pod_u32(b, 0);
    pod_u32(b, SPA_TYPE_Choice);
    pod_u32(b, SPA_CHOICE_Range);
    pod_u32(b, 0);
    pod_u32(b, 8);
    pod_u32(b, SPA_TYPE_Rectangle);
    pod_u32(b, def_w); pod_u32(b, def_h);
    pod_u32(b, min_w); pod_u32(b, min_h);
    pod_u32(b, max_w); pod_u32(b, max_h);
    pod_end_container(b, cstart);
}

static void pod_prop_range_frac(struct pod_buf *b, uint32_t key,
                                uint32_t def_n, uint32_t def_d,
                                uint32_t min_n, uint32_t min_d,
                                uint32_t max_n, uint32_t max_d) {
    pod_u32(b, key);
    pod_u32(b, 0);
    uint32_t cstart = b->off;
    pod_u32(b, 0);
    pod_u32(b, SPA_TYPE_Choice);
    pod_u32(b, SPA_CHOICE_Range);
    pod_u32(b, 0);
    pod_u32(b, 8);
    pod_u32(b, SPA_TYPE_Fraction);
    pod_u32(b, def_n); pod_u32(b, def_d);
    pod_u32(b, min_n); pod_u32(b, min_d);
    pod_u32(b, max_n); pod_u32(b, max_d);
    pod_end_container(b, cstart);
}

static void parse_video_format_pod(const struct spa_pod *param, uint32_t *fmt_out, uint32_t *w_out, uint32_t *h_out) {
    if (!param || param->type != SPA_TYPE_Object || param->size < 8) return;
    const uint8_t *base = (const uint8_t *)param;
    uint32_t end = 8 + param->size;
    uint32_t off = 16;

    while (off + 16 <= end) {
        uint32_t key = *(const uint32_t *)(base + off);
        const struct spa_pod *val = (const struct spa_pod *)(base + off + 8);
        if (off + 16 + val->size > end) break;

        uint32_t elem_type = val->type;
        uint32_t elem_size = val->size;
        uint32_t elem_avail = val->size;
        const uint8_t *elem_ptr = base + off + 16;

        if (val->type == SPA_TYPE_Choice && val->size >= 16) {
            elem_size  = *(const uint32_t *)(base + off + 24);
            elem_type  = *(const uint32_t *)(base + off + 28);
            elem_ptr   = base + off + 32;
            elem_avail = val->size - 16;
        }

        if (key == SPA_FORMAT_VIDEO_format && elem_type == SPA_TYPE_Id && elem_size >= 4 && elem_avail >= 4) {
            *fmt_out = *(const uint32_t *)elem_ptr;
        } else if (key == SPA_FORMAT_VIDEO_size && elem_type == SPA_TYPE_Rectangle && elem_size >= 8 && elem_avail >= 8) {
            const struct spa_rectangle *r = (const struct spa_rectangle *)elem_ptr;
            *w_out = r->width;
            *h_out = r->height;
        }

        uint32_t prop_total = 16 + ((val->size + 7u) & ~7u);
        if (prop_total < 16 || off + prop_total < off) break;
        off += prop_total;
    }
}

static void on_pw_state_changed(void *data, int old_state, int state, const char *error) {
    (void)data;
    pwcap_log("PipeWire stream state: %s -> %s%s%s",
              g_pw.stream_state_as_string(old_state),
              g_pw.stream_state_as_string(state),
              error ? " err=" : "", error ? error : "");
}

static void on_pw_param_changed(void *data, uint32_t id, const struct spa_pod *param) {
    (void)data;
    if (!param) return;
    if (id != SPA_PARAM_Format) return;

    uint32_t fmt = 0, w = 0, h = 0;
    parse_video_format_pod(param, &fmt, &w, &h);
    pwcap_log("PipeWire param_changed(SPA_PARAM_Format, size=%u type=%u) -> parsed fmt=%u size=%ux%u",
              param->size, param->type, fmt, w, h);

    if (w > 0 && h > 0) {
        pthread_mutex_lock(&g_frame_mutex);
        g_video_format = fmt ? fmt : SPA_VIDEO_FORMAT_BGRx;
        g_video_w = w;
        g_video_h = h;
        pthread_mutex_unlock(&g_frame_mutex);

        if (g_pw_stream && g_pw.stream_update_params) {
            struct pod_buf bpod;
            memset(&bpod, 0, sizeof(bpod));
            uint32_t bobj = pod_begin_object(&bpod, SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers);
            pod_prop_range_int(&bpod, SPA_PARAM_BUFFERS_buffers, 4, 2, 16);
            pod_prop_int(&bpod, SPA_PARAM_BUFFERS_blocks, 1);
            pod_prop_int(&bpod, SPA_PARAM_BUFFERS_align, 16);
            pod_prop_flags_int(&bpod, SPA_PARAM_BUFFERS_dataType, (1 << SPA_DATA_MemPtr) | (1 << SPA_DATA_MemFd));
            pod_end_container(&bpod, bobj);

            const struct spa_pod *params[1] = { (const struct spa_pod *)bpod.data };
            int rc = g_pw.stream_update_params(g_pw_stream, params, 1);
            pwcap_log("pw_stream_update_params(SPA_PARAM_Buffers MemPtr|MemFd) -> %d", rc);
        }
    }
}

static void on_pw_process(void *data) {
    (void)data;
    if (!g_pw_stream) return;

    struct pw_buffer *b = NULL, *next = NULL;
    while ((next = g_pw.stream_dequeue_buffer(g_pw_stream)) != NULL) {
        if (b) g_pw.stream_queue_buffer(g_pw_stream, b);
        b = next;
    }
    if (!b) return;

    struct spa_buffer *buf = b->buffer;
    if (buf && buf->n_datas > 0 && buf->datas) {
        struct spa_data *d = &buf->datas[0];
        if (d->chunk && (d->chunk->size == 0 || (d->chunk->flags & 1))) {
            telemetry_record_pw(0, true, d->type);
            g_pw.stream_queue_buffer(g_pw_stream, b);
            return;
        }
        uint8_t *mapped = NULL;
        size_t mapped_len = 0;
        const uint8_t *src = NULL;
        bool is_dmabuf = (d->type == SPA_DATA_DmaBuf);

        if (d->data != NULL) {
            src = (const uint8_t *)d->data;
            if (d->chunk) src += d->chunk->offset;
        } else if ((d->type == SPA_DATA_MemFd || d->type == SPA_DATA_DmaBuf) && d->fd >= 0 && d->maxsize > 0) {
            if (is_dmabuf) {
                struct ideashare_dma_buf_sync sync = { DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ };
                ioctl((int)d->fd, DMA_BUF_IOCTL_SYNC, &sync);
            }
            mapped_len = d->mapoffset + d->maxsize;
            mapped = mmap(NULL, mapped_len, PROT_READ, MAP_SHARED, (int)d->fd, 0);
            if (mapped != MAP_FAILED) {
                src = mapped + d->mapoffset + (d->chunk ? d->chunk->offset : 0);
            } else {
                mapped = NULL;
            }
        }

        pthread_mutex_lock(&g_frame_mutex);
        uint32_t w = g_video_w;
        uint32_t h = g_video_h;
        uint32_t fmt = g_video_format ? g_video_format : SPA_VIDEO_FORMAT_BGRx;
        int back_idx = 1 - g_front_idx;
        pthread_mutex_unlock(&g_frame_mutex);

        uint32_t avail = d->chunk ? d->chunk->size : d->maxsize;

        if (src && (w == 0 || h == 0) && d->chunk && d->chunk->stride >= 16 && (d->chunk->stride % 4) == 0) {
            uint32_t s = (uint32_t)d->chunk->stride;
            if (avail >= s) {
                w = s / 4;
                h = avail / s;
                if (w > 0 && h > 0 && w <= 16384 && h <= 16384) {
                    pwcap_log("PipeWire inferred dimensions from chunk stride=%u size=%u -> %ux%u", s, avail, w, h);
                } else {
                    w = 0;
                    h = 0;
                }
            }
        }

        if (src && w > 0 && h > 0) {
            uint32_t stride = (d->chunk && d->chunk->stride > 0) ? (uint32_t)d->chunk->stride : (w * 4);
            size_t needed = (size_t)w * (size_t)h * 4;

            if (avail >= (size_t)(h - 1) * stride + (size_t)w * 4) {
                uint64_t t0 = monotonic_ns();
                pthread_mutex_lock(&g_buf_lock[back_idx]);
                if (g_frame_cap[back_idx] < needed) {
                    uint8_t *nb = (uint8_t *)realloc(g_frame_buf[back_idx], needed);
                    if (nb) {
                        g_frame_buf[back_idx] = nb;
                        g_frame_cap[back_idx] = needed;
                    }
                }
                bool wrote = false;
                if (g_frame_buf[back_idx] && g_frame_cap[back_idx] >= needed) {
                    bool swap_rb = (fmt == SPA_VIDEO_FORMAT_RGBA || fmt == SPA_VIDEO_FORMAT_RGBx);
                    if (!swap_rb) {
                        if (stride == w * 4) {
                            memcpy(g_frame_buf[back_idx], src, needed);
                        } else {
                            size_t row_bytes = (size_t)w * 4;
                            for (uint32_t y = 0; y < h; y++) {
                                memcpy(g_frame_buf[back_idx] + (size_t)y * row_bytes, src + (size_t)y * stride, row_bytes);
                            }
                        }
                    } else {
                        for (uint32_t y = 0; y < h; y++) {
                            const uint32_t *srow = (const uint32_t *)(src + (size_t)y * stride);
                            uint32_t *drow = (uint32_t *)(g_frame_buf[back_idx] + (size_t)y * w * 4);
                            for (uint32_t x = 0; x < w; x++) {
                                uint32_t px = srow[x];
                                drow[x] = (px & 0xFF00FF00u) | ((px & 0x00FF0000u) >> 16) | ((px & 0x000000FFu) << 16);
                            }
                        }
                    }
                    g_frame_w[back_idx] = w;
                    g_frame_h[back_idx] = h;
                    wrote = true;
                }
                pthread_mutex_unlock(&g_buf_lock[back_idx]);

                if (wrote) {
                    uint32_t copy_us = (uint32_t)((monotonic_ns() - t0) / 1000ULL);
                    pthread_mutex_lock(&g_frame_mutex);
                    g_has_slot[back_idx] = true;
                    g_front_idx = back_idx;
                    g_frame_count++;
                    uint64_t fc = g_frame_count;
                    pthread_mutex_unlock(&g_frame_mutex);

                    telemetry_record_pw(copy_us, false, d->type);
                    if (fc == 1 || fc == 30) {
                        pwcap_log("PipeWire received frame #%llu (%ux%u fmt=%u dataType=%u stride=%u copy_us=%u)",
                                  (unsigned long long)fc, w, h, fmt, d->type, stride, copy_us);
                    }
                }
            } else if (g_err_log_count < 5) {
                g_err_log_count++;
                pwcap_log("PipeWire frame skipped: avail=%u < needed (w=%u h=%u stride=%u)", avail, w, h, stride);
            }
        } else if (g_err_log_count < 5) {
            g_err_log_count++;
            pwcap_log("PipeWire buffer unreadable: type=%u data=%p fd=%lld maxsize=%u w=%u h=%u stride=%d chunk_sz=%u",
                      d->type, d->data, (long long)d->fd, d->maxsize, w, h,
                      d->chunk ? d->chunk->stride : -1, d->chunk ? d->chunk->size : 0u);
        }

        if (mapped) {
            munmap(mapped, mapped_len);
            if (is_dmabuf && d->fd >= 0) {
                struct ideashare_dma_buf_sync sync = { DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ };
                ioctl((int)d->fd, DMA_BUF_IOCTL_SYNC, &sync);
            }
        }
    }

    g_pw.stream_queue_buffer(g_pw_stream, b);
}

static const struct pw_stream_events g_pw_events = {
    .version = PW_VERSION_STREAM_EVENTS,
    .state_changed = on_pw_state_changed,
    .param_changed = on_pw_param_changed,
    .process = on_pw_process,
};

static bool g_pw_inited = false;

static void close_portal_conn(DBusConnection *conn, const char *session_handle) {
    if (!conn) return;
    if (session_handle && session_handle[0]) {
        DBusErrorBuf err;
        g_dbus.error_init(&err);
        DBusMessage *cm = g_dbus.message_new_method_call(
            "org.freedesktop.portal.Desktop",
            session_handle,
            "org.freedesktop.portal.Session",
            "Close");
        if (cm) {
            DBusMessage *cr = g_dbus.send_with_reply_and_block(conn, cm, 2000, &err);
            g_dbus.message_unref(cm);
            if (cr) g_dbus.message_unref(cr);
        }
        g_dbus.error_free(&err);
    }
    g_dbus.connection_close(conn);
    g_dbus.connection_unref(conn);
}

struct portal_thread_arg {
    uint64_t gen;
    Display *dpy;
};

static void *wayland_portal_thread(void *raw_arg) {
    struct portal_thread_arg *arg = (struct portal_thread_arg *)raw_arg;
    uint64_t my_gen = arg->gen;
    Display *my_dpy = arg->dpy;
    free(arg);

    if (prctl(PR_GET_DUMPABLE, 0, 0, 0, 0) == 0) {
        pwcap_log("Process is non-dumpable (file capabilities); setting PR_SET_DUMPABLE=1 for xdg-desktop-portal");
        prctl(PR_SET_DUMPABLE, 1, 0, 0, 0);
    }

    if (!getenv("XDG_RUNTIME_DIR")) {
        char rt[64];
        snprintf(rt, sizeof(rt), "/run/user/%u", (unsigned int)getuid());
        setenv("XDG_RUNTIME_DIR", rt, 0);
    }

    DBusConnection *conn = NULL;
    char sess_handle[256] = {0};
    uint32_t node_id = 0;
    int pw_fd = -1;

    bool portal_ok = load_dbus_api() && load_pw_api() &&
                     portal_start_screencast(my_gen, &conn, sess_handle, sizeof(sess_handle), &node_id, &pw_fd);

    pthread_mutex_lock(&g_ctrl_mutex);
    if (g_cancel_requested || g_session_gen != my_gen) {
        pthread_mutex_unlock(&g_ctrl_mutex);
        if (pw_fd >= 0) close(pw_fd);
        close_portal_conn(conn, sess_handle);
        return NULL;
    }

    if (!portal_ok) {
        g_session_starting = false;
        g_session_failed = true;
        pthread_mutex_unlock(&g_ctrl_mutex);
        return NULL;
    }

    if (!g_pw_inited) {
        g_pw.init(NULL, NULL);
        g_pw_inited = true;
    }

    g_dbus_conn = conn;
    snprintf(g_portal_session_handle, sizeof(g_portal_session_handle), "%s", sess_handle);
    g_pw_node_id = node_id;
    fcntl(pw_fd, F_SETFD, FD_CLOEXEC);
    g_pw_fd = pw_fd;
    g_err_log_count = 0;
    pthread_mutex_lock(&g_frame_mutex);
    g_video_w = 0;
    g_video_h = 0;
    g_video_format = 0;
    g_has_slot[0] = false;
    g_has_slot[1] = false;
    g_front_idx = 0;
    g_frame_count = 0;
    pthread_mutex_unlock(&g_frame_mutex);

    g_pw_loop = g_pw.thread_loop_new("ideashare-pwcap", NULL);
    if (!g_pw_loop) goto fail_locked;

    g_pw_ctx = g_pw.context_new(g_pw.thread_loop_get_loop(g_pw_loop), NULL, 0);
    if (!g_pw_ctx) goto fail_locked;

    if (g_pw.thread_loop_start(g_pw_loop) < 0) goto fail_locked;

    g_pw.thread_loop_lock(g_pw_loop);

    int dup_fd = fcntl(g_pw_fd, F_DUPFD_CLOEXEC, 0);
    if (dup_fd < 0) dup_fd = dup(g_pw_fd);
    g_pw_core = g_pw.context_connect_fd(g_pw_ctx, dup_fd, NULL, 0);
    if (!g_pw_core) {
        close(dup_fd);
        g_pw.thread_loop_unlock(g_pw_loop);
        goto fail_locked;
    }

    pw_properties *props = g_pw.properties_new(
        "media.type", "Video",
        "media.category", "Capture",
        "media.role", "Screen",
        NULL);
    g_pw_stream = g_pw.stream_new(g_pw_core, "IdeaShare-Wayland-Capture", props);
    if (!g_pw_stream) {
        g_pw.thread_loop_unlock(g_pw_loop);
        goto fail_locked;
    }

    memset(&g_pw_listener, 0, sizeof(g_pw_listener));
    g_pw.stream_add_listener(g_pw_stream, &g_pw_listener, &g_pw_events, NULL);

    struct pod_buf pb;
    memset(&pb, 0, sizeof(pb));
    uint32_t obj = pod_begin_object(&pb, SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat);
    pod_prop_id(&pb, SPA_FORMAT_mediaType, SPA_MEDIA_TYPE_video);
    pod_prop_id(&pb, SPA_FORMAT_mediaSubtype, SPA_MEDIA_SUBTYPE_raw);
    const uint32_t fmts[4] = {
        SPA_VIDEO_FORMAT_BGRx,
        SPA_VIDEO_FORMAT_BGRA,
        SPA_VIDEO_FORMAT_RGBx,
        SPA_VIDEO_FORMAT_RGBA,
    };
    uint32_t target_fps = get_target_fps();
    pod_prop_enum_ids(&pb, SPA_FORMAT_VIDEO_format, fmts, 4);
    pod_prop_range_rect(&pb, SPA_FORMAT_VIDEO_size, 1920, 1080, 1, 1, 8192, 8192);
    pod_prop_range_frac(&pb, SPA_FORMAT_VIDEO_framerate, 0, 1, 0, 1, 60, 1);
    pod_prop_range_frac(&pb, SPA_FORMAT_VIDEO_maxFramerate, target_fps, 1, 1, 1, 60, 1);
    pod_end_container(&pb, obj);

    const struct spa_pod *params[1] = { (const struct spa_pod *)pb.data };
    int rc = g_pw.stream_connect(
        g_pw_stream,
        PW_DIRECTION_INPUT,
        g_pw_node_id,
        PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS,
        params,
        1);

    g_pw.thread_loop_unlock(g_pw_loop);

    if (rc < 0) {
        pwcap_log("pw_stream_connect failed: %d", rc);
        goto fail_locked;
    }

    g_capture_dpy = my_dpy;
    g_session_starting = false;
    g_session_active = true;
    pwcap_log("PipeWire stream connected (node=%u, capture_dpy=%p)", g_pw_node_id, (void *)my_dpy);
    pthread_mutex_unlock(&g_ctrl_mutex);
    return NULL;

fail_locked:
    if (g_pw_loop) {
        g_pw.thread_loop_stop(g_pw_loop);
        if (g_pw_stream) { g_pw.stream_destroy(g_pw_stream); g_pw_stream = NULL; }
        if (g_pw_core) { g_pw.core_disconnect(g_pw_core); g_pw_core = NULL; }
        if (g_pw_ctx) { g_pw.context_destroy(g_pw_ctx); g_pw_ctx = NULL; }
        g_pw.thread_loop_destroy(g_pw_loop);
        g_pw_loop = NULL;
    }
    if (g_pw_fd >= 0) { close(g_pw_fd); g_pw_fd = -1; }
    if (g_dbus_conn) {
        close_portal_conn(g_dbus_conn, g_portal_session_handle);
        g_dbus_conn = NULL;
        g_portal_session_handle[0] = '\0';
    }
    g_session_starting = false;
    g_session_failed = true;
    pthread_mutex_unlock(&g_ctrl_mutex);
    return NULL;
}

static int ensure_wayland_pipewire_async_locked(Display *dpy) {
    if (g_session_active) return 1;
    if (g_session_starting) return 2;

    if (g_session_failed) {
        if (dpy != g_capture_dpy) {
            g_session_failed = false;
            g_session_attempted = false;
        } else {
            return 0;
        }
    }

    struct portal_thread_arg *arg = (struct portal_thread_arg *)malloc(sizeof(*arg));
    if (!arg) {
        g_session_failed = true;
        return 0;
    }

    g_capture_dpy = dpy;
    g_session_attempted = true;
    g_session_starting = true;
    g_cancel_requested = false;
    uint64_t gen = ++g_session_gen;
    arg->gen = gen;
    arg->dpy = dpy;

    pthread_t tid;
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    int prc = pthread_create(&tid, &attr, wayland_portal_thread, arg);
    pthread_attr_destroy(&attr);
    if (prc != 0) {
        free(arg);
        g_session_starting = false;
        g_session_failed = true;
        pwcap_log("pthread_create(wayland_portal_thread) failed: %d", prc);
        return 0;
    }
    return 2;
}

static void stop_wayland_pipewire_locked(void) {
    if (!g_session_active && !g_session_starting && !g_session_attempted) return;

    pwcap_log("Stopping PipeWire capture session (frames_captured=%llu)", (unsigned long long)g_frame_count);

    g_cancel_requested = true;
    g_session_gen++;

    if (g_pw_loop) {
        g_pw.thread_loop_stop(g_pw_loop);
        if (g_pw_stream) { g_pw.stream_destroy(g_pw_stream); g_pw_stream = NULL; }
        if (g_pw_core) { g_pw.core_disconnect(g_pw_core); g_pw_core = NULL; }
        if (g_pw_ctx) { g_pw.context_destroy(g_pw_ctx); g_pw_ctx = NULL; }
        g_pw.thread_loop_destroy(g_pw_loop);
        g_pw_loop = NULL;
    }
    if (g_pw_fd >= 0) { close(g_pw_fd); g_pw_fd = -1; }

    if (g_dbus_conn) {
        close_portal_conn(g_dbus_conn, g_portal_session_handle);
        g_dbus_conn = NULL;
        g_portal_session_handle[0] = '\0';
    }

    pthread_mutex_lock(&g_frame_mutex);
    g_has_slot[0] = false;
    g_has_slot[1] = false;
    g_frame_w[0] = g_frame_w[1] = 0;
    g_frame_h[0] = g_frame_h[1] = 0;
    g_front_idx = 0;
    g_video_w = 0;
    g_video_h = 0;
    g_video_format = 0;
    pthread_mutex_unlock(&g_frame_mutex);

    g_capture_dpy = NULL;
    g_session_active = false;
    g_session_starting = false;
    g_session_attempted = false;
    g_session_failed = false;
    g_err_log_count = 0;
}

static bool fill_ximage_from_pipewire(XImage *img) {
    if (!img || !img->data || img->width <= 0 || img->height <= 0 || img->bits_per_pixel != 32) {
        return false;
    }

    pthread_mutex_lock(&g_frame_mutex);
    int idx = g_front_idx;
    bool ready = g_has_slot[idx];
    pthread_mutex_unlock(&g_frame_mutex);
    if (!ready) return false;

    uint64_t t0 = monotonic_ns();
    pthread_mutex_lock(&g_buf_lock[idx]);
    uint8_t *src_buf = g_frame_buf[idx];
    uint32_t sw = g_frame_w[idx];
    uint32_t sh = g_frame_h[idx];
    if (!src_buf || sw == 0 || sh == 0) {
        pthread_mutex_unlock(&g_buf_lock[idx]);
        return false;
    }

    uint32_t dw = (uint32_t)img->width;
    uint32_t dh = (uint32_t)img->height;
    int dst_stride = img->bytes_per_line > 0 ? img->bytes_per_line : (int)(dw * 4);
    if ((size_t)dst_stride < (size_t)dw * 4) {
        pthread_mutex_unlock(&g_buf_lock[idx]);
        return false;
    }

    if (sw == dw && sh == dh) {
        if ((size_t)dst_stride == (size_t)dw * 4) {
            memcpy(img->data, src_buf, (size_t)dh * (size_t)dst_stride);
        } else {
            for (uint32_t y = 0; y < dh; y++) {
                memcpy(img->data + (size_t)y * dst_stride, src_buf + (size_t)y * sw * 4, (size_t)dw * 4);
            }
        }
    } else {
        if (!g_scale_xlut || g_scale_xlut_sw != sw || g_scale_xlut_dw != dw) {
            uint32_t *nlut = (uint32_t *)realloc(g_scale_xlut, (size_t)dw * sizeof(uint32_t));
            if (!nlut) {
                pthread_mutex_unlock(&g_buf_lock[idx]);
                return false;
            }
            g_scale_xlut = nlut;
            for (uint32_t x = 0; x < dw; x++) {
                uint32_t sx = (uint32_t)(((uint64_t)x * sw) / dw);
                if (sx >= sw) sx = sw - 1;
                g_scale_xlut[x] = sx;
            }
            g_scale_xlut_sw = sw;
            g_scale_xlut_dw = dw;
        }
        const uint32_t *xlut = g_scale_xlut;
        for (uint32_t y = 0; y < dh; y++) {
            uint32_t sy = (uint32_t)(((uint64_t)y * sh) / dh);
            if (sy >= sh) sy = sh - 1;
            const uint32_t *srow = (const uint32_t *)(src_buf + (size_t)sy * sw * 4);
            uint32_t *drow = (uint32_t *)(img->data + (size_t)y * dst_stride);
            for (uint32_t x = 0; x < dw; x++) {
                drow[x] = srow[xlut[x]];
            }
        }
    }

    pthread_mutex_unlock(&g_buf_lock[idx]);
    uint32_t copy_us = (uint32_t)((monotonic_ns() - t0) / 1000ULL);
    telemetry_record_xshm(copy_us, dw, dh);
    return true;
}

static XImage *create_synthetic_root_ximage(Display *dpy, unsigned int width, unsigned int height) {
    if (!real_XCreateImage || !real_XDefaultVisual || !real_XDefaultScreen || !real_XDefaultDepth) {
        return NULL;
    }
    if (width == 0 || height == 0 || width > 16384 || height > 16384) {
        return NULL;
    }

    int scr = real_XDefaultScreen(dpy);
    Visual *vis = real_XDefaultVisual(dpy, scr);
    int depth = real_XDefaultDepth(dpy, scr);
    if (depth != 24 && depth != 32) depth = 24;

    char *buf = (char *)calloc((size_t)height, (size_t)width * 4);
    if (!buf) return NULL;

    XImage *img = real_XCreateImage(dpy, vis, (unsigned int)depth, 2, 0, buf, width, height, 32, (int)(width * 4));
    if (!img) {
        free(buf);
        return NULL;
    }
    if (img->red_mask == 0 && img->green_mask == 0 && img->blue_mask == 0) {
        img->red_mask   = 0x00ff0000UL;
        img->green_mask = 0x0000ff00UL;
        img->blue_mask  = 0x000000ffUL;
    }
    return img;
}

__attribute__((visibility("default")))
XImage *XGetImage(Display *dpy, Drawable d, int x, int y,
                  unsigned int width, unsigned int height,
                  unsigned long plane_mask, int format) {
    resolve_x11_syms();

    if (is_wayland_capture_enabled() && is_root_window(dpy, d)) {
        XImage *img = create_synthetic_root_ximage(dpy, width, height);
        if (img) {
            fill_ximage_from_pipewire(img);
            pwcap_log("XGetImage(root, %d,%d %ux%u) -> synthesized depth=%d bpp=%d (pw_active=%d)",
                      x, y, width, height, img->depth, img->bits_per_pixel, g_session_active ? 1 : 0);
            return img;
        }
    }

    return real_XGetImage ? real_XGetImage(dpy, d, x, y, width, height, plane_mask, format) : NULL;
}

static void fill_ximage_placeholder(XImage *img) {
    if (!img || !img->data || img->width <= 0 || img->height <= 0 || img->bits_per_pixel != 32) {
        return;
    }
    uint32_t dw = (uint32_t)img->width;
    uint32_t dh = (uint32_t)img->height;
    int dst_stride = img->bytes_per_line > 0 ? img->bytes_per_line : (int)(dw * 4);
    if ((size_t)dst_stride < (size_t)dw * 4) return;
    for (uint32_t y = 0; y < dh; y++) {
        uint8_t *row = (uint8_t *)img->data + (size_t)y * dst_stride;
        uint8_t shade = (uint8_t)(28 + ((y * 24) / (dh ? dh : 1)));
        uint32_t px = 0xFF000000u | ((uint32_t)(shade - 6) << 16) | ((uint32_t)shade << 8) | (uint32_t)(shade + 14);
        uint32_t *row32 = (uint32_t *)row;
        for (uint32_t x = 0; x < dw; x++) {
            row32[x] = px;
        }
    }
}

static bool is_snapshot_caller(void *ret_addr, bool *is_live_capture_out) {
    *is_live_capture_out = false;
    Dl_info dli;
    memset(&dli, 0, sizeof(dli));
    if (ret_addr && dladdr(ret_addr, &dli) && dli.dli_sname) {
        if (strstr(dli.dli_sname, "CapturePicture") != NULL) {
            return true;
        }
        if (strstr(dli.dli_sname, "ScreenCaptureProcess") != NULL) {
            *is_live_capture_out = true;
            return false;
        }
    }
    return false;
}

__attribute__((visibility("default")))
Bool XShmGetImage(Display *dpy, Drawable d, XImage *image, int x, int y, unsigned long plane_mask) {
    resolve_x11_syms();

    if (is_wayland_capture_enabled() && is_root_window(dpy, d)) {
        bool is_live = false;
        bool is_snapshot = is_snapshot_caller(__builtin_return_address(0), &is_live);

        if (is_snapshot) {
            if (!fill_ximage_from_pipewire(image)) {
                fill_ximage_placeholder(image);
            }
            pwcap_log("XShmGetImage(root, CapturePicture thumbnail %dx%d) -> served without portal",
                      image ? image->width : 0, image ? image->height : 0);
            return 1;
        }

        pthread_mutex_lock(&g_ctrl_mutex);
        if (!g_session_active && !g_session_starting && !is_live) {
            if (g_probe_dpy != dpy) {
                g_probe_dpy = dpy;
                pthread_mutex_unlock(&g_ctrl_mutex);
                fill_ximage_placeholder(image);
                return 1;
            }
        }
        int state = ensure_wayland_pipewire_async_locked(dpy);
        pthread_mutex_unlock(&g_ctrl_mutex);

        if (state == 1) {
            if (fill_ximage_from_pipewire(image)) {
                return 1;
            }
            if (image && image->data && image->width > 0 && image->height > 0 && image->bits_per_pixel == 32) {
                return 1;
            }
        } else if (state == 2) {
            if (image && image->data && image->width > 0 && image->height > 0 && image->bits_per_pixel == 32) {
                return 1;
            }
        }
        return 0;
    }

    return real_XShmGetImage ? real_XShmGetImage(dpy, d, image, x, y, plane_mask) : 0;
}

__attribute__((visibility("default")))
Bool XShmDetach(Display *dpy, void *shminfo) {
    resolve_x11_syms();
    if (is_wayland_capture_enabled()) {
        pthread_mutex_lock(&g_ctrl_mutex);
        if (g_probe_dpy == dpy) g_probe_dpy = NULL;
        if (g_capture_dpy != NULL && dpy == g_capture_dpy) {
            stop_wayland_pipewire_locked();
        }
        pthread_mutex_unlock(&g_ctrl_mutex);
    }
    return real_XShmDetach ? real_XShmDetach(dpy, shminfo) : 0;
}

__attribute__((visibility("default")))
int XCloseDisplay(Display *dpy) {
    resolve_x11_syms();
    if (is_wayland_capture_enabled()) {
        pthread_mutex_lock(&g_ctrl_mutex);
        if (g_probe_dpy == dpy) g_probe_dpy = NULL;
        if (g_capture_dpy != NULL && dpy == g_capture_dpy) {
            stop_wayland_pipewire_locked();
        }
        pthread_mutex_unlock(&g_ctrl_mutex);
    }
    return real_XCloseDisplay ? real_XCloseDisplay(dpy) : 0;
}

typedef int (*fn_setsockopt)(int, int, int, const void *, socklen_t);
static fn_setsockopt real_setsockopt_fn = NULL;

__attribute__((visibility("default")))
int setsockopt(int sockfd, int level, int optname, const void *optval, socklen_t optlen) {
    if (!real_setsockopt_fn) {
        real_setsockopt_fn = (fn_setsockopt)dlvsym(RTLD_NEXT, "setsockopt", "GLIBC_2.2.5");
        if (!real_setsockopt_fn) real_setsockopt_fn = (fn_setsockopt)dlsym(RTLD_NEXT, "setsockopt");
        if (!real_setsockopt_fn) {
            void *hc = dlopen("libc.so.6", RTLD_LAZY | RTLD_LOCAL);
            if (hc) {
                real_setsockopt_fn = (fn_setsockopt)dlvsym(hc, "setsockopt", "GLIBC_2.2.5");
                if (!real_setsockopt_fn) real_setsockopt_fn = (fn_setsockopt)dlsym(hc, "setsockopt");
            }
        }
    }
    if (!real_setsockopt_fn) {
        errno = ENOSYS;
        return -1;
    }

    if (level == SOL_SOCKET && optname == SO_SNDBUF && optval && optlen == (socklen_t)sizeof(int)) {
        int sock_type = 0;
        socklen_t tlen = sizeof(sock_type);
        if (getsockopt(sockfd, SOL_SOCKET, SO_TYPE, &sock_type, &tlen) == 0 && sock_type == SOCK_DGRAM) {
            int requested = *(const int *)optval;
            int min_sndbuf = 524288;
            const char *env_sb = getenv("IDEASHARE_UDP_SNDBUF");
            if (env_sb && env_sb[0]) {
                int v = atoi(env_sb);
                min_sndbuf = (v >= 0) ? v : 524288;
            }
            if (min_sndbuf > 0 && requested < min_sndbuf) {
                int rc = real_setsockopt_fn(sockfd, level, optname, &min_sndbuf, (socklen_t)sizeof(min_sndbuf));
                if (rc == 0) {
                    pwcap_log("UDP SO_SNDBUF tuned: fd=%d %d -> %d bytes", sockfd, requested, min_sndbuf);
                    return 0;
                }
            }
        }
    }
    return real_setsockopt_fn(sockfd, level, optname, optval, optlen);
}

__attribute__((destructor))
static void pwcap_fini(void) {
    pthread_mutex_lock(&g_ctrl_mutex);
    stop_wayland_pipewire_locked();
    pthread_mutex_unlock(&g_ctrl_mutex);
    for (int i = 0; i < 2; i++) {
        pthread_mutex_lock(&g_buf_lock[i]);
        free(g_frame_buf[i]);
        g_frame_buf[i] = NULL;
        g_frame_cap[i] = 0;
        if (i == 0) {
            free(g_scale_xlut);
            g_scale_xlut = NULL;
            g_scale_xlut_sw = 0;
            g_scale_xlut_dw = 0;
        }
        pthread_mutex_unlock(&g_buf_lock[i]);
    }
    pthread_mutex_lock(&g_tel_mutex);
    if (g_tel_fp) {
        fclose(g_tel_fp);
        g_tel_fp = NULL;
    }
    pthread_mutex_unlock(&g_tel_mutex);
    pthread_mutex_lock(&g_log_mutex);
    if (g_log_fp) {
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
    pthread_mutex_unlock(&g_log_mutex);
}
