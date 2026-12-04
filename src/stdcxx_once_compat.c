#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint8_t functor[16];
    bool (*manager)(void *dest, const void *source, int op);
    void (*invoker)(const void *functor);
} libstdcxx_function_void;

typedef struct {
    pthread_mutex_t *device;
    bool owns;
    uint8_t pad[7];
} libstdcxx_unique_lock;

enum {
    STD_FUNC_DESTROY_FUNCTOR = 3
};

static pthread_mutex_t g_once_mutex = PTHREAD_MUTEX_INITIALIZER;
static libstdcxx_unique_lock *g_once_functor_lock_ptr = NULL;

__attribute__((visibility("default")))
libstdcxx_function_void _ZSt14__once_functor = { {0}, NULL, NULL };

__attribute__((visibility("default")))
pthread_mutex_t *_ZSt16__get_once_mutexv(void) {
    return &g_once_mutex;
}

__attribute__((visibility("default")))
void _ZSt27__set_once_functor_lock_ptrPSt11unique_lockISt5mutexE(libstdcxx_unique_lock *lock_ptr) {
    g_once_functor_lock_ptr = lock_ptr;
}

__attribute__((visibility("default")))
void __once_proxy(void) {
    if (g_once_functor_lock_ptr != NULL) {
        libstdcxx_function_void fn = _ZSt14__once_functor;
        memset(&_ZSt14__once_functor, 0, sizeof(_ZSt14__once_functor));

        libstdcxx_unique_lock *lock_ptr = g_once_functor_lock_ptr;
        g_once_functor_lock_ptr = NULL;
        if (lock_ptr && lock_ptr->owns && lock_ptr->device) {
            lock_ptr->owns = false;
            pthread_mutex_unlock(lock_ptr->device);
        }

        if (fn.invoker) {
            fn.invoker(&fn.functor);
        }
        if (fn.manager) {
            fn.manager(&fn.functor, &fn.functor, STD_FUNC_DESTROY_FUNCTOR);
        }
        return;
    }

    typedef void (*fn_once_proxy)(void);
    static fn_once_proxy real_once_proxy = NULL;
    if (!real_once_proxy) {
        real_once_proxy = (fn_once_proxy)dlsym(RTLD_NEXT, "__once_proxy");
    }
    if (real_once_proxy) {
        real_once_proxy();
    }
}
