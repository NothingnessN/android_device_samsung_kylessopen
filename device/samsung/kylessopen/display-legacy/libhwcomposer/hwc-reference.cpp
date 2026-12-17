/* Minimal CPU-copy HWC 1.0 for the GT-S7560. MDP copybit is disabled until
 * the MDP3 PPP completion and interruption contract can be handled safely. */
#define LOG_TAG "kylessopen-hwc"

#include <errno.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include <EGL/egl.h>
#include <GLES/gl.h>
#include <cutils/log.h>
#include <cutils/properties.h>
#include <hardware/gralloc.h>
#include <hardware/fb.h>
#include <hardware/hardware.h>
#include <hardware/hwcomposer.h>
#include <linux/fb.h>

#include <genlock.h>
#include "gralloc_priv.h"

#define CPU_BREAKER_CONSECUTIVE 3

struct hwc_context_t {
    hwc_composer_device_1_t device;
    framebuffer_device_t *fb;
    int fbFd;
    hwc_procs_t const *procs;
    pthread_t vsyncThread;
    pthread_mutex_t lock;
    bool vsyncEnabled;
    bool stopVsync;
    bool requested;
    bool blanked;
    bool breaker;
    int candidate;
    uint64_t eligible;
    uint64_t cpuCopies;
    uint64_t cpuCopyNanoseconds;
    uint64_t lostFrames;
    uint64_t breakerTrips;
    uint32_t consecutiveFailures;
};

static int hwc_open(const hw_module_t *module, const char *name,
                    hw_device_t **device);

static hw_module_methods_t moduleMethods = { hwc_open };

hwc_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = HWC_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = HWC_HARDWARE_MODULE_ID,
        .name = "GT-S7560 CPU HWC",
        .author = "kylessopen",
        .methods = &moduleMethods,
        .dso = NULL,
        .reserved = { 0 },
    },
};

static hwc_context_t *context(hwc_composer_device_1_t *device) {
    return reinterpret_cast<hwc_context_t *>(device);
}

static uint64_t monotonicNs() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1000000000ULL + ts.tv_nsec;
}

static bool eligibleLayer(hwc_context_t *ctx, const hwc_layer_1_t &layer,
                          size_t index, size_t count) {
    if (index + 1 != count || !layer.handle ||
        layer.compositionType == HWC_BACKGROUND ||
        layer.compositionType == HWC_SIDEBAND ||
        layer.blending != HWC_BLENDING_NONE || layer.transform != 0)
        return false;

    const private_handle_t *source =
            private_handle_t::dynamicCast(layer.handle);
    if (!source || (source->format != HAL_PIXEL_FORMAT_RGBA_8888 &&
                    source->format != HAL_PIXEL_FORMAT_RGBX_8888 &&
                    source->format != HAL_PIXEL_FORMAT_RGB_565) ||
        source->width != static_cast<int>(ctx->fb->width) ||
        source->height != static_cast<int>(ctx->fb->height) ||
        source->format != ctx->fb->format ||
        (source->flags & (private_handle_t::PRIV_FLAGS_SECURE_BUFFER |
                          private_handle_t::PRIV_FLAGS_NOT_MAPPED)))
        return false;

    const hwc_rect_t &crop = layer.sourceCrop;
    const hwc_rect_t &frame = layer.displayFrame;
    return crop.left == 0 && crop.top == 0 &&
           crop.right == source->width && crop.bottom == source->height &&
           frame.left == 0 && frame.top == 0 &&
           frame.right == static_cast<int>(ctx->fb->width) &&
           frame.bottom == static_cast<int>(ctx->fb->height);
}

