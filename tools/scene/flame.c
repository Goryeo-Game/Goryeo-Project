// 불길과 연기의 3차원 유체 계산. 낱장마다 앞에서 본 그림을 float RGBA로 쓴다. (색은 스스로 내는 빛, A는 연기가 가리는 정도)
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <omp.h>
typedef float R;
static int X,Y,Z,N;static R dt;
#define I(i,j,k) ((size_t)(k)*Y*X+(size_t)(j)*X+(i))
#define FOR for(int k=0;k<Z;k++)for(int j=0;j<Y;j++)for(int i=0;i<X;i++)
static inline R cl(R a,R l,R h){return a<l?l:a>h?h:a;}
static R sm(const R*f,R x,R y,R z){x=cl(x,0,X-1.001f);y=cl(y,0,Y-1.001f);z=cl(z,0,Z-1.001f);int i=x,j=y,k=z;R a=x-i,b=y-j,c=z-k;const R*p=f+I(i,j,k);size_t s=X,t=(size_t)X*Y;
 return (1-c)*((1-b)*((1-a)*p[0]+a*p[1])+b*((1-a)*p[s]+a*p[s+1]))+c*((1-b)*((1-a)*p[t]+a*p[t+1])+b*((1-a)*p[t+s]+a*p[t+s+1]));}
