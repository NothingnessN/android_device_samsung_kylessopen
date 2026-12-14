/*
 * CM13 compatibility layer for the Samsung ICS camera HAL
 * (camera.msm7x27a.so on the S5K4ECGX sensor).
 *
 * Two separate problems are solved here:
 *
 * 1. Private C++ ABI used by the prebuilt blob
 *    - VectorImpl/SortedVectorImpl used to export their eight reserved
 *      virtual slots (NEEDS_VECTORIMPL_SYMBOLS in CM11).
 *    - MemoryBase's constructor used "long" for the offset (Elj) instead of
 *      bionic's ssize_t (Eij); both are 32-bit on this ABI.
 *    - The camera HAL uses MemoryHeapPmem, which CM13 no longer builds.
 *
 * 2. The blob ships an empty HAL_MODULE_INFO_SYM ("HMI"): its 128-byte
 *    hw_module_t is all zeroes in .data. The blob's real method table
 *    (get_number_of_cameras, get_camera_info, methods->open) sits right
 *    after it. We therefore hide the broken symbol by renaming it in the
 *    blob's .dynstr and export a valid HMI from this library, which the
 *    camera blob depends on (its unused libexpat NEEDED slot was rewritten
 *    to libcamsh.so). libhardware's dlsym(handle, "HMI") walks the
 *    dependency list, so this instance is found.
 *
 * The exported HMI forwards to the blob's real entry points. They are
 * looked up lazily from the already-loaded blob so that this library has
 * no link-time dependency cycle with camera.msm7x27a.so.
 */

#define LOG_TAG "libcamsh"

#include <dlfcn.h>
#include <errno.h>
#include <new>
#include <stddef.h>
#include <string.h>

#include <log/log.h>

#include <hardware/camera_common.h>
#include <hardware/camera.h>
#include <binder/MemoryBase.h>
#include <binder/IMemory.h>
#include <utils/RefBase.h>

#define CAMERA_BLOB_PATH "/system/lib/hw/camera.msm7x27a.so"

/* The blob stores its method table immediately after the 128-byte
 * hw_module_t; make sure the CM13 struct keeps the same offsets. */
static_assert(offsetof(camera_module_t, get_number_of_cameras) ==
              sizeof(hw_module_t), "camera_module_t ABI mismatch");
static_assert(offsetof(camera_module_t, get_camera_info) ==
              sizeof(hw_module_t) + sizeof(void*), "camera_module_t ABI mismatch");