static int hwc_prepare(hwc_composer_device_1_t *device, size_t displayCount,
                       hwc_display_contents_1_t **displays) {
    hwc_context_t *ctx = context(device);
    char property[PROPERTY_VALUE_MAX];
    property_get("debug.kyle.hwc", property, "0");
    ctx->requested = property[0] == '1' && property[1] == '\0';
    ctx->candidate = -1;
    if (displayCount != 1 || !displays || !displays[0]) return 0;

    hwc_display_contents_1_t *list = displays[0];
    for (size_t i = 0; i < list->numHwLayers; ++i) {
        if (list->hwLayers[i].compositionType != HWC_BACKGROUND)
            list->hwLayers[i].compositionType = HWC_FRAMEBUFFER;
    }
    if (!ctx->requested || ctx->breaker || ctx->blanked) return 0;

    for (size_t i = 0; i < list->numHwLayers; ++i) {
        if (eligibleLayer(ctx, list->hwLayers[i], i, list->numHwLayers)) {
            ctx->candidate = static_cast<int>(i);
            list->hwLayers[i].compositionType = HWC_OVERLAY;
            ++ctx->eligible;
            break;
        }
    }
    return 0;
}

static int copyFramebuffer(const private_handle_t *source,
                           private_handle_t *target, uint32_t targetStride) {
    if (genlock_lock_buffer(const_cast<private_handle_t *>(source),
                            GENLOCK_READ_LOCK, GENLOCK_MAX_TIMEOUT) !=
        GENLOCK_NO_ERROR)
        return -EIO;
    if (genlock_lock_buffer(target, GENLOCK_WRITE_LOCK,
                            GENLOCK_MAX_TIMEOUT) != GENLOCK_NO_ERROR) {
        genlock_unlock_buffer(const_cast<private_handle_t *>(source));
        return -EIO;
    }

    int result = 0;
    if (!source->base || !target->base ||
        targetStride != static_cast<uint32_t>(source->width)) {
        result = -EINVAL;
    } else {
        const uint32_t bpp = source->format == HAL_PIXEL_FORMAT_RGB_565 ? 2 : 4;
        const size_t rowBytes = static_cast<size_t>(source->width) * bpp;
        unsigned char *dst = reinterpret_cast<unsigned char *>(target->base);
        const unsigned char *src =
                reinterpret_cast<const unsigned char *>(source->base);
        for (int row = 0; row < source->height; ++row) {
            memcpy(dst, src, rowBytes);
            dst += targetStride * bpp;
            src += rowBytes;
        }
    }

    const genlock_status_t dstUnlock = genlock_unlock_buffer(target);
    const genlock_status_t srcUnlock =
            genlock_unlock_buffer(const_cast<private_handle_t *>(source));
    if (dstUnlock != GENLOCK_NO_ERROR || srcUnlock != GENLOCK_NO_ERROR)
        result = -EIO;
    return result;
}

