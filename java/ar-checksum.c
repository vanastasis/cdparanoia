/* SPDX-License-Identifier: GPL-2.0-or-later
 * JAVA Computers: read-only AccurateRip v1/v2 checksum for CD-DA WAVs.
 * Format/algorithm references: Hydrogenaudio AccurateRip (first/last windows);
 * libarcstk algorithm documentation. No audio is written or downloaded.
 * Offset is a verification-only shift in stereo samples, not a rip setting.
 */
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>
#include <sys/types.h>
typedef struct { FILE *fp; uint64_t pos, frames; } Wav;
static uint16_t u16(const unsigned char *p){return (uint16_t)p[0]|(uint16_t)p[1]<<8;}
static uint32_t u32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int read_exact(FILE *fp,void *p,size_t n){return fread(p,1,n,fp)==n?0:-1;}
static int wav_open(Wav *w,const char *path){
  unsigned char hdr[12],chunk[8],fmt[16]; int gotfmt=0,gotdata=0;
  off_t length; uint64_t at=12,limit,n,next;
  w->fp=fopen(path,"rb"); if(!w->fp)return -1;
  if(fseeko(w->fp,0,SEEK_END) || (length=ftello(w->fp))<12 ||
     fseeko(w->fp,0,SEEK_SET) || read_exact(w->fp,hdr,12) ||
     memcmp(hdr,"RIFF",4) || memcmp(hdr+8,"WAVE",4))return -1;
  limit=8ULL+u32(hdr+4); if(limit>(uint64_t)length || limit<12)return -1;
  while(at+8<=limit){
    if(fseeko(w->fp,(off_t)at,SEEK_SET)||read_exact(w->fp,chunk,8))return -1;
    n=u32(chunk+4); next=at+8+n+(n&1);
    if(next>limit)return -1;
    if(!memcmp(chunk,"fmt ",4)){
      if(gotfmt || n<16 || read_exact(w->fp,fmt,16) || u16(fmt)!=1 ||
         u16(fmt+2)!=2 || u32(fmt+4)!=44100 || u32(fmt+8)!=176400 ||
         u16(fmt+12)!=4 || u16(fmt+14)!=16)return -1;
      gotfmt=1;
    }else if(!memcmp(chunk,"data",4)){
      if(gotdata || !n || n%4)return -1;
      w->pos=at+8;w->frames=n/4;gotdata=1;
    }
    at=next;
  }
  return gotfmt&&gotdata&&at==limit?0:-1;
}
static int fold(Wav *w,uint64_t start,uint64_t count,uint64_t *index,uint32_t *a,uint32_t *b){
  unsigned char data[16384];
  if(!w->fp || start>w->frames || count>w->frames-start ||
     fseeko(w->fp,(off_t)(w->pos+start*4),SEEK_SET))return -1;
  while(count){
    size_t n=count>sizeof(data)/4?sizeof(data)/4:(size_t)count;
    if(read_exact(w->fp,data,n*4))return -1;
    for(size_t i=0;i<n;i++){
      uint64_t product=(uint64_t)u32(data+i*4)*(*index)++;
      *a+=(uint32_t)product;
      *b+=(uint32_t)product+(uint32_t)(product>>32);
    }
    count-=n;
  }
  return 0;
}
static int number(const char *s,long *out){
  char *end; errno=0; *out=strtol(s,&end,10); return !errno&&end!=s&&!*end?0:-1;
}
int main(int argc,char **argv){
  Wav prev={0},cur={0},next={0}; long track,total,offset; int rc=1;
  int64_t start,end,lo,hi; uint64_t index; uint32_t a=0,b=0;
  if(argc==2&&!strcmp(argv[1],"--version")){puts("java-ar-checksum 0.3");return 0;}
  /* CURRENT TRACK TOTAL OFFSET PREVIOUS_OR_DASH NEXT_OR_DASH */
  if(argc!=7||number(argv[2],&track)||number(argv[3],&total)||number(argv[4],&offset)||
     track<1||track>total||total>99||offset< -2939||offset>2940){
    fprintf(stderr,"usage: java-ar-checksum WAV TRACK TOTAL OFFSET PREV|- NEXT|-\n");return 2;
  }
  if(wav_open(&cur,argv[1]))goto done;
  /* One-based multiplier; AR includes first-track position 2940 and excludes
     the last 2940 positions of the last track. */
  lo=track==1?2939:0;
  hi=(int64_t)cur.frames-(track==total?2940:0);
  if(hi<=lo)goto done;
  index=(uint64_t)lo+1;start=lo+offset;end=hi+offset;
  if(start<0){
    if(track==1||!strcmp(argv[5],"-")||wav_open(&prev,argv[5])||
       (uint64_t)(-start)>prev.frames)goto done;
    if(fold(&prev,prev.frames+start,(uint64_t)(-start),&index,&a,&b))goto done;
    start=0;
  }
  if(start<(int64_t)cur.frames){
    int64_t middle_end=end<(int64_t)cur.frames?end:(int64_t)cur.frames;
    if(middle_end<start||fold(&cur,start,(uint64_t)(middle_end-start),&index,&a,&b))goto done;
  }else goto done;
  if(end>(int64_t)cur.frames){
    uint64_t count=(uint64_t)(end-(int64_t)cur.frames);
    if(track==total||!strcmp(argv[6],"-")||wav_open(&next,argv[6])||
       fold(&next,0,count,&index,&a,&b))goto done;
  }
  if(index!=(uint64_t)hi+1)goto done;
  printf("{\"ar1\":\"%08" PRIx32 "\",\"ar2\":\"%08" PRIx32 "\"}\n",a,b);
  rc=0;
done:
  if(prev.fp)fclose(prev.fp);
  if(cur.fp)fclose(cur.fp);
  if(next.fp)fclose(next.fp);
  if(rc)fprintf(stderr,"Invalid/truncated WAV or unavailable adjacent sample window\n");
  return rc;
}
