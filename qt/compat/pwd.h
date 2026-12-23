#pragma once
struct passwd{char*pw_name,*pw_dir,*pw_shell;unsigned pw_uid,pw_gid;};
#ifdef __cplusplus
extern "C"{
#endif
static inline struct passwd*getpwuid(unsigned u){return 0;}static inline struct passwd*getpwnam(const char*n){return 0;}
#ifdef __cplusplus
}
#endif
