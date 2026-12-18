#include "lx_msc.h"
#include "tusb.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static uint8_t media[16 * 512];
static bool fail;
static int sense;
esp_err_t ff_sdmmc_card_read(sdmmc_card_t *c, void *b, size_t l, size_t n)
{ (void)c; assert(l+n<=16); assert((uintptr_t)b%128==0); if(fail)return ESP_FAIL; memcpy(b,media+l*512,n*512); return ESP_OK; }
esp_err_t ff_sdmmc_card_write(sdmmc_card_t *c,const void *b,size_t l,size_t n)
{ (void)c; assert(l+n<=16); assert((uintptr_t)b%128==0); if(fail)return ESP_FAIL; memcpy(media+l*512,b,n*512); return ESP_OK; }
void tud_msc_set_sense(uint8_t lun,uint8_t key,uint8_t asc,uint8_t ascq)
{ (void)lun; (void)asc; (void)ascq; sense=key; }
int main(void)
{
    sdmmc_card_t card = {.csd={16,512}};
    memset(media,0xa5,sizeof media);
    assert(lx_msc_prepare(&card)==ESP_OK);
    uint8_t src[4096+23], dst[sizeof src];
    for(size_t i=0;i<sizeof src;++i)src[i]=(uint8_t)(i*13);
    assert(tud_msc_write10_cb(0,1,503,src,sizeof src)==sizeof src);
    assert(tud_msc_read10_cb(0,1,503,dst,sizeof dst)==sizeof dst);
    assert(!memcmp(src,dst,sizeof src));
    assert(media[1014]==0xa5 && media[1015+sizeof src]==0xa5);
    assert(tud_msc_write10_cb(0,15,511,src,2)==-1 && sense==SCSI_SENSE_ILLEGAL_REQUEST);
    assert(tud_msc_read10_cb(0,UINT32_MAX,0,dst,1)==-1);
    uint8_t sync[16]={0x35}; assert(tud_msc_scsi_cb(0,sync,NULL,0)==0);
    assert(tud_msc_start_stop_cb(0,0,false,true));
    assert(lx_msc_ejected()&&!tud_msc_test_unit_ready_cb(0));
    assert(tud_msc_write10_cb(0,0,0,src,512)==-1);
    lx_msc_release();
    assert(lx_msc_prepare(&card)==ESP_OK);
    fail=true;
    assert(tud_msc_read10_cb(0,0,0,dst,512)==-1&&sense==SCSI_SENSE_MEDIUM_ERROR);
    fail=false; assert(!tud_msc_test_unit_ready_cb(0));
    lx_msc_release();
    puts("MSC backend: partial/multi-sector I/O, bounds, DMA alignment, cache sync, eject and I/O error passed");
}
