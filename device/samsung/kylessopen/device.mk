# The generic product supplies the software audio stub and default gralloc.
# Device audio, camera, Wi-Fi and modem HALs/daemons are deferred.
DEVICE_PACKAGE_OVERLAYS += device/samsung/kylessopen/overlay

$(call inherit-product, vendor/samsung/kylessopen/kylessopen-vendor.mk)
$(call inherit-product, frameworks/native/build/phone-hdpi-512-dalvik-heap.mk)

PRODUCT_PACKAGES += \
    LatinIME \
    libdisplayinfoshim \
    lights.msm7x27a

PRODUCT_COPY_FILES += \
    device/samsung/kylessopen/ramdisk/init.kylessopen.rc:root/init.kylessopen.rc \
    device/samsung/kylessopen/ramdisk/ueventd.kylessopen.rc:root/ueventd.kylessopen.rc \
    device/samsung/kylessopen/ramdisk/fstab.kylessopen:root/fstab.kylessopen \
    device/samsung/kylessopen/configs/idc/sec_touchscreen.idc:system/usr/idc/sec_touchscreen.idc \
    device/samsung/kylessopen/configs/keylayout/7k_handset.kl:system/usr/keylayout/7k_handset.kl \
    device/samsung/kylessopen/configs/keylayout/7x27a_kp.kl:system/usr/keylayout/7x27a_kp.kl \
    device/samsung/kylessopen/configs/keylayout/sec_key.kl:system/usr/keylayout/sec_key.kl \
    device/samsung/kylessopen/configs/keylayout/sec_powerkey.kl:system/usr/keylayout/sec_powerkey.kl \
    device/samsung/kylessopen/configs/keylayout/sec_touchscreen.kl:system/usr/keylayout/sec_touchscreen.kl \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml

PRODUCT_AAPT_CONFIG := normal hdpi
PRODUCT_AAPT_PREF_CONFIG := hdpi
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += ro.adb.secure=1
PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.low_ram=true \
    ro.radio.noril=1 \
    ro.sf.lcd_density=240
