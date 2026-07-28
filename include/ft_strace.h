#ifndef FT_STRACE_H
# define FT_STRACE_H

# include <sys/stat.h>
# include <sys/wait.h>
# include <sys/ptrace.h>
# include <unistd.h>
# include <errno.h>
# include <string.h>
# include <stdlib.h>
# include <signal.h>
# include <stdio.h>

typedef struct s_syscall {
  const char* name;
  time_t      exec_time;
  int         ncalls;
  int         nargs;
  int         argtypes[6];
} t_syscall;

typedef struct s_strace {
  t_syscall       sysc[20];
  char**          args;
  pid_t           pid;
  int             res;
  int             status;
  int             started;
} t_strace;

int               search_exe(t_strace* s);
int               init_tracee(t_strace* s);
void              tracer_loop(t_strace* s);

#endif
