#ifndef PSPPERF_MENU_LOGIC_H
#define PSPPERF_MENU_LOGIC_H
enum { MENU_BASELINE, MENU_PIXELS, MENU_BOTH, MENU_EXIT, MENU_COUNT };
enum { SUITE_BASELINE=1, SUITE_PIXELS=2 };
static inline unsigned menu_step(unsigned selected,int delta) {
    if (selected>=MENU_COUNT) selected=0;
    return (selected+MENU_COUNT+(delta<0?MENU_COUNT-1:1))%MENU_COUNT;
}
static inline unsigned menu_mask(unsigned selected) {
    if(selected==MENU_BASELINE) return SUITE_BASELINE;
    if(selected==MENU_PIXELS) return SUITE_PIXELS;
    if(selected==MENU_BOTH) return SUITE_BASELINE|SUITE_PIXELS;
    return 0;
}
static inline int menu_can_run(unsigned requested,unsigned unavailable) {
    return requested && !(requested&unavailable);
}
#endif
