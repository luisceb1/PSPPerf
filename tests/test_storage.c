#include "storage.h"
#include <assert.h>
#include <string.h>
int main(void) {
    FILE *f=tmpfile(); assert(f);
    unsigned char b[4096]; memset(b,7,sizeof b);
    for(unsigned i=0;i<STORAGE_MIN_BYTES/sizeof b;i++) assert(fwrite(b,1,sizeof b,f)==sizeof b);
    assert(fflush(f)==0);
    uint32_t sum=0;
    assert(storage_read(f,b,sizeof b,32,0,&sum)==0 && sum==448);
    assert(storage_read(f,b,sizeof b,32,1,&sum)==0 && sum==448);
    assert(storage_read(f,b,0,1,0,&sum)==-1);
    assert(storage_read(f,b,sizeof b,99999,0,&sum)==-1);
    fclose(f);
    f=tmpfile(); assert(f);
    assert(storage_read(f,b,sizeof b,1,0,&sum)==-1);
    fclose(f); return 0;
}
