/* SPDX-License-Identifier: MIT */
#include "me_qual.h"
#include <assert.h>
int main(void){
    for(int model=-1;model<12;++model){
        assert(me_qual_can_read(model,ME_QUAL_FW_661)==(model==4));
        assert(!me_qual_can_read(model,0x06060010u));
        assert(!me_qual_can_read(model,0));
    }
    assert(me_qual_witness_class(0x279ccba8u)==1);
    assert(me_qual_witness_class(0x279cb300u)==2);
    assert(me_qual_witness_class(0x279c637cu)==3);
    assert(me_qual_witness_class(0x279c1d44u)==4);
    assert(!me_qual_witness_class(0));
    assert(!me_qual_witness_class(0x279c637du));
    return 0;
}
