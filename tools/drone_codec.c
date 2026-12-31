/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Nola Drift */
/* How a drone is packed (assets/drones). A drone hardly changes, so each next sample can be told from the 24 before it
 * (24 numbers a drone, / 4096); only what that misses is kept, 2 to 4 bits a sample, its step size following it. The loop
 * is the whole recording. enc packs, encb looks ahead W ways; firmware/src/eng_drone.c unpacks with the same whole numbers. */
#include <stdint.h>
#include <string.h>
static const int16_t ST[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t I4[8]={-1,-1,-1,-1,2,4,6,8},I3[4]={-1,-1,1,3},I2[2]={-1,2};
static int cl(int v,int a,int b){return v<a?a:v>b?b:v;}
typedef struct{int32_t h[24];int idx;}st_t;
static int pred(const st_t*s,const int16_t*a,int P,int q){int64_t v=0;for(int k=0;k<P;k++)v+=(int64_t)a[k]*s->h[k];return (int)cl((int)((v+(1<<(q-1)))>>q),-32768,32767);}
static int mag(int idx,int m,int b){return (ST[idx]*(2*m+1))>>(b==2?2:b);}   /* 3 bits: step/8 * (1,3,5,7) */
static void adv(st_t*s,int p,int c,int b,int P){int m=c&((1<<(b-1))-1),d=mag(s->idx,m,b),v=cl(p+(c>>(b-1)?-d:d),-32768,32767);
 memmove(s->h+1,s->h,sizeof(int32_t)*(P-1));s->h[0]=v;s->idx=cl(s->idx+(b==4?I4[m]:b==3?I3[m]:I2[m]),0,88);}
/* x: target, n; h0: the state at the start; out codes and what comes out. noise feedback g (Q15): the error of before pushed into the next */
void enc(const int32_t*x,int n,const int16_t*a,int P,int q,int b,int32_t*h0,int*i0,uint8_t*c,int32_t*y,int nf){
 st_t s;memcpy(s.h,h0,4*P);s.idx=*i0;int e=0;
 for(int i=0;i<n;i++){int p=pred(&s,a,P,q),t=x[i]-((int64_t)e*nf>>15),r=t-p,best=0,bd=1<<30;for(int m=0;m<1<<(b-1);m++){int d=mag(s.idx,m,b),er=(r<0?-r:r)-d;er=er<0?-er:er;if(er<bd)bd=er,best=m;}
  c[i]=best|(r<0?1<<(b-1):0);adv(&s,p,c[i],b,P);y[i]=s.h[0];e=y[i]-x[i];}
 memcpy(h0,s.h,4*P);*i0=s.idx;}
#include <stdlib.h>
typedef struct{st_t s;double e;int from;uint8_t c;}bm;
/* the same, looking ahead: W ways kept at once */
void encb(const int32_t*x,int n,const int16_t*a,int P,int q,int b,int32_t*h0,int*i0,uint8_t*c,int32_t*y,int W){
 bm*A=calloc(W,sizeof*A),*B=calloc(W*8+8,sizeof*B);uint16_t*bk=malloc(sizeof(uint16_t)*n*W);uint8_t*cd=malloc(n*W);int32_t*yy=malloc(4*n*W);int na=1;
 memcpy(A[0].s.h,h0,4*P);A[0].s.idx=*i0;A[0].e=0;
 typedef struct{double e;int w;uint8_t c;}cn;cn*K=malloc(sizeof(cn)*W*16);bm*N=calloc(W,sizeof*N);
 for(int i=0;i<n;i++){int nk=0;for(int w=0;w<na;w++){int p=pred(&A[w].s,a,P,q),r=x[i]-p;for(int m=0;m<1<<(b-1);m++)for(int g=0;g<2;g++){int d=mag(A[w].s.idx,m,b);if(m>0&&g!=(r<0))continue;int v=cl(p+(g?-d:d),-32768,32767);double er=v-x[i];K[nk++]=(cn){A[w].e+er*er,w,(uint8_t)(m|(g?1<<(b-1):0))};}}
  int nn=0;for(;nn<W&&nn<nk;nn++){int j=nn;for(int k=nn+1;k<nk;k++)if(K[k].e<K[j].e)j=k;cn t=K[nn];K[nn]=K[j];K[j]=t;N[nn].s=A[K[nn].w].s;adv(&N[nn].s,pred(&N[nn].s,a,P,q),K[nn].c,b,P);N[nn].e=K[nn].e;bk[i*W+nn]=K[nn].w;cd[i*W+nn]=K[nn].c;yy[i*W+nn]=N[nn].s.h[0];}
  bm*t=A;A=N;N=t;na=nn;}
 int w=0;memcpy(h0,A[0].s.h,4*P);*i0=A[0].s.idx;for(int i=n-1;i>=0;i--){c[i]=cd[i*W+w];y[i]=yy[i*W+w];w=bk[i*W+w];}
 free(A);free(B);free(N);free(bk);free(cd);free(yy);free(K);}
