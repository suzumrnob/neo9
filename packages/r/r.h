// R: 統計とグラフの R を C から使う。  cc prog.c rlib.c -o prog
//   double m = r_mean(x, n);   double q = r_quantile(x, n, 0.9);   r_plot(x, y, n, "題");   printf("%s\n", r_text("summary(mtcars)"));
// まちがいが起きたら、数は NaN、文字は 0。説明は r_error()
#ifndef R_H
#define R_H
#include <string.h>
#include <stdlib.h>
int r_open(void);void r_begin(const char*,int);void r_name(const char*,int);void r_str(const char*,int);void r_raw(const char*,int);void r_num(double);void r_vec(const double*,int);
int r_send(void);int r_eval(const char*,int);int r_len(void);void r_copy(char*,int);int r_count(void);void r_nums(double*,int);
static char*r_buf_;static int r_bad_;
static inline char*r_take_(void){int n=r_len();r_buf_=(char*)realloc(r_buf_,n+1);r_copy(r_buf_,n);r_buf_[n]=0;return r_buf_;}
static inline const char*r_error(void){if(!r_bad_)return"";char*s=r_take_();return*s?s:"R を始められませんでした";}
static inline int r_ok_(int k){r_bad_=k==0||k=='!';return!r_bad_;}
static inline void r_fn(const char*f){r_open();r_begin(f,strlen(f));}
static inline void r_opt(const char*name,const char*v){r_name(name,strlen(name));r_str(v,strlen(v));}
static inline double r_get(void){double d=__builtin_nan("");if(r_ok_(r_send())&&r_count())r_nums(&d,1);return d;}
static inline double r_mean(const double*x,int n){r_fn("mean");r_vec(x,n);return r_get();}
static inline double r_sd(const double*x,int n){r_fn("sd");r_vec(x,n);return r_get();}
static inline double r_cor(const double*x,const double*y,int n){r_fn("cor");r_vec(x,n);r_vec(y,n);return r_get();}
static inline int r_plot(const double*x,const double*y,int n,const char*title){r_fn("plot");r_vec(x,n);r_vec(y,n);r_opt("main",title);r_opt("xlab","x");r_opt("ylab","y");return r_ok_(r_send());}
static inline const char*r_text(const char*code){r_open();return r_ok_(r_eval(code,strlen(code)))?r_take_():0;}
// ----- R の関数を、R の名前で -----
//   r_quantile(x, n, 0.9)   r_round(v, 2)   r_pnorm(1.96, 0, 1)   int k = r_sort(x, n, 0, out);
// 名前と引数の順は R と同じで、並びのすぐあとに数を書く。省けるものはないので、R の既定の値も書く。名前の点は _ に (set.seed は r_set_seed)
// 答えが並びのものは、終わりの out に入れて、入れた数を返す (まちがいのときは 0)。out は、書いてある数だけ先に用意する
// ここにないものは、名前を文字で:  r_fn("fivenum"); r_vec(x, n); int k = r_getv(out, 5);
//   渡す  r_vec 並び  r_num 数  r_str 文字 (と長さ)  r_opt r_optn 名前つきの文字と数     受けとる  r_get 数  r_getv 並び  r_gets 文字
static inline void r_optn(const char*name,double v){r_name(name,strlen(name));r_num(v);}
static inline int r_getv(double*out,int max){if(!r_ok_(r_send()))return 0;int k=r_count();if(k>max)k=max;r_nums(out,k);return k;}
static inline const char*r_gets(void){return r_ok_(r_send())?r_take_():0;}
static inline double r_x_(const char*f,const double*x,int n){r_fn(f);r_vec(x,n);return r_get();}
static inline int r_xv_(const char*f,const double*x,int n,double*out,int max){r_fn(f);r_vec(x,n);return r_getv(out,max);}
static inline int r_xd_(const char*f,const double*x,int n,int down,double*out){r_fn(f);r_vec(x,n);r_name("decreasing",10);r_raw(down?"TRUE":"FALSE",down?4:5);return r_getv(out,n);}
static inline double r_2_(const char*f,double a,double b){r_fn(f);r_num(a);r_num(b);return r_get();}
static inline double r_3_(const char*f,double a,double b,double c){r_fn(f);r_num(a);r_num(b);r_num(c);return r_get();}
static inline int r_3v_(const char*f,double a,double b,double c,double*out,int max){r_fn(f);r_num(a);r_num(b);r_num(c);return r_getv(out,max);}
static inline const char*r_s_(const char*f,const char*s){r_fn(f);r_str(s,strlen(s));return r_gets();}
// まとめる
static inline double r_sum(const double*x,int n){return r_x_("sum",x,n);}
static inline double r_prod(const double*x,int n){return r_x_("prod",x,n);}
static inline double r_min(const double*x,int n){return r_x_("min",x,n);}
static inline double r_max(const double*x,int n){return r_x_("max",x,n);}
static inline int r_range(const double*x,int n,double*out){return r_xv_("range",x,n,out,2);}                     // out は 2
static inline double r_median(const double*x,int n){return r_x_("median",x,n);}
static inline double r_var(const double*x,int n){return r_x_("var",x,n);}
static inline double r_mad(const double*x,int n){return r_x_("mad",x,n);}
static inline double r_IQR(const double*x,int n){return r_x_("IQR",x,n);}
static inline double r_quantile(const double*x,int n,double probs){r_fn("quantile");r_vec(x,n);r_optn("probs",probs);return r_get();}
// 並べる、たどる (out は n)
static inline int r_sort(const double*x,int n,int decreasing,double*out){return r_xd_("sort",x,n,decreasing,out);}    // decreasing は 0 か 1
static inline int r_order(const double*x,int n,int decreasing,double*out){return r_xd_("order",x,n,decreasing,out);}  // 1 から数える
static inline int r_rank(const double*x,int n,double*out){return r_xv_("rank",x,n,out,n);}
static inline int r_rev(const double*x,int n,double*out){return r_xv_("rev",x,n,out,n);}
static inline int r_diff(const double*x,int n,int lag,double*out){r_fn("diff");r_vec(x,n);r_optn("lag",lag);return r_getv(out,n);}   // 答えは n - lag 個
static inline int r_cumsum(const double*x,int n,double*out){return r_xv_("cumsum",x,n,out,n);}
static inline int r_cumprod(const double*x,int n,double*out){return r_xv_("cumprod",x,n,out,n);}
// 丸める
static inline double r_round(double x,int digits){return r_2_("round",x,digits);}
static inline double r_signif(double x,int digits){return r_2_("signif",x,digits);}
// 文字。答えは、次に r_ を呼ぶまで使える
static inline const char*r_toupper(const char*s){return r_s_("toupper",s);}
static inline const char*r_tolower(const char*s){return r_s_("tolower",s);}
// 分布: d 高さ  p そこまでの割合  q 割合からの位置  r 乱数 (out は n)
static inline double r_dnorm(double x,double mean,double sd){return r_3_("dnorm",x,mean,sd);}
static inline double r_pnorm(double q,double mean,double sd){return r_3_("pnorm",q,mean,sd);}
static inline double r_qnorm(double p,double mean,double sd){return r_3_("qnorm",p,mean,sd);}
static inline int r_rnorm(int n,double mean,double sd,double*out){return r_3v_("rnorm",n,mean,sd,out,n);}
static inline int r_runif(int n,double min,double max,double*out){return r_3v_("runif",n,min,max,out,n);}
static inline double r_pt(double q,double df){return r_2_("pt",q,df);}
static inline double r_qt(double p,double df){return r_2_("qt",p,df);}
static inline double r_pchisq(double q,double df){return r_2_("pchisq",q,df);}
static inline double r_qchisq(double p,double df){return r_2_("qchisq",p,df);}
static inline double r_dbinom(int x,int size,double prob){return r_3_("dbinom",x,size,prob);}
static inline double r_pbinom(int q,int size,double prob){return r_3_("pbinom",q,size,prob);}
static inline double r_dpois(int x,double lambda){return r_2_("dpois",x,lambda);}
static inline double r_ppois(int q,double lambda){return r_2_("ppois",q,lambda);}
static inline int r_sample(const double*x,int n,double*out){return r_xv_("(function(x)x[sample.int(length(x))])",x,n,out,n);}   // 並べかえ
static inline int r_set_seed(int seed){r_fn("set.seed");r_num(seed);return r_ok_(r_send());}                          // 乱数を、いつも同じに
// 回帰と検定: p が小さいほど、たまたまとは言いにくい。まちがいのときは、どれも NaN
typedef struct{double intercept,slope,r2;}RLine;
typedef struct{double t,df,p;}RTest;
typedef struct{double statistic,p;}RCheck;
static inline void r_xy_(const char*f,const double*x,int nx,const double*y,int ny,double*v,int k){for(int i=0;i<k;i++)v[i]=__builtin_nan("");r_fn(f);r_vec(x,nx);if(y)r_vec(y,ny);r_getv(v,k);}
static inline RLine r_lm(const double*x,const double*y,int n){double v[3];r_xy_("(function(x,y){m<-lm(y~x);c(coef(m),summary(m)$r.squared)})",x,n,y,n,v,3);return(RLine){v[0],v[1],v[2]};}
static inline RTest r_t_test(const double*x,int nx,const double*y,int ny){double v[3];r_xy_("(function(x,y){r<-t.test(x,y);c(r$statistic,r$parameter,r$p.value)})",x,nx,y,ny,v,3);return(RTest){v[0],v[1],v[2]};}
static inline RCheck r_shapiro_test(const double*x,int n){double v[2];r_xy_("(function(x){r<-shapiro.test(x);c(r$statistic,r$p.value)})",x,n,0,0,v,2);return(RCheck){v[0],v[1]};}
static inline RCheck r_cor_test(const double*x,const double*y,int n){double v[2];r_xy_("(function(x,y){r<-cor.test(x,y);c(r$statistic,r$p.value)})",x,n,y,n,v,2);return(RCheck){v[0],v[1]};}
static inline RCheck r_wilcox_test(const double*x,int nx,const double*y,int ny){double v[2];r_xy_("(function(x,y){r<-wilcox.test(x,y);c(r$statistic,r$p.value)})",x,nx,y,ny,v,2);return(RCheck){v[0],v[1]};}
static inline RCheck r_chisq_test(const double*x,int n){double v[2];r_xy_("(function(x){r<-chisq.test(x);c(r$statistic,r$p.value)})",x,n,0,0,v,2);return(RCheck){v[0],v[1]};}   // 出た数が、どれも同じ割合か
// なめらかにする (out は n)。f は R の既定なら 2.0/3
static inline int r_lowess(const double*x,const double*y,int n,double f,double*out){r_fn("(function(x,y,f)lowess(x,y,f)$y)");r_vec(x,n);r_vec(y,n);r_num(f);return r_getv(out,n);}
// 度数のグラフ
static inline int r_hist(const double*x,int n,const char*title){r_fn("hist");r_vec(x,n);r_opt("main",title);r_opt("xlab","");r_opt("col","gray");return r_ok_(r_send());}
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
