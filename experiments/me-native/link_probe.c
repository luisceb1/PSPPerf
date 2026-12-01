/* SPDX-License-Identifier: MIT */
/* Build-only linker entry. This is intentionally NOT an ME test app.
 * No backend calls, no module loading, no access to ME or kernel data.
 * Linked dependencies are present solely for CI symbol resolution.
 */
#include <pspkernel.h>

PSP_MODULE_INFO("PSPPerf ME link only", 0, 0, 1);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);

int main(void) {
    return 0;
}
