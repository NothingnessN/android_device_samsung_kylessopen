#ifndef KY_TEST_LOG_H
#define KY_TEST_LOG_H
#include <stdio.h>
#define ALOGI(...) do { fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } while (0)
#define ALOGW(...) ALOGI(__VA_ARGS__)
#define ALOGE(...) ALOGI(__VA_ARGS__)
#endif
