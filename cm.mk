# UNBUILT / UNVERIFIED: display, touch and USB ADB bring-up product.
TARGET_SCREEN_WIDTH := 480
TARGET_SCREEN_HEIGHT := 800

$(call inherit-product, $(SRC_TARGET_DIR)/product/generic_no_telephony.mk)
$(call inherit-product, vendor/cm/config/common_mini.mk)
$(call inherit-product, device/samsung/kylessopen/device.mk)

PRODUCT_NAME := cm_kylessopen
PRODUCT_DEVICE := kylessopen
PRODUCT_BRAND := samsung
PRODUCT_MODEL := GT-S7560
PRODUCT_MANUFACTURER := samsung