static void adv(R*o,const R*f,const R*u,const R*v,const R*w,R*t1,int mac){
 #pragma omp parallel for
 FOR{size_t q=I(i,j,k);R x=i-dt*u[q],y=j-dt*v[q],z=k-dt*w[q];R mx=i-.5f*dt*sm(u,.5f*(x+i),.5f*(y+j),.5f*(z+k))*2,my=j-dt*sm(v,.5f*(x+i),.5f*(y+j),.5f*(z+k)),mz=k-dt*sm(w,.5f*(x+i),.5f*(y+j),.5f*(z+k));t1[q]=sm(f,mx,my,mz);}
 if(!mac){memcpy(o,t1,N*sizeof(R));return;}
 #pragma omp parallel for
 FOR{size_t q=I(i,j,k);R x=i+dt*u[q],y=j+dt*v[q],z=k+dt*w[q];R b=sm(t1,x,y,z);R r=t1[q]+.5f*(f[q]-b);R bx=cl(i-dt*u[q],0,X-1.001f),by=cl(j-dt*v[q],0,Y-1.001f),bz=cl(k-dt*w[q],0,Z-1.001f);int a=bx,c=by,d=bz;R lo=1e9,hi=-1e9;for(int m=0;m<8;m++){R g=f[I(a+(m&1),c+((m>>1)&1),d+(m>>2))];if(g<lo)lo=g;if(g>hi)hi=g;}o[q]=cl(r,lo,hi);}
}
static R hash(int a,int b,int c,int s){unsigned h=a*374761393u+b*668265263u+c*2147483647u*3+s*1274126177u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffffff)/16777215.f;}
static R ns(R x,R y,R z,int s){int i=floorf(x),j=floorf(y),k=floorf(z);R a=x-i,b=y-j,c=z-k;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);R r=0;for(int m=0;m<8;m++)r+=((m&1)?a:1-a)*((m&2)?b:1-b)*((m&4)?c:1-c)*hash(i+(m&1),j+((m>>1)&1),k+(m>>2),s);return r;}
int main(int c,char**v_){int kind=atoi(v_[1]);X=atoi(v_[2]);Y=atoi(v_[3]);Z=atoi(v_[4]);int warm=atoi(v_[5]),nf=atoi(v_[6]);const char*dir=v_[7];N=X*Y*Z;
 R*F[13];for(int i=0;i<13;i++)F[i]=calloc(N,sizeof(R));R*u=F[0],*v=F[1],*w=F[2],*T=F[3],*D=F[4],*p=F[5],*dv=F[6],*a=F[7],*b=F[8],*e=F[9],*t=F[10],*cw=F[11],*o=F[12];
 int sub=2;R fps=24;dt=1.f/(fps*sub);R S=Z; // 속도는 칸/초
 R buoy=kind==0?5.2f*S:1.5f*S,cool=kind==0?1.55f:.35f,conf=kind==0?.30f:.16f;
 for(int fr=-warm;fr<nf;fr++){R tm0=(fr+warm)/fps;
  for(int ss=0;ss<sub;ss++){R tm=tm0+ss*dt;
   // 불씨: 여러 자리에서 세기가 달라지며 탄다
   #pragma omp parallel for
   for(int k=0;k<(int)(Z*.045f)+2;k++)for(int j=0;j<Y;j++)for(int i=0;i<X;i++){R x=(i-X*.5f)/Z,y=(j-Y*.5f)/Z;size_t q=I(i,j,k);R wx=kind==0?.21f:.13f,wy=kind==0?.085f:.13f;R r=sqrtf(x*x/(wx*wx)+y*y/(wy*wy));if(r>1.15f)continue;R n=.62f*ns(x*13+3,y*13,tm*2.3f,1)+.38f*ns(x*30,y*30+7,tm*5.f,2);R s=cl((n-.36f-.10f*k/(Z*.045f))*4.2f,0,1)*cl((1.15f-r)*4,0,1);if(s>T[q])T[q]=s;if(kind==1&&s>D[q])D[q]=s;w[q]+=s*S*.9f*dt*8;}
   #pragma omp parallel for
   for(int q=0;q<N;q++){w[q]+=dt*buoy*T[q];}
   // 소용돌이를 살린다
   #pragma omp parallel for
   for(int k=1;k<Z-1;k++)for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++){size_t q=I(i,j,k),s1=X,s2=(size_t)X*Y;a[q]=.5f*((w[q+s1]-w[q-s1])-(v[q+s2]-v[q-s2]));b[q]=.5f*((u[q+s2]-u[q-s2])-(w[q+1]-w[q-1]));e[q]=.5f*((v[q+1]-v[q-1])-(u[q+s1]-u[q-s1]));cw[q]=sqrtf(a[q]*a[q]+b[q]*b[q]+e[q]*e[q]);}
   #pragma omp parallel for
   for(int k=2;k<Z-2;k++)for(int j=2;j<Y-2;j++)for(int i=2;i<X-2;i++){size_t q=I(i,j,k),s1=X,s2=(size_t)X*Y;R gx=cw[q+1]-cw[q-1],gy=cw[q+s1]-cw[q-s1],gz=cw[q+s2]-cw[q-s2];R l=sqrtf(gx*gx+gy*gy+gz*gz)+1e-4f;gx/=l;gy/=l;gz/=l;R k_=conf*dt*24*(.25f+cl(T[q]+D[q],0,1));u[q]+=k_*(gy*e[q]-gz*b[q]);v[q]+=k_*(gz*a[q]-gx*e[q]);w[q]+=k_*(gx*b[q]-gy*a[q]);}
   // 압력
   #pragma omp parallel for
   for(int k=0;k<Z;k++)for(int j=0;j<Y;j++)for(int i=0;i<X;i++){size_t q=I(i,j,k);R ur=i<X-1?u[q+1]:u[q],ul=i?u[q-1]:u[q],vr=j<Y-1?v[q+X]:v[q],vl=j?v[q-X]:v[q],wr=k<Z-1?w[q+(size_t)X*Y]:w[q],wl=k?w[q-(size_t)X*Y]:0;dv[q]=.5f*(ur-ul+vr-vl+wr-wl)-(kind==0?1.5f:.4f)*cl(T[q]-.55f,0,1);}
   for(int it=0;it<34;it++)for(int rb=0;rb<2;rb++){
    #pragma omp parallel for
    for(int k=0;k<Z;k++)for(int j=0;j<Y;j++)for(int i=(k+j+rb)&1;i<X;i+=2){size_t q=I(i,j,k);R s=0;s+=i<X-1?p[q+1]:0;s+=i?p[q-1]:0;s+=j<Y-1?p[q+X]:0;s+=j?p[q-X]:0;s+=k<Z-1?p[q+(size_t)X*Y]:0;s+=k?p[q-(size_t)X*Y]:p[q];R g=(s-dv[q])/6;p[q]+=1.72f*(g-p[q]);}}
   #pragma omp parallel for
   for(int k=0;k<Z;k++)for(int j=0;j<Y;j++)for(int i=0;i<X;i++){size_t q=I(i,j,k);u[q]-=.5f*((i<X-1?p[q+1]:0)-(i?p[q-1]:0));v[q]-=.5f*((j<Y-1?p[q+X]:0)-(j?p[q-X]:0));w[q]-=.5f*((k<Z-1?p[q+(size_t)X*Y]:0)-(k?p[q-(size_t)X*Y]:p[q]));if(k==0&&w[q]<0)w[q]=0;R tz=(R)k/Z;R d=1-(.25f+(tz>.86f?14*(tz-.86f)/.14f:0))*dt;u[q]*=d;v[q]*=d;w[q]*=d;}
   for(int m=0;m<3;m++){R*f=m==0?u:m==1?v:w;R al=kind==0?.10f:.16f;
    #pragma omp parallel for
    for(int k=1;k<Z-1;k++)for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++){size_t q=I(i,j,k),s2=(size_t)X*Y;t[q]=f[q]+al*((f[q+1]+f[q-1]+f[q+X]+f[q-X]+f[q+s2]+f[q-s2])/6-f[q]);}
    #pragma omp parallel for
    for(int k=1;k<Z-1;k++)for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++)f[I(i,j,k)]=t[I(i,j,k)];}
   for(int m=0;m<2;m++){R*f=m==0?T:D;R al=kind==0?.05f:.12f;
    #pragma omp parallel for
    for(int k=1;k<Z-1;k++)for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++){size_t q=I(i,j,k),s2=(size_t)X*Y;t[q]=f[q]+al*((f[q+1]+f[q-1]+f[q+X]+f[q-X]+f[q+s2]+f[q-s2])/6-f[q]);}
    #pragma omp parallel for
    for(int k=1;k<Z-1;k++)for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++)f[I(i,j,k)]=t[I(i,j,k)];}
   adv(a,u,u,v,w,t,1);adv(b,v,u,v,w,t,1);adv(e,w,u,v,w,t,1);adv(o,T,u,v,w,t,1);adv(cw,D,u,v,w,t,1);
   #pragma omp parallel for
   for(int q=0;q<N;q++){u[q]=a[q];v[q]=b[q];w[q]=e[q];R x=o[q];R n=x-dt*cool*(.35f+x*x*1.5f);if(n<0)n=0;T[q]=n;R d=cw[q];if(kind==0)d+=dt*2.6f*(x>.04f&&x<.5f?x:0);d-=dt*(kind==0?.55f:.20f)*(d>.02f?.35f+.4f*d:d*10);D[q]=cl(d,0,1.5f);}
  }
  if(fr<0)continue;
  // 그림: 정면에서 본 모습
  float*im=calloc(X*Z*4,sizeof(float));
  static R*sh;if(!sh)sh=malloc(N*sizeof(R));
  #pragma omp parallel for
  for(int j=0;j<Y;j++)for(int i=0;i<X;i++){R tr=1;for(int k=0;k<Z;k++){size_t q=I(i,j,k);sh[q]=tr;tr*=expf(-D[q]*9.f/Z*3);}}
  #pragma omp parallel for
  for(int k=0;k<Z;k++)for(int i=0;i<X;i++){R tr=1,r=0,g=0,l=0;for(int j=0;j<Y;j++){size_t q=I(i,j,k);R h=T[q],d=D[q];R ds=1.f/Z;R al=expf(-d*(kind==0?7.f:34.f)*ds);
    if(kind==0){R f=cl((h-.09f)/.8f,0,1);R m=powf(f,1.35f)*70*ds*tr;r+=m*cl(.35f+f*1.5f,0,1.2f);g+=m*cl(.045f+f*f*.95f,0,.78f);l+=m*cl(f*f*f*.42f,0,.34f);}
    else{R s=sh[q];R m=tr*(1-al);r+=m*(.12f+.88f*s);}
    tr*=al;if(tr<.003f)break;}
   float*o_=im+((Z-1-k)*X+i)*4;o_[0]=r;o_[1]=g;o_[2]=l;o_[3]=1-tr;}
  char fn[256];sprintf(fn,"%s/%03d.f",dir,fr);FILE*fp=fopen(fn,"wb");fwrite(im,4,X*Z*4,fp);fclose(fp);free(im);if(fr%10==0){R mx=0;for(int q=0;q<N;q++)if(w[q]>mx)mx=w[q];printf("낱장 %d 가장 빠른 오름 %.2f\n",fr,mx/Z);fflush(stdout);}
 }}
