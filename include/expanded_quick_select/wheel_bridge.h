/* SPDX-License-Identifier: MIT */
/* Optional platform-independent bridge: caller owns the wheel, EQS owns assignments.
   Game thread only. Discover through OpenRAC's service API. */
#ifndef OPENRAC_EQS_WHEEL_BRIDGE_H
#define OPENRAC_EQS_WHEEL_BRIDGE_H
#include <stdint.h>
enum { EQS_WHEEL_BEGIN = 1, EQS_WHEEL_UPDATE = 2, EQS_WHEEL_DRAW = 3, EQS_WHEEL_END = 4 };
typedef struct eqs_wheel_page_v2 {
    uint32_t size;
    uint32_t page_index;
    uint32_t page_count;
    int32_t native_ids[8];
} eqs_wheel_page_v2;
typedef int (*eqs_wheel_page_fn)(uint32_t event, uint32_t held_unmasked, eqs_wheel_page_v2* out);

/* OpenRAC SDK 1.42 service ABI. Both tables live for the program lifetime.
   The provider owns assignments; the owner owns wheel input and rendering. */
#define EQS_WHEEL_SERVICE "expanded-quick-select/wheel-page"
#define WWP_WHEEL_SERVICE "weapon-wheel-pause/eqs-wheel-owner"
#define EQS_WHEEL_SERVICE_VERSION 1u
typedef struct eqs_wheel_service_v1 {
    uint32_t size;
    eqs_wheel_page_fn page;
} eqs_wheel_service_v1;
typedef struct eqs_wheel_owner_v1 {
    uint32_t size;
    int (*ready)(void);
} eqs_wheel_owner_v1;
#endif
