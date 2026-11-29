#ifndef ME_WORKLOAD_H
#define ME_WORKLOAD_H
#include <stddef.h>
#include <stdint.h>
/* Pure independent jobs, disjoint input/output arrays. No PSP dependencies. */
void me_workload(uint32_t *out,const uint32_t *seeds,size_t jobs,unsigned iterations);
#endif