namespace android {

/* ------------------------------------------------------------------ */
/* Legacy libutils / libbinder ABI                                     */
/* ------------------------------------------------------------------ */

/* The reserved slots are never called at runtime; they only have to exist so
 * the loader can resolve the blob's relocations. */
extern "C" {
#define CAMSHIM_VECTOR_SLOT(n) \
    void camshim_vector_reserved_##n(void) \
        __asm__("_ZN7android10VectorImpl19reservedVectorImpl" #n "Ev"); \
    void camshim_vector_reserved_##n(void) {}
CAMSHIM_VECTOR_SLOT(1)
CAMSHIM_VECTOR_SLOT(2)
CAMSHIM_VECTOR_SLOT(3)
CAMSHIM_VECTOR_SLOT(4)
CAMSHIM_VECTOR_SLOT(5)
CAMSHIM_VECTOR_SLOT(6)
CAMSHIM_VECTOR_SLOT(7)
CAMSHIM_VECTOR_SLOT(8)
#undef CAMSHIM_VECTOR_SLOT

#define CAMSHIM_SORTED_SLOT(n) \
    void camshim_sorted_reserved_##n(void) \
        __asm__("_ZN7android16SortedVectorImpl25reservedSortedVectorImpl" #n "Ev"); \
    void camshim_sorted_reserved_##n(void) {}
CAMSHIM_SORTED_SLOT(1)
CAMSHIM_SORTED_SLOT(2)
CAMSHIM_SORTED_SLOT(3)
CAMSHIM_SORTED_SLOT(4)
CAMSHIM_SORTED_SLOT(5)
CAMSHIM_SORTED_SLOT(6)
CAMSHIM_SORTED_SLOT(7)
CAMSHIM_SORTED_SLOT(8)
#undef CAMSHIM_SORTED_SLOT
} /* extern "C" */

/* Long-offset MemoryBase constructor used by the ICS blob. */
void camshim_memorybase_ctor(MemoryBase* self,
        const sp<IMemoryHeap>& heap, long offset, unsigned int size)
        __asm__("_ZN7android10MemoryBaseC1ERKNS_2spINS_11IMemoryHeapEEElj");

void camshim_memorybase_ctor(MemoryBase* self,
        const sp<IMemoryHeap>& heap, long offset, unsigned int size)
{
    new (self) MemoryBase(heap, offset, size);
}

} // namespace android

/* ------------------------------------------------------------------ */
/* Forwarders into the real blob                                       */
/* ------------------------------------------------------------------ */

static void* cam_blob_handle()
{
    static void* handle = NULL;
    if (handle == NULL) {
        handle = dlopen(CAMERA_BLOB_PATH, RTLD_NOW | RTLD_LOCAL);
        if (handle == NULL) {
            ALOGE("libcamsh: cannot reopen camera blob: %s", dlerror());
        }
    }
    return handle;
}

static int camshim_get_number_of_cameras(void)
{
    typedef int (*fn_t)(void);
    static fn_t fn = NULL;
    if (fn == NULL) {
        fn = reinterpret_cast<fn_t>(dlsym(cam_blob_handle(), "get_number_of_cameras"));
    }
    return fn ? fn() : 0;
}

static int camshim_get_camera_info(int camera_id, struct camera_info* info)
{
    typedef int (*fn_t)(int, struct camera_info*);
    static fn_t fn = NULL;
    if (fn == NULL) {
        fn = reinterpret_cast<fn_t>(dlsym(cam_blob_handle(), "get_camera_info"));
    }
    if (fn == NULL || info == NULL) {
        return -ENODEV;
    }
    /* The ICS camera_info only has facing and orientation. Zero the modern
     * structure first so device_version/static metadata are never garbage,
     * and advertise the HAL1 device API to CM13. */
    memset(info, 0, sizeof(*info));
    int ret = fn(camera_id, info);
    info->device_version = CAMERA_DEVICE_API_VERSION_1_0;
    return ret;
}

// The software encoder needs raw frames. This HAL defaults to raw mode,
// but advertises Qualcomm metadata buffers which the encoder cannot import.
static camera_device_ops_t raw_ops[2];
struct RecordingState {
    camera_device_t* camera;
    camera_device_ops_t* original;
    camera_data_timestamp_callback deliver;
    camera_request_memory allocate;
};
static RecordingState recording[2];

// The HAL waits for its PMEM buffer while Stagefright queues multiple frames.
// Give the encoder its own tightly packed copy and return PMEM immediately.
template<int Id>
static void forward_frame(int64_t ts, int32_t msg, const camera_memory_t* data,
                          unsigned index, void* user) {
    RecordingState& state = recording[Id];
    if (!data || !data->data) return;
    // The HAL allocates one page-aligned PMEM region per QVGA frame.
    // Stagefright copies the entire IMemory into a 115200-byte input buffer.
    const size_t size = 320 * 240 * 3 / 2;
    camera_memory_t* copy = index == 0 && data->size >= size && state.allocate
            ? state.allocate(-1, size, 1, user) : NULL;
    if (copy && copy->data && copy->size >= size) {
        memcpy(copy->data, data->data, size);
        state.deliver(ts, msg, copy, 0, user);
    }
    if (copy) copy->release(copy);
    state.original->release_recording_frame(state.camera, data->data);
}

template<int Id>
static void wrap_callbacks(camera_device_t* c, camera_notify_callback notify,
        camera_data_callback data, camera_data_timestamp_callback timestamp,
        camera_request_memory allocate, void* user) {
    RecordingState& state = recording[Id];
    state.deliver = timestamp;
    state.allocate = allocate;
    state.original->set_callbacks(c, notify, data,
            timestamp ? forward_frame<Id> : NULL, allocate, user);
}

static void release_copy(camera_device_t*, const void*) {
    // CameraService owns the copied IMemory until its last reference goes away.
}

static int camshim_camera_open(const struct hw_module_t* module,
        const char* id, struct hw_device_t** device)
{
    typedef int (*fn_t)(const struct hw_module_t*, const char*, struct hw_device_t**);
    static fn_t fn = NULL;
    if (fn == NULL) {
        fn = reinterpret_cast<fn_t>(dlsym(cam_blob_handle(), "camera_device_open"));
    }
    if (!fn || !id || !device || (strcmp(id, "0") && strcmp(id, "1")))
        return -ENODEV;
    int result = fn(module, id, device);
    if (result != 0 || !*device) return result ? result : -ENODEV;
    camera_device_t* camera = reinterpret_cast<camera_device_t*>(*device);
    camera_device_ops_t& ops = raw_ops[id[0] - '0'];
    ops = *camera->ops;
    RecordingState& state = recording[id[0] - '0'];
    state.camera = camera;
    state.original = camera->ops;
    ops.set_callbacks = id[0] == '0' ? wrap_callbacks<0> : wrap_callbacks<1>;
    ops.release_recording_frame = release_copy;
    if (ops.store_meta_data_in_buffers)
        ops.store_meta_data_in_buffers(camera, 0);
    ops.store_meta_data_in_buffers = NULL;
    camera->ops = &ops;
    return 0;
}

static struct hw_module_methods_t camshim_module_methods = {
    camshim_camera_open,
};

extern "C" {
__attribute__((visibility("default"))) camera_module_t HMI = {
    /* common */
    {
        HARDWARE_MODULE_TAG,
        CAMERA_MODULE_API_VERSION_1_0,
        0,                          /* hal_api_version, as in the ICS blob */
        "camera",
        "Qcamera",
        "Qcom",
        &camshim_module_methods,
        NULL,                       /* dso, filled by libhardware */
        { 0 },
    },
    /* get_number_of_cameras */
    camshim_get_number_of_cameras,
    /* get_camera_info */
    camshim_get_camera_info,
    /* remaining 2.x members stay zero; module_api_version is 1.0 */
};
} /* extern "C" */
