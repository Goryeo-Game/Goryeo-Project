// 돌풍에 밀려오는 연기 덩어리. 부피가 있는 연기 속을 빛이 지나가는 만큼 계산해 그림 한 장으로 만든다.
// gcc -O3 -march=native -ffast-math smoke_puff.c -lm -o smoke_puff && ./smoke_puff 씨앗 결과.f
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define W 768
static unsigned seed;
static inline float h3(int x,int y,int z){unsigned n=(unsigned)x*374761393u+(unsigned)y*668265263u+(unsigned)z*2147483647u*3u+seed*1274126177u;n=(n^(n>>13))*1274126177u;n^=n>>16;n*=2246822519u;n^=n>>13;return(n&0xffffff)/16777215.f;}
static float vn(float x,float y,float z){int i=floorf(x),j=floorf(y),k=floorf(z);x-=i;y-=j;z-=k;x=x*x*x*(x*(x*6-15)+10);y=y*y*y*(y*(y*6-15)+10);z=z*z*z*(z*(z*6-15)+10);
#define L(a,b,t) ((a)+((b)-(a))*(t))
return L(L(L(h3(i,j,k),h3(i+1,j,k),x),L(h3(i,j+1,k),h3(i+1,j+1,k),x),y),L(L(h3(i,j,k+1),h3(i+1,j,k+1),x),L(h3(i,j+1,k+1),h3(i+1,j+1,k+1),x),y),z);}
static float fbm(float x,float y,float z,int n){float s=0,a=.5,t=0;for(int k=0;k<n;k++){s+=a*vn(x,y,z);t+=a;a*=.52f;float u=x*1.6f+y*1.2f;y=-x*1.2f+y*1.6f+7.1f;x=u+3.7f;z=z*2.03f+5.3f;}return s/t;}
static float dens(float x,float y,float z,int n){float r=sqrtf(x*x+y*y*1.25f+z*z*1.5f);if(r>1.02f)return 0;
 float wx=fbm(x*1.7f+9,y*1.7f,z*1.7f,3)-.5f,wy=fbm(x*1.7f,y*1.7f+21,z*1.7f,3)-.5f;float px=x+wx*.95f,py=y+wy*.95f;
 float f=fbm(px*2.3f+4,py*2.9f,z*2.6f,n);float d=(f-.40f-.42f*r*r*r+.10f*(1-r))*5.2f;d=d<0?0:d>1.6f?1.6f:d;float e=(1.02f-r)/.30f;e=e<0?0:e>1?1:e;return d*e*e*(3-2*e);}
int main(int c,char**v){seed=atoi(v[1]);FILE*o=fopen(v[2],"wb");static float I[W][W][3];
 #pragma omp parallel for schedule(dynamic)
 for(int j=0;j<W;j++)for(int i=0;i<W;i++){float x=(i+.5f)/W*2-1,y=1-(j+.5f)/W*2,T=1,A=0,B=0,ds=2.f/56,q=h3(i,j,991)*ds;
  if(x*x+y*y<1.04f)for(float z=1-q;z>-1;z-=ds){float d=dens(x,y,z,6);if(d<=.003f)continue;
   float s1=0,s2=0;for(int k=1;k<=5;k++){float t=k*k*.026f;float w=(2*k-1)*.026f;s1+=w*dens(x+.62f*t,y-.62f*t,z+.48f*t,4);s2+=w*dens(x-.25f*t,y+.85f*t,z+.45f*t,4);}
   float a=1-expf(-d*ds*4.6f);A+=T*a*(expf(-s1*5.5f)*.80f+expf(-s1*1.3f)*.20f);B+=T*a*(expf(-s2*4.f)*.7f+.3f);T*=1-a;if(T<.01f)break;}
  float al=1-T;I[j][i][0]=al>1e-3?A/al:0;I[j][i][1]=al>1e-3?B/al:0;I[j][i][2]=al;}
 fwrite(I,1,sizeof I,o);return 0;}
