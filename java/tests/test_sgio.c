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
  cdrom_drive d={0};
  d.java_adaptive=1; d.nsectors=d.java_block_ceiling=27;
  java_block_error(&d,TR_MEDIUM,EIO);
  assert(d.nsectors==27);
  java_block_error(&d,TR_EREAD,EIO);
  assert(d.nsectors==14 && d.java_block_reductions==1);
  java_block_error(&d,TR_UNDERRUN,EIO);
  assert(d.nsectors==7 && d.java_block_reductions==2);
  for(int i=0;i<255;i++)java_block_success(&d);
  assert(d.nsectors==7);
  java_block_success(&d);
  assert(d.nsectors==14 && d.java_block_increases==1);
  for(int i=0;i<256;i++)java_block_success(&d);
  assert(d.nsectors==27 && d.java_block_increases==2);
  for(int i=0;i<10;i++)java_block_error(&d,TR_EREAD,EIO);
  assert(d.nsectors==1);
  d.java_adaptive=0;
  for(int i=0;i<300;i++)java_block_success(&d);
  assert(d.nsectors==1);
  java_note_read(&d,10,100010);
  java_note_read(&d,20,300020);
  java_note_read(&d,0,900000);
  assert(d.java_timed_reads==2 && d.java_read_us==400000 && d.java_max_read_us==300000 && d.java_slow_reads==1);
  puts("SG_IO: 13 regression cases plus adaptive request-size tests passed");
}
