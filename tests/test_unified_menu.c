#include "menu_logic.h"
#include <assert.h>
int main(void) {
    assert(menu_step(MENU_BASELINE,-1)==MENU_EXIT);
    assert(menu_step(MENU_EXIT,1)==MENU_BASELINE);
    assert(menu_step(MENU_PIXELS,-1)==MENU_BASELINE);
    assert(menu_mask(MENU_BOTH)==3);
    assert(menu_mask(MENU_EXIT)==0);
    assert(menu_can_run(SUITE_BASELINE,SUITE_PIXELS));
    assert(!menu_can_run(3,SUITE_PIXELS));
    assert(!menu_can_run(SUITE_BASELINE,SUITE_BASELINE));
    assert(!menu_can_run(0,0));
    return 0;
}
