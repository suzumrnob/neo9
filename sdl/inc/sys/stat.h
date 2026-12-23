struct stat{int st_mode;long st_size;long st_mtime;};
#define S_ISREG(m) 1
#define S_ISFIFO(m) 0
#define fstat(f,s) 0
#define stat(f,s) (-1)
