// level_sweep.cpp (v0.1.1): the wet level against the dry, by DRIVE, for inputs from -18 to 0 dBFS peaks, in both modes:
// what the take-back leaves. g++ -O2 -Ipack/gristle test/level_sweep.cpp -o build/level_sweep && ./build/level_sweep
#include "gristle_dsp.h"
#include "../ref/signals.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
// v0.1.3: this tool keeps v0.1.2's numbers (depth, mix, drive 0..100); the pack takes 0..1000
static inline void gz_block12(GzState* s, int* l, int* r, gz_u32 n, const GzValues* v) { GzValues f = gz_from_v012(v); gz_block(s, l, r, n, &f); }
static inline void gz_start12(GzState* s, const GzValues* v) { GzValues f = gz_from_v012(v); gz_start(s, &f); }
static double rmsd(const int* x, long a, long b){double s=0;for(long i=a;i<b;++i){double v=x[i]/2147483648.0;s+=v*v;}return sqrt(s/(b-a)+1e-30);}
int main(){
  long n=44100*4; float*sl=(float*)malloc(n*4),*sr=(float*)malloc(n*4);
  int*l=(int*)malloc(n*4),*r=(int*)malloc(n*4),*dl=(int*)malloc(n*4);
  const char*sn[5]={"synth-6","synth-18","synth-0","pluck","drums"}; float sg[5]={1,0.25f,1.99f,1,1};
  struct{const char*t;GzValues v;}P[]={
   {"VCA trem d60 b700 tri",{3600,60,700,100,2,0,53,0}},
   {"VCA static d0 b800",{2400,0,800,100,0,0,53,0}},
   {"VCF sweep d100 b620 tri",{2000,100,620,100,2,1,53,0}},
   {"VCF static d0 b770",{2400,0,770,100,0,1,53,0}},
  };
  int D[]={0,50,60,70,80,90,100};
  for(unsigned p=0;p<4;++p){
    printf("%-24s",P[p].t);for(int s=0;s<5;++s)printf("%9s",sn[s]);printf("   (wet rms - dry rms, dB)\n");
    for(int di=0;di<7;++di){int d=D[di];
      printf("   DRIVE %3d            ",d);
      for(int s=0;s<5;++s){
        if(s<3)make_synth(sl,sr,n);else if(s==3)make_pluck(sl,sr,n);else make_drums(sl,sr,n);
        for(long i=0;i<n;++i){dl[i]=l[i]=(int)lrint(fmax(-1,fmin(0.99999,sl[i]*sg[s]))*2147483647.0);r[i]=l[i];}
        GzValues v=P[p].v;v.drive=d;static GzState st;memset(&st,0,sizeof st);
        for(long i=0;i<n;i+=64)gz_block12(&st,l+i,r+i,64,&v);
        printf("%+9.1f",20*log10(rmsd(l,22050,n)/rmsd(dl,22050,n)));
      }
      printf("\n");}
  }
}