static int hwc_set(hwc_composer_device_1_t *device, size_t displayCount,
                   hwc_display_contents_1_t **displays) {
    hwc_context_t *ctx = context(device);
    if (displayCount != 1 || !displays || !displays[0]) return -EINVAL;
    hwc_display_contents_1_t *list = displays[0];
    if (!list->dpy || !list->sur) return 0;

    if (!ctx->requested || ctx->breaker || ctx->blanked || ctx->candidate < 0 ||
        static_cast<size_t>(ctx->candidate) >= list->numHwLayers) {
        return eglSwapBuffers(static_cast<EGLDisplay>(list->dpy),
                              static_cast<EGLSurface>(list->sur))
               ? 0 : HWC_EGL_ERROR;
    }

    hwc_layer_1_t &layer = list->hwLayers[ctx->candidate];
    const private_handle_t *source =
            private_handle_t::dynamicCast(layer.handle);
    typedef EGLClientBuffer (*get_render_buffer_fn)(EGLDisplay, EGLSurface);
    get_render_buffer_fn getRenderBuffer =
            reinterpret_cast<get_render_buffer_fn>(
                    dlsym(RTLD_DEFAULT, "eglGetRenderBufferANDROID"));
    android_native_buffer_t *nativeBuffer = source && getRenderBuffer ?
            static_cast<android_native_buffer_t *>(
                    getRenderBuffer(static_cast<EGLDisplay>(list->dpy),
                                    static_cast<EGLSurface>(list->sur))) : NULL;
    private_handle_t *target = nativeBuffer ?
            private_handle_t::dynamicCast(nativeBuffer->handle) : NULL;
    if (!source || !target ||
        nativeBuffer->stride != source->width ||
        target->width != source->width || target->height != source->height ||
        target->format != source->format || target->base == source->base) {
        ++ctx->lostFrames;
        ALOGE("lost frame: CPU HWC render target validation failed");
        return 0;
    }

    glFinish();
    const uint64_t start = monotonicNs();
    const int result = copyFramebuffer(source, target, nativeBuffer->stride);
    ctx->cpuCopyNanoseconds += monotonicNs() - start;
    if (result != 0) {
        ++ctx->lostFrames;
        ++ctx->consecutiveFailures;
        ALOGE("lost frame: genlock-protected CPU copy failed (%d)", result);
        if (!ctx->breaker && ctx->consecutiveFailures >= CPU_BREAKER_CONSECUTIVE) {
            ctx->breaker = true;
            ++ctx->breakerTrips;
            ALOGE("CPU HWC circuit breaker opened; forcing GLES passthrough");
        }
        return 0;
    }

    ++ctx->cpuCopies;
    ctx->consecutiveFailures = 0;
    return eglSwapBuffers(static_cast<EGLDisplay>(list->dpy),
                          static_cast<EGLSurface>(list->sur))
           ? 0 : HWC_EGL_ERROR;
}

static int hwc_event_control(hwc_composer_device_1_t *device, int display,
                             int event, int enabled) {
    if (display != HWC_DISPLAY_PRIMARY || event != HWC_EVENT_VSYNC ||
        (enabled != 0 && enabled != 1)) return -EINVAL;
    hwc_context_t *ctx = context(device);
    pthread_mutex_lock(&ctx->lock);
    ctx->vsyncEnabled = enabled != 0;
    pthread_mutex_unlock(&ctx->lock);
    return 0;
}

static void *vsyncLoop(void *opaque) {
    hwc_context_t *ctx = static_cast<hwc_context_t *>(opaque);
    uint64_t next = monotonicNs();
    const uint64_t period = 16666667ULL;
    for (;;) {
        pthread_mutex_lock(&ctx->lock);
        const bool stop = ctx->stopVsync;
        const bool enabled = ctx->vsyncEnabled;
        const hwc_procs_t *procs = ctx->procs;
        pthread_mutex_unlock(&ctx->lock);
        if (stop) break;
        next += period;
        if (enabled && procs && procs->vsync)
            procs->vsync(procs, HWC_DISPLAY_PRIMARY,
                         static_cast<int64_t>(next));
        if (next < monotonicNs()) next = monotonicNs();
        const struct timespec deadline = {
            static_cast<time_t>(next / 1000000000ULL),
            static_cast<long>(next % 1000000000ULL)
        };
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &deadline, NULL);
    }
    return NULL;
}

static void hwc_register_procs(hwc_composer_device_1_t *device,
                               hwc_procs_t const *procs) {
    hwc_context_t *ctx = context(device);
    pthread_mutex_lock(&ctx->lock);
    ctx->procs = procs;
    pthread_mutex_unlock(&ctx->lock);
}

static int hwc_blank(hwc_composer_device_1_t *device, int display, int blank) {
    hwc_context_t *ctx = context(device);
    if (display != HWC_DISPLAY_PRIMARY || (blank != 0 && blank != 1))
        return -EINVAL;
    if (ioctl(ctx->fbFd, FBIOBLANK,
              blank ? FB_BLANK_POWERDOWN : FB_BLANK_UNBLANK) < 0)
        return -errno;
    ctx->blanked = blank != 0;
    return 0;
}

