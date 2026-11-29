#include "storage.h"
#include "bench.h"
int storage_read(FILE *f, unsigned char *buf, unsigned block, unsigned reads, int random, uint32_t *sum) {
    if (!f || !buf || !sum || !block || block>STORAGE_MIN_BYTES || !reads) return -1;
    unsigned slots=STORAGE_MIN_BYTES/block;
    if (!random && reads>slots) return -1;
    uint32_t state=123, checksum=0;
    if(fseek(f,0,SEEK_SET)!=0) return -1;
    for(unsigned i=0;i<reads;i++) {
        if(random) {
            state=bench_integer(state,1);
            if(fseek(f,(long)((state%slots)*block),SEEK_SET)!=0) return -1;
        }
        if(fread(buf,1,block,f)!=block) return -1;
        checksum+=buf[0]+buf[block-1];
    }
    *sum=checksum;
    return 0;
}
