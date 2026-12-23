// 標準ライブラリーより速い並べ替え (libos9.a に入れて差し替える)。中央値で分ける quicksort、小さい所は挿入、偏ったら heapsort
#include <stddef.h>
typedef unsigned char u8;typedef unsigned int u32;typedef unsigned long long u64;typedef int(*Cmp)(const void*,const void*);
#define GEN(N,T) \
static void ins##N(T*a,size_t n,Cmp f){for(size_t i=1;i<n;i++){T t=a[i];size_t j=i;while(j&&f(&t,a+j-1)<0){a[j]=a[j-1];j--;}a[j]=t;}}\
static void heap##N(T*a,size_t n,Cmp f){for(size_t s=n/2,e=n;e>1;){T t;if(s)t=a[--s];else{t=a[--e];a[e]=a[0];}size_t p=s,c;while((c=p*2+1)<e){if(c+1<e&&f(a+c,a+c+1)<0)c++;if(f(&t,a+c)>=0)break;a[p]=a[c];p=c;}a[p]=t;}}\
static void qs##N(T*a,size_t n,Cmp f,int d){while(n>16){if(!d--){heap##N(a,n,f);return;}T*m=a+n/2,*z=a+n-1,t;if(f(m,a)<0){t=*m;*m=*a;*a=t;}if(f(z,m)<0){t=*z;*z=*m;*m=t;if(f(m,a)<0){t=*m;*m=*a;*a=t;}}T p=*m;size_t i=0,j=n-1;for(;;){do i++;while(f(a+i,&p)<0);do j--;while(f(&p,a+j)<0);if(i>=j)break;t=a[i];a[i]=a[j];a[j]=t;}j++;if(j<n-j){qs##N(a,j,f,d);a+=j;n-=j;}else{qs##N(a+j,n-j,f,d);n=j;}}ins##N(a,n,f);}
typedef struct{u32 a[3];}T12;typedef struct{u32 a[4];}T16;
GEN(1,u8) GEN(4,u32) GEN(8,u64) GEN(12,T12) GEN(16,T16)
static void sw(u8*a,u8*b,size_t z){while(z>=8){u64 t;__builtin_memcpy(&t,a,8);__builtin_memcpy(a,b,8);__builtin_memcpy(b,&t,8);a+=8;b+=8;z-=8;}while(z--){u8 t=*a;*a++=*b;*b++=t;}}
static void hg(u8*a,size_t n,size_t z,Cmp f){for(size_t s=n/2,e=n;e>1;){if(s)s--;else sw(a,a+--e*z,z);size_t p=s,c;while((c=p*2+1)<e){if(c+1<e&&f(a+c*z,a+c*z+z)<0)c++;if(f(a+p*z,a+c*z)>=0)break;sw(a+p*z,a+c*z,z);p=c;}}}
static void qg(u8*a,size_t n,size_t z,Cmp f,int d){while(n>12){if(!d--){hg(a,n,z,f);return;}u8*m=a+n/2*z,*e=a+(n-1)*z;if(f(m,a)<0)sw(m,a,z);if(f(e,m)<0){sw(e,m,z);if(f(m,a)<0)sw(m,a,z);}/* 軸は先頭に置く */sw(a,m,z);size_t i=0,j=n;for(;;){do i++;while(i<n&&f(a+i*z,a)<0);do j--;while(f(a,a+j*z)<0);if(i>=j)break;sw(a+i*z,a+j*z,z);}sw(a,a+j*z,z);if(j<n-j-1){qg(a,j,z,f,d);a+=(j+1)*z;n-=j+1;}else{qg(a+(j+1)*z,n-j-1,z,f,d);n=j;}}for(size_t i=1;i<n;i++)for(size_t j=i;j&&f(a+j*z,a+j*z-z)<0;j--)sw(a+j*z,a+j*z-z,z);}
void qsort(void*v,size_t n,size_t z,Cmp f){if(n<2||!z)return;int d=2*(64-__builtin_clzll((u64)n));size_t al=(size_t)v;
if(z==4&&!(al&3))qs4(v,n,f,d);else if(z==8&&!(al&7))qs8(v,n,f,d);else if(z==16&&!(al&3))qs16(v,n,f,d);else if(z==12&&!(al&3))qs12(v,n,f,d);else if(z==1)qs1(v,n,f,d);else qg(v,n,z,f,d);}
