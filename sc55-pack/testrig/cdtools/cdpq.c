/* SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU, https://github.com/deon81997/NUKED-SBEMU */
/* CDPQ.EXE TRACK [LOG [SECS]] - CD-Audio through the SBEMU link: PLAY AUDIO of TRACK on the first CD drive (1500h),
   then SECS (default 3) s of SBCDA1 mailbox polls (flags 40 = mixed by SBEMU, pos must advance), STOP.
   Last line "PASS cdpq" or "FAIL cdpq ...". DJGPP. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dpmi.h>
#include <go32.h>
#include <sys/movedata.h>
static FILE* lg; static __dpmi_regs r; static unsigned tb, tbseg; static int drv;
#define P(...) do{ printf(__VA_ARGS__); if(lg){ fprintf(lg, __VA_ARGS__); fflush(lg);} }while(0)
static void mx(int ax){ memset(&r,0,sizeof r); r.x.ax=ax; }
static int devreq(unsigned char* h, int len, unsigned char* d, int dl){
  dosmemput(h,len,tb); if(d&&dl) dosmemput(d,dl,tb+256);
  mx(0x1510); r.x.cx=drv; r.x.es=tbseg; r.x.bx=0; __dpmi_int(0x2f,&r);
  dosmemget(tb,len,h); if(d&&dl) dosmemget(tb+256,dl,d); return h[3]|(h[4]<<8); }
static int ioctl_in(unsigned char* cb, int n){ unsigned char h[26]; memset(h,0,26); h[0]=26; h[2]=3;
  *(unsigned short*)(h+14)=256; *(unsigned short*)(h+16)=tbseg; *(unsigned short*)(h+18)=n; return devreq(h,26,cb,n); }
static unsigned long box; /* linear address of the SBCDA1 box */
static int findbox(void){ unsigned char l[20], nm[9]; unsigned s=0,o=0,i; static unsigned char seg[0xF000];
  mx(0x1501); r.x.es=tbseg; r.x.bx=0; __dpmi_int(0x2f,&r); dosmemget(tb,20,l);
  for(i=0;i<4;i++){ o=l[i*5+1]|(l[i*5+2]<<8); s=l[i*5+3]|(l[i*5+4]<<8); dosmemget(s*16+o+10,8,nm); nm[8]=0;
    if(!strcmp((char*)nm,"UCDD0001")) break; }
  if(i==4) return 0;
  dosmemget(s*16+o,0xF000,seg);
  for(i=0;i+32<0xF000;i++) if(!memcmp(seg+i,"SBCDA1\0\0",8)&&seg[i+30]==1){ box=s*16+o+i; return 1; }
  return 0; }
static void rd(unsigned char* b){ dosmemget(box,32,b); }
int main(int argc,char**argv){ int trk=argc>1?atoi(argv[1]):2, secs=argc>3?atoi(argv[3]):3, k, mixed=0, n=0, nn; unsigned char cb[8], h[32], b[32];
  unsigned long msf, lba, p0=0, p1=0; uclock_t t0, e;
  lg=argc>2?fopen(argv[2],"a"):NULL; tb=__tb; tbseg=tb>>4;
  mx(0x1500); r.x.bx=0; __dpmi_int(0x2f,&r); if(!r.x.bx){ P("FAIL cdpq no CD drive\n"); return 1; } drv=r.x.cx;
  if(!findbox()){ P("FAIL cdpq no SBCDA1 box\n"); return 1; }
  memset(cb,0,8); cb[0]=11; cb[1]=trk; ioctl_in(cb,7);
  msf=*(unsigned long*)(cb+2); lba=((msf>>16)&255)*4500UL+((msf>>8)&255)*75UL+(msf&255)-150;
  P("drive %c: track %d at MSF %02lu:%02lu:%02lu (HSG %lu) ctrl %02X\n",'A'+drv,trk,(msf>>16)&255,(msf>>8)&255,msf&255,lba,cb[6]);
  memset(h,0,32); h[0]=22; h[2]=132; h[13]=0; *(unsigned long*)(h+14)=lba; *(unsigned long*)(h+18)=75UL*(secs+60);
  k=devreq(h,22,0,0); P("PLAY status %04X\n",k);
  t0=uclock();
  nn=secs*2+1; for(n=0;n<nn;n++){ e=t0+(uclock_t)(n*500)*UCLOCKS_PER_SEC/1000; while(uclock()<e);
    rd(b); if(n<7||n==nn-1) P("t=%d.%d s state %d flags %02X pos %lu\n",n/2,(n%2)*5,b[8],b[9],*(unsigned long*)(b+20));
    if(b[9]&0x40) mixed++; if(n==1) p0=*(unsigned long*)(b+20); p1=*(unsigned long*)(b+20); }
  memset(h,0,32); h[0]=13; h[2]=133; devreq(h,13,0,0); devreq(h,13,0,0); /* STOP twice = pause + reset */
  rd(b); P("after STOP state %d flags %02X\n",b[8],b[9]);
  if(!(k&0x100)||(k&0x8000)){ P("FAIL cdpq PLAY refused\n"); return 1; }
  if(!mixed){ P("FAIL cdpq never mixed (flag 40)\n"); return 1; }
  if(p1<=p0){ P("FAIL cdpq pos not advancing (%lu -> %lu)\n",p0,p1); return 1; }
  P("PASS cdpq (mixed %d/%d, pos %lu -> %lu)\n",mixed,nn,p0,p1); return 0; }
