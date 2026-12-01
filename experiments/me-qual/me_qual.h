/* SPDX-License-Identifier: MIT */
#ifndef PSPPERF_ME_QUAL_H
#define PSPPERF_ME_QUAL_H
#include <stdint.h>
/* Narrow diagnostic admission, NOT firmware qualification for MIST. */
#define ME_QUAL_GO_MODEL 4
#define ME_QUAL_FW_661 UINT32_C(0x06060110)
static inline int me_qual_can_read(int model,uint32_t fw) {
    return model==ME_QUAL_GO_MODEL && fw==ME_QUAL_FW_661;
}
/* Witness values documented by mcidclan, custom-core 0668e97,
 * me-core-mapper.h. No code or mapping table copied. */
static inline unsigned me_qual_witness_class(uint32_t word) {
    switch(word) {
        case UINT32_C(0x279ccba8): return 1; /* BL */
        case UINT32_C(0x279cb300): return 2; /* SD */
        case UINT32_C(0x279c637c): return 3; /* T2 */
        case UINT32_C(0x279c1d44): return 4; /* original */
        default: return 0;
    }
}
#endif
