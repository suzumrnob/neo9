// R: 統計とグラフの R を C から使う。  cc prog.c rlib.c -o prog
//   double m = r_mean(x, n);   r_plot(x, y, n, "題");   printf("%s\n", r_text("summary(mtcars)"));
// まちがいが起きたら、数は NaN、文字は 0。説明は r_error()
#ifndef R_H
#define R_H
#include <string.h>
#include <stdlib.h>
int r_open(void);void r_begin(const char*,int);void r_name(const char*,int);void r_str(const char*,int);void r_raw(const char*,int);void r_num(double);void r_vec(const double*,int);
int r_send(void);int r_eval(const char*,int);int r_len(void);void r_copy(char*,int);int r_count(void);void r_nums(double*,int);
static char*r_buf_;static int r_bad_;
static inline char*r_take_(void){int n=r_len();r_buf_=(char*)realloc(r_buf_,n+1);r_copy(r_buf_,n);r_buf_[n]=0;return r_buf_;}
static inline const char*r_error(void){return r_bad_?r_take_():"";}
static inline int r_ok_(int k){r_bad_=k==0||k=='!';return!r_bad_;}
static inline void r_fn(const char*f){r_open();r_begin(f,strlen(f));}
static inline void r_opt(const char*name,const char*v){r_name(name,strlen(name));r_str(v,strlen(v));}
static inline double r_get(void){double d=__builtin_nan("");if(r_ok_(r_send())&&r_count())r_nums(&d,1);return d;}
static inline double r_mean(const double*x,int n){r_fn("mean");r_vec(x,n);return r_get();}
static inline double r_sd(const double*x,int n){r_fn("sd");r_vec(x,n);return r_get();}
static inline double r_cor(const double*x,const double*y,int n){r_fn("cor");r_vec(x,n);r_vec(y,n);return r_get();}
static inline int r_plot(const double*x,const double*y,int n,const char*title){r_fn("plot");r_vec(x,n);r_vec(y,n);r_opt("main",title);r_opt("xlab","x");r_opt("ylab","y");return r_ok_(r_send());}
static inline const char*r_text(const char*code){r_open();return r_ok_(r_eval(code,strlen(code)))?r_take_():0;}
// ----- 3 次元のグラフ。窓を引っぱると回る。点と面は重ねられる -----
//   r_begin3d("題"); r_points3d(x, y, z, n, -1); r_fit3d("lm"); r_surface3d(f, -3, 3, -3, 3); r_matrix3d("volcano"); r_show3d();
void r3_begin(const char*,int);void r3_labels(const char*,int,const char*,int,const char*,int);int r3_points(const double*,int,const double*,int,const double*,int,int);int r3_surface(const double*,int,const double*,int,const double*,int);int r3_matrix(const char*,int);int r3_fit(const char*,int);int r3_show(void);
static inline void r_begin3d(const char*t){r3_begin(t,strlen(t));}
static inline void r_labels3d(const char*x,const char*y,const char*z){r3_labels(x,strlen(x),y,strlen(y),z,strlen(z));}
static inline int r_points3d(const double*x,const double*y,const double*z,int n,int color){return r3_points(x,n,y,n,z,n,color)==0;}
static inline int r_surface3d(double(*f)(double,double),double x1,double x2,double y1,double y2){enum{N=49};static double x[N],y[N],z[N*N];for(int i=0;i<N;i++)x[i]=x1+(x2-x1)*i/(N-1),y[i]=y1+(y2-y1)*i/(N-1);for(int j=0;j<N;j++)for(int i=0;i<N;i++)z[i+N*j]=f(x[i],y[j]);return r3_surface(x,N,y,N,z,N*N)==0;}
static inline int r_matrix3d(const char*code){return r_ok_(r3_matrix(code,strlen(code)));}
static inline double r_fit3d(const char*how){double d=__builtin_nan("");if(r_ok_(r3_fit(how,strlen(how))))r_nums(&d,1);return d;}
static inline int r_show3d(void){return r3_show()>=0;}
#endif
