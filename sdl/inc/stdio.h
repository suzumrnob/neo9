/* SDL の中だけで使う、小さな stdio (中身は neo9_sys.c) */
#ifndef N9_STDIO_H
#define N9_STDIO_H
#include <stddef.h>
#include <stdarg.h>
typedef struct N9FILE FILE;
#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
extern FILE*const n9_stderr;
#define stderr n9_stderr
#define stdout n9_stderr
#define stdin n9_stderr
#define fileno(f) 0
FILE*fopen(const char*,const char*);int fclose(FILE*);size_t fread(void*,size_t,size_t,FILE*),fwrite(const void*,size_t,size_t,FILE*);int fseek(FILE*,long,int);long ftell(FILE*);int ferror(FILE*);int fflush(FILE*);int fprintf(FILE*,const char*,...);char*fgets(char*,int,FILE*);
char*strerror(int);
#endif