static int hwc_query(hwc_composer_device_1_t *, int what, int *value) {
    if (!value || what != HWC_BACKGROUND_LAYER_SUPPORTED) return -EINVAL;
    *value = 0;
    return 0;
}

static void hwc_dump(hwc_composer_device_1_t *device, char *buffer,
                     int length) {
    if (!buffer || length <= 0) return;
    hwc_context_t *ctx = context(device);
    snprintf(buffer, length,
             "GT-S7560 CPU HWC 1.0 (MDP disabled)\n"
             "  requested=%s active=%s blanked=%s circuit_breaker=%s\n"
             "  eligible=%llu cpu_copies=%llu cpu_copy_time_ns=%llu\n"
             "  lost_frames=%llu breaker_trips=%llu\n",
             ctx->requested ? "on" : "off",
             ctx->requested && !ctx->breaker && !ctx->blanked ? "on" : "off",
             ctx->blanked ? "yes" : "no", ctx->breaker ? "open" : "closed",
             static_cast<unsigned long long>(ctx->eligible),
             static_cast<unsigned long long>(ctx->cpuCopies),
             static_cast<unsigned long long>(ctx->cpuCopyNanoseconds),
             static_cast<unsigned long long>(ctx->lostFrames),
             static_cast<unsigned long long>(ctx->breakerTrips));
}

static int hwc_close(hw_device_t *device) {
    hwc_context_t *ctx = reinterpret_cast<hwc_context_t *>(device);
    pthread_mutex_lock(&ctx->lock);
    ctx->stopVsync = true;
    pthread_mutex_unlock(&ctx->lock);
    if (ctx->vsyncThread) pthread_join(ctx->vsyncThread, NULL);
    if (ctx->fb) framebuffer_close(ctx->fb);
    if (ctx->fbFd >= 0) close(ctx->fbFd);
    free(ctx);
    return 0;
}

static int hwc_open(const hw_module_t *module, const char *name,
                    hw_device_t **device) {
    if (!name || strcmp(name, HWC_HARDWARE_COMPOSER) || !device)
        return -EINVAL;
    hwc_context_t *ctx = static_cast<hwc_context_t *>(calloc(1, sizeof(*ctx)));
    if (!ctx) return -ENOMEM;
    ctx->fbFd = -1;
    pthread_mutex_init(&ctx->lock, NULL);

    const hw_module_t *gralloc = NULL;
    int status = hw_get_module(GRALLOC_HARDWARE_MODULE_ID, &gralloc);
    if (status == 0) status = framebuffer_open(gralloc, &ctx->fb);
    if (status == 0) ctx->fbFd = open("/dev/graphics/fb0", O_RDWR | O_CLOEXEC);
    if (status == 0 && ctx->fbFd < 0) status = -errno;
    if (status < 0) {
        hwc_close(&ctx->device.common);
        return status;
    }

    ctx->device.common.tag = HARDWARE_DEVICE_TAG;
    ctx->device.common.version = HWC_DEVICE_API_VERSION_1_0;
    ctx->device.common.module = const_cast<hw_module_t *>(module);
    ctx->device.common.close = hwc_close;
    ctx->device.prepare = hwc_prepare;
    ctx->device.set = hwc_set;
    ctx->device.eventControl = hwc_event_control;
    ctx->device.blank = hwc_blank;
    ctx->device.registerProcs = hwc_register_procs;
    ctx->device.query = hwc_query;
    ctx->device.dump = hwc_dump;
    const int threadError = pthread_create(&ctx->vsyncThread, NULL,
                                           vsyncLoop, ctx);
    if (threadError != 0) {
        hwc_close(&ctx->device.common);
        return -threadError;
    }
    *device = &ctx->device.common;
    ALOGI("GT-S7560 CPU HWC 1.0 opened; MDP disabled; debug.kyle.hwc defaults off");
    return 0;
}
