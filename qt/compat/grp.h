#pragma once
struct group{char*gr_name;unsigned gr_gid;};
#ifdef __cplusplus
extern "C"{
#endif
static inline struct group*getgrgid(unsigned u){return 0;}static inline struct group*getgrnam(const char*n){return 0;}
#ifdef __cplusplus
}
#endif
