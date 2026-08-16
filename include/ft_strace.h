#ifndef FT_STRACE_H
# define FT_STRACE_H

# define _GNU_SOURCE
# define NSYSCALL       451
# define NERRNO         134
# define MAXNARGS       6


# include <sys/stat.h>
# include <sys/wait.h>
# include <sys/ptrace.h>
# include <sys/user.h>
# include <sys/uio.h>
# include <unistd.h>
# include <errno.h>
# include <string.h>
# include <stdlib.h>
# include <stdint.h>
# include <signal.h>
# include <stdio.h>
# include <elf.h>
# include <fcntl.h>
# include <ctype.h>
# include <time.h>
# include <limits.h>

typedef struct s_syscall_stat {
  struct s_syscall_stat* next;
  struct s_syscall_stat* prev;
  long              duration;
  long              start;
  int               id;
  int               calls;
  int               errs;
} t_syscall_stat;

typedef struct s_stats {
  t_syscall_stat      tab[NSYSCALL];
  t_syscall_stat*     first;
  t_syscall_stat*     current;
  long                duration;
} t_stats;

typedef enum e_argtype {
  ARG_RAW = 0,
  ARG_INT = 1,
  ARG_PTR = 2,
  ARG_STR = 3,
  ARG_FLAGS = 4,
  ARG_FD = 5,
} t_argtype;

typedef enum e_ret_type {
  RET_INT = 0,
  RET_PTR,
} t_rettype;

typedef struct s_user_regs_struct_32 {
   uint32_t  ebx;
   uint32_t  ecx;
   uint32_t  edx;
   uint32_t  esi;
   uint32_t  edi;
   uint32_t  ebp;
   uint32_t  eax;
   uint32_t  xds;
   uint32_t  xes;
   uint32_t  xfs;
   uint32_t  xgs;
   uint32_t  orig_eax;
   uint32_t  eip;
   uint32_t  xcs;
   uint32_t  eflags;
   uint32_t  esp;
   uint32_t  xss;
} t_user_regs_struct_32;

union u_regs {
  struct user_regs_struct         r64;
  t_user_regs_struct_32           r32;
};

typedef struct s_regs {
  int             is_32;
  unsigned long   ncall;
  unsigned long   args[6];
  long            ret;
  
} t_regs;

typedef struct s_syscall {
  const char*       name;
  int               nargs;
  t_rettype         rettype;
  t_argtype         argtypes[6];
} t_syscall;

typedef enum e_type_mode {
  MODE_CALLS = 0,
  MODE_STATS = 1,
} type_mode;

typedef struct s_strace {
  t_stats*        stats;
  t_regs          regs;
  char**          args;
  pid_t           pid;
  type_mode       mode;
  char            exe_path[PATH_MAX];
  int             res;
  int             status;
  int             started;
  int             memfd;
} t_strace;

extern const t_syscall        g_syscall64[NSYSCALL];
extern const t_syscall        g_syscall32[NSYSCALL];
extern const char*            g_errno_names[NERRNO];

int                           search_exe(t_strace* s);
int                           init_tracee(t_strace* s);
void                          tracer_loop(t_strace* s);
void                          decode_syscall(t_strace* s);
void                          print_syscall_entry(t_strace* s, const t_syscall* sc);
void                          print_syscall_exit(t_strace* s, const t_syscall* sc);
void                          print_signal(t_strace* s);
void                          print_end(t_strace* s);
void                          print_stats(t_strace* s);
void                          stats_syscall_entry(t_strace* s);
void                          stats_syscall_exit(t_strace* s);
const t_syscall*              get_syscall(unsigned long id, int is_32);

#endif
