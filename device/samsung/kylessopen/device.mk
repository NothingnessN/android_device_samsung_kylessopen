DEVICE_PACKAGE_OVERLAYS += device/samsung/kylessopen/overlay

$(call inherit-product, vendor/samsung/kylessopen/kylessopen-vendor.mk)
$(call inherit-product, frameworks/native/build/phone-hdpi-512-dalvik-heap.mk)

PRODUCT_PACKAGES += \
    LatinIME \
    rmt_storage \
    rild \
    gralloc.msm7x27a \
    hwcomposer.msm7x27a \
    libdisplayinfoshim \
    libgenlock \
    libmemalloc \
    libstlport \
    libcamsh \
    lights.msm7x27a \
    audio.primary.msm7x27a \
    audio.a2dp.default \
    libbt-vendor \
    btmac \
    wpa_supplicant \
    hostapd

PRODUCT_COPY_FILES += \
    device/generic/goldfish/camera/media_codecs.xml:system/etc/media_codecs.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:system/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:system/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video.xml:system/etc/media_codecs_google_video.xml \
    device/samsung/kylessopen/configs/media_profiles.xml:system/etc/media_profiles.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml \
    device/samsung/kylessopen/configs/permissions/android.hardware.usb.accessory.xml:system/etc/permissions/android.hardware.usb.accessory.xml \
    device/samsung/kylessopen/configs/permissions/android.software.app_widgets.xml:system/etc/permissions/android.software.app_widgets.xml \
    device/samsung/kylessopen/ramdisk/init.kylessopen.rc:root/init.qcom.rc \
    device/samsung/kylessopen/ramdisk/ueventd.kylessopen.rc:root/ueventd.qcom.rc \
    device/samsung/kylessopen/ramdisk/fstab.kylessopen:root/fstab.qcom \
    device/samsung/kylessopen/configs/audio/audio_policy.conf:system/etc/audio_policy.conf \
    device/samsung/kylessopen/configs/audio/AudioFilter.csv:system/etc/AudioFilter.csv \
    device/samsung/kylessopen/configs/audio/AutoVolumeControl.txt:system/etc/AutoVolumeControl.txt \
    device/samsung/kylessopen/configs/wifi/wpa_supplicant.conf:system/etc/wifi/wpa_supplicant.conf \
    device/samsung/kylessopen/configs/wifi/wpa_supplicant_overlay.conf:system/etc/wifi/wpa_supplicant_overlay.conf \
    frameworks/native/data/etc/android.hardware.camera.xml:system/etc/permissions/android.hardware.camera.xml \
    frameworks/native/data/etc/android.hardware.camera.autofocus.xml:system/etc/permissions/android.hardware.camera.autofocus.xml \
    frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:system/etc/permissions/android.hardware.camera.flash-autofocus.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:system/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:system/etc/permissions/android.hardware.bluetooth.xml \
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
    config.disable_atlas=true \
    ro.sf.lcd_density=240 \
    wifi.interface=wlan0 \
    wifi.supplicant_scan_interval=60 \
    wifi.chip.type=AR_6005
