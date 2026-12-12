/*
 * UNBUILT / UNVERIFIED.
 *
 * Compatibility shim for the stock GT-S7560 ICS eglsubAndroid.so, which calls
 * android::SurfaceComposerClient::getDisplayInfo(int, DisplayInfo*) and reads
 * xdpi/ydpi at byte offsets +52/+56 of a 60-byte ICS-layout DisplayInfo.
 * CM13 no longer exports that overload and uses a different, smaller
 * DisplayInfo, so the blob must be given the legacy object explicitly.
 * See eglsub-disasm.txt for the instruction-level evidence.
 *
 * The shim is loaded by prefix-matching the requester through the CM13 linker
 * environment variable:
 *   LD_SHIM_LIBS=/system/lib/egl/eglsubAndroid.so|/system/lib/libdisplayinfoshim.so
 * It deliberately does not call back into SurfaceFlinger. During
 * SurfaceFlinger::init the compositor calls into its own EGL loader before the
 * display is set up, so a Binder round-trip to SurfaceFlinger from this shim
 * can deadlock. Constants from the board configuration are used for now; a
 * verified SurfaceFlinger-backed path is later work.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace {

// Board values for the GT-S7560 panel and the CM13 product overlay.
const uint32_t kWidth = 480;
const uint32_t kHeight = 800;
const float kFps = 60.0f;
const float kDensity = 240.0f;   // ro.sf.lcd_density
const float kXdpi = 240.0f;      // TODO: measure the real panel DPI
const float kYdpi = 240.0f;

// LP32 ICS struct PixelFormatInfo. Only the size matters to the blob, but the
// sizeof(PixelFormatInfo) value it writes back (32) is encoded in version.
struct LegacyPixelFormatInfo {
    uint32_t version;
    int32_t format;
    uint32_t bytesPerPixel;
    uint32_t bitsPerPixel;
    struct {
        uint8_t h;
        uint8_t l;
    } cinfo[4];
    uint8_t components;
    uint8_t reserved0[3];
    uint32_t reserved1;
};

// LP32 ICS struct DisplayInfo; 60 bytes, xdpi at +52 and ydpi at +56.
struct LegacyDisplayInfo {
    uint32_t w;
    uint32_t h;
    LegacyPixelFormatInfo pixelFormatInfo;
    uint8_t orientation;
    uint8_t reserved[3];
    float fps;
    float density;
    float xdpi;
    float ydpi;
};

static_assert(sizeof(LegacyPixelFormatInfo) == 32, "PixelFormatInfo must be 32 bytes");
static_assert(sizeof(LegacyDisplayInfo) == 60, "DisplayInfo must be 60 bytes");
static_assert(offsetof(LegacyDisplayInfo, xdpi) == 52, "xdpi must be at +52");
static_assert(offsetof(LegacyDisplayInfo, ydpi) == 56, "ydpi must be at +56");

}  // namespace

// The exact undefined symbol in eglsubAndroid.so:
//   _ZN7android21SurfaceComposerClient14getDisplayInfoEiPNS_11DisplayInfoE
extern "C" int kylessopen_legacy_get_display_info(int display, void* out)
    __asm__("_ZN7android21SurfaceComposerClient14getDisplayInfoEiPNS_11DisplayInfoE");

extern "C" int kylessopen_legacy_get_display_info(int display, void* out) {
    if (out == nullptr) {
        return -22;  // -EINVAL
    }
    if (display != 0) {
        return -22;  // Only the built-in primary display is described.
    }

    LegacyDisplayInfo* info = static_cast<LegacyDisplayInfo*>(out);
    memset(info, 0, sizeof(*info));

    info->w = kWidth;
    info->h = kHeight;

    // PIXEL_FORMAT_RGBA_8888 == 1.
    info->pixelFormatInfo.version = sizeof(LegacyPixelFormatInfo);
    info->pixelFormatInfo.format = 1;
    info->pixelFormatInfo.bytesPerPixel = 4;
    info->pixelFormatInfo.bitsPerPixel = 32;
    info->pixelFormatInfo.cinfo[0].h = 8;  // alpha
    info->pixelFormatInfo.cinfo[0].l = 0;
    info->pixelFormatInfo.cinfo[1].h = 8;  // red
    info->pixelFormatInfo.cinfo[1].l = 0;
    info->pixelFormatInfo.cinfo[2].h = 8;  // green
    info->pixelFormatInfo.cinfo[2].l = 0;
    info->pixelFormatInfo.cinfo[3].h = 8;  // blue
    info->pixelFormatInfo.cinfo[3].l = 0;
    info->pixelFormatInfo.components = 4;

    info->orientation = 0;
    info->fps = kFps;
    info->density = kDensity;
    info->xdpi = kXdpi;
    info->ydpi = kYdpi;

    return 0;
}
