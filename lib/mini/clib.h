// neo9 の命令用の小さな標準ライブラリーの見出し (利用者のプログラムには、普通の標準ライブラリーを使う)
#ifndef CLIB_H
#define CLIB_H
typedef unsigned long size_t; typedef __builtin_va_list va_list;
#define NULL ((void*)0)
#define va_start __builtin_va_start
#define va_arg __builtin_va_arg
#define va_end __builtin_va_end
typedef struct FILE FILE;
extern FILE*stdin,*stdout,*stderr;
#define EOF (-1)
int printf(const char*,...),fprintf(FILE*,const char*,...),sprintf(char*,const char*,...),snprintf(char*,size_t,const char*,...),vsnprintf(char*,size_t,const char*,va_list),vfprintf(FILE*,const char*,va_list);
FILE*fopen(const char*,const char*),*fdopen(int,const char*);int fclose(FILE*),fflush(FILE*),fgetc(FILE*),fputc(int,FILE*),ungetc(int,FILE*),fputs(const char*,FILE*),puts(const char*),getchar(void),putchar(int),fileno(FILE*),feof(FILE*);char*fgets(char*,int,FILE*);size_t fread(void*,size_t,size_t,FILE*),fwrite(const void*,size_t,size_t,FILE*);
void*malloc(size_t),*calloc(size_t,size_t),*realloc(void*,size_t);void free(void*);_Noreturn void exit(int);int atoi(const char*);long strtol(const char*,char**,int);double strtod(const char*,char**),atof(const char*);void qsort(void*,size_t,size_t,int(*)(const void*,const void*));int abs(int),rand(void);void srand(unsigned);
void*memcpy(void*,const void*,size_t),*memmove(void*,const void*,size_t),*memset(void*,int,size_t);int memcmp(const void*,const void*,size_t);size_t strlen(const char*);char*strcpy(char*,const char*),*strncpy(char*,const char*,size_t),*strcat(char*,const char*),*strchr(const char*,int),*strrchr(const char*,int),*strstr(const char*,const char*),*strdup(const char*);int strcmp(const char*,const char*),strncmp(const char*,const char*,size_t),strcasecmp(const char*,const char*);int isspace(int),isdigit(int),isalpha(int),isalnum(int),toupper(int),tolower(int),isprint(int);
#define MATH(n) __attribute__((import_module("math"),import_name(n)))
MATH("sin") double sin(double);MATH("cos") double cos(double);MATH("tan") double tan(double);MATH("asin") double asin(double);MATH("acos") double acos(double);MATH("atan") double atan(double);MATH("atan2") double atan2(double,double);MATH("exp") double exp(double);MATH("log") double log(double);MATH("log10") double log10(double);MATH("pow") double pow(double,double);double sqrt(double),floor(double),ceil(double),fabs(double),fmod(double,double);
int main(int,char**);
#endif
