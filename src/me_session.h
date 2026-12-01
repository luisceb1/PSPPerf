/* SPDX-License-Identifier: MIT */
#ifndef PSPPERF_ME_SESSION_H
#define PSPPERF_ME_SESSION_H
#include <stdint.h>

/* A backend contract, not a hardware implementation. All callbacks must
 * return 1 for positively verified success. Zero/negative is uncertain.
 * Caller owns exclusive ME access across the entire session, including
 * readback and restore. Never reset a blocked session or free its code. */
typedef struct {
    int (*acquire)(void *ctx); /* exact image + exclusive service ownership */
    int (*idle)(void *ctx);    /* independently verified system-handler idle */
    int (*read_entry)(void *ctx,uint32_t *value);
    int (*write_entry)(void *ctx,uint32_t value);
    int (*release)(void *ctx); /* verified system ownership returned */
} me_session_ops;

enum me_session_state {
    ME_SESSION_CLOSED, ME_SESSION_INSTALLED, ME_SESSION_IN_FLIGHT,
    ME_SESSION_BLOCKED
};
typedef struct {
    enum me_session_state state;
    uint32_t original, installed;
    const me_session_ops *ops;
    void *ctx;
} me_session;

/* expected_original and installed are from a future audited firmware
 * manifest, not guessed addresses. No hardware access in this module. */
int me_session_open(me_session *s,const me_session_ops *ops,void *ctx,
                    uint32_t expected_original,uint32_t installed);
int me_session_begin(me_session *s);
int me_session_complete(me_session *s,int valid_reply);
void me_session_fail(me_session *s);
int me_session_close(me_session *s);
#endif
