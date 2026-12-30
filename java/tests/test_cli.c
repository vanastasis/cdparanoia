/* GPL: include the implementation to exercise static callbacks without a CD. */
#include <assert.h>
#define main cdparanoia_original_main
#include "../../main.c"
#undef main
static int simulated_speed_fail;
int cdda_speed_set(cdrom_drive *d,int speed){(void)d;(void)speed;return simulated_speed_fail;}

int main(void){
  int fd, pipefd[2];
  char data[]="hello";
  char readback[sizeof data]={0};
  quiet=1;
  skipped_flag=0;
  callback(0,PARANOIA_CB_SKIP);
  assert(skipped_flag==1); /* no terminal, quiet mode */
  assert(pipe(pipefd)==0);
  assert(buffering_write(pipefd[1],data,sizeof data)==0);
  assert(buffering_close(pipefd[1])==0);
  assert(read(pipefd[0],readback,sizeof readback)==sizeof data);
  assert(memcmp(data,readback,sizeof data)==0);
  close(pipefd[0]);
  fd=open("/dev/full",O_WRONLY);
  assert(fd>=0);
  assert(buffering_write(fd,data,sizeof data)==0);
  assert(buffering_close(fd)==-1 && errno==ENOSPC);
  java_progress=1;
  java_emit_progress("track_start",1,0,100,0,200,1);
  java_emit_progress("progress",1,1,100,1,200,0);
  java_emit_progress("track_done",1,100,100,100,200,1);
  cdrom_drive drive={0};
  java_adaptive=java_diagnostics=1;java_initial_speed=java_current_speed=48;
  drive.nsectors=drive.java_block_ceiling=27;
  drive.java_transport_errors=1;java_maybe_slow(&drive,0);
  assert(java_current_speed==48);
  drive.java_transport_errors=2;java_maybe_slow(&drive,1);
  assert(java_current_speed==16 && java_speed_changes==1);
  drive.java_transport_errors=4;java_maybe_slow(&drive,100);
  assert(java_current_speed==16);
  java_maybe_slow(&drive,226);
  assert(java_current_speed==8 && java_speed_changes==2);
  simulated_speed_fail=1;
  drive.java_transport_errors=6;java_maybe_slow(&drive,451);
  assert(java_current_speed==8 && java_speed_disabled==1);
  java_emit_diagnostics("reader_done",&drive,-1);
  puts("CLI: skip, write, flush failure and progress tests passed");
}
