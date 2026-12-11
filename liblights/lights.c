/*
 * Copyright (C) 2011 Kolja Dummann <k.dummann@gmail.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "lights.msm7x27a"

#define LOG_NDEBUG 1

#include <cutils/log.h>
#include <errno.h>
#include <fcntl.h>
#include <hardware/lights.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static const char LCD_FILE[] = "/sys/class/leds/lcd-backlight/brightness";
static const char BUTTON_FILE[] = "/sys/class/leds/button-backlight/brightness";

static int write_int(const char *path, int value)
{
    int fd = open(path, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        int error = errno;
        ALOGE("Failed to open %s: %s", path, strerror(error));
        return -error;
    }

    char buffer[20];
    int bytes = snprintf(buffer, sizeof(buffer), "%d\n", value);
    ssize_t written = write(fd, buffer, bytes);
    int result = written < 0 ? -errno : 0;
    close(fd);
    return result;
}

static int rgb_to_brightness(const struct light_state_t *state)
{
    unsigned int red = (state->color >> 16) & 0xff;
    unsigned int green = (state->color >> 8) & 0xff;
    unsigned int blue = state->color & 0xff;
    return (77 * red + 150 * green + 29 * blue) >> 8;
}

static int set_light_backlight(struct light_device_t *dev, const struct light_state_t *state)
{
    pthread_mutex_lock(&g_lock);
    int result = write_int(LCD_FILE, rgb_to_brightness(state));
    pthread_mutex_unlock(&g_lock);
    return result;
}

static int button_light;
static int notification_light;

static int update_button_lights(int *light, const struct light_state_t *state)
{
    pthread_mutex_lock(&g_lock);
    *light = (state->color & 0x00ffffff) != 0;
    int result = write_int(BUTTON_FILE, button_light || notification_light);
    pthread_mutex_unlock(&g_lock);
    return result;
}

static int set_light_buttons(struct light_device_t *dev, const struct light_state_t *state)
{
    return update_button_lights(&button_light, state);
}

static int set_light_notifications(struct light_device_t *dev, const struct light_state_t *state)
{
    return update_button_lights(&notification_light, state);
}

static int close_lights(struct hw_device_t *dev)
{
    free(dev);
    return 0;
}

static int open_lights(const struct hw_module_t *module, const char *name,
                       struct hw_device_t **device)
{
    int (*set_light)(struct light_device_t *, const struct light_state_t *);
    if (strcmp(LIGHT_ID_BACKLIGHT, name) == 0) {
        set_light = set_light_backlight;
    } else if (strcmp(LIGHT_ID_BUTTONS, name) == 0) {
        set_light = set_light_buttons;
    } else if (strcmp(LIGHT_ID_NOTIFICATIONS, name) == 0) {
        set_light = set_light_notifications;
    } else {
        return -EINVAL;
    }

    struct light_device_t *dev = calloc(1, sizeof(*dev));
    if (dev == NULL) {
        return -ENOMEM;
    }

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.module = (struct hw_module_t *)module;
    dev->common.close = close_lights;
    dev->set_light = set_light;
    *device = &dev->common;
    return 0;
}

static struct hw_module_methods_t lights_module_methods = {
    .open = open_lights,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .module_api_version = 1,
    .id = LIGHTS_HARDWARE_MODULE_ID,
    .name = "lights Module",
    .author = "Kolja Dummann <k.dummann@gmail.com>",
    .methods = &lights_module_methods,
};
