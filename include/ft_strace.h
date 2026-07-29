#ifndef FT_STRACE_H
# define FT_STRACE_H

# define NSYSCALL 451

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
  const char* name;
  int         nargs;
  int         argtypes[6];
} t_syscall;

typedef struct s_strace {
  t_regs          regs;
  char**          args;
  pid_t           pid;
  int             res;
  int             status;
  int             started;
} t_strace;

extern const t_syscall        g_syscall64[NSYSCALL];
extern const t_syscall        g_syscall32[NSYSCALL];

int                           search_exe(t_strace* s);
int                           init_tracee(t_strace* s);
void                          tracer_loop(t_strace* s);
void                          decode_syscall(t_strace* s);

#endif
