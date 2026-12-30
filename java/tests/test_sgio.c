/* GPL/LGPL source regression test, exercises Linux SG_IO result handling. */
#include <assert.h>
#include "../../interface/scsi_interface.c"

int main(void){
  struct sg_io_hdr hdr={0};
  unsigned char sense[SG_MAX_SENSE]={0};
  hdr.sbp=sense;
  assert(java_sgio_result(&hdr,0,0,1)==TR_OK);
  errno=ENODEV;
  assert(java_sgio_result(&hdr,-1,0,1)==TR_EREAD && errno==ENODEV);
  hdr.host_status=1;
  assert(java_sgio_result(&hdr,0,0,1)==TR_EREAD && errno==ENODEV);
  hdr.host_status=4;
  assert(java_sgio_result(&hdr,0,0,1)==TR_EREAD && errno==ENODEV);
  hdr.host_status=3;
  assert(java_sgio_result(&hdr,0,0,1)==TR_EREAD && errno==ETIMEDOUT);
  hdr.host_status=0; hdr.driver_status=4;
  assert(java_sgio_result(&hdr,0,0,1)==TR_EREAD && errno==EIO);
  hdr.driver_status=0; hdr.resid=2352;
  assert(java_sgio_result(&hdr,0,0,1)==TR_UNDERRUN && errno==EIO);
  assert(java_sgio_result(&hdr,0,0,0)==TR_OK); /* variable-length inquiry */
  hdr.resid=-4;
  assert(java_sgio_result(&hdr,0,0,1)==TR_OVERRUN && errno==EIO);
  hdr.resid=0; hdr.status=2; hdr.sb_len_wr=0;
  assert(java_sgio_result(&hdr,0,0,1)==TR_UNKNOWN);
  hdr.sb_len_wr=14; sense[0]=0x70; sense[2]=1; hdr.driver_status=8;
  assert(java_sgio_result(&hdr,0,0,1)==TR_OK);
  sense[2]=3;
  assert(java_sgio_result(&hdr,0,0,1)==TR_MEDIUM);
  sense[2]=2;
  assert(java_sgio_result(&hdr,0,0,1)==TR_NOTREADY && errno==ENOMEDIUM);
  puts("SG_IO: all 13 regression cases passed");
}
