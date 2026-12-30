/* GPL: include the implementation to exercise static callbacks without a CD. */
#include <assert.h>
#define main cdparanoia_original_main
#include "../../main.c"
#undef main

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
  puts("CLI: skip, write, flush failure and progress tests passed");
}
