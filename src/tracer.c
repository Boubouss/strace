#include "ft_strace.h"

static int set_strace_res(t_strace* s) {
  if (WIFEXITED(s->status)) s->res = WEXITSTATUS(s->status);
  else if (WIFSIGNALED(s->status)) s->res = 128 + WTERMSIG(s->status);
  else return 0;

  return 1;
}

static int call_ptrace(enum __ptrace_request op, t_strace* s, void* data) {
  int res = ptrace(op, s->pid, NULL, data);
  if (res == -1) {
    if (errno != ESRCH) fprintf(stderr, "strace: %s\n", strerror(errno));
    else if (waitpid(s->pid, &s->status, 0) != -1) set_strace_res(s);
    return -1;
  }
  return 0;
}

void  tracer_loop(t_strace* s) {
  struct timespec tp;
  clock_gettime(CLOCK_MONOTONIC, &tp);
  s->stats->duration = tp.tv_sec * 1000000000L + tp.tv_nsec;
  while (1) {
    while (waitpid(s->pid, &s->status, 0) == -1) {
      if (errno != EINTR) {
        s->res = 1;
        return;
      }
    }

    if (set_strace_res(s)) break;

    if (WSTOPSIG(s->status) == (SIGTRAP | 0x80)) {
      s->started = 1;
      // fprintf(stderr, "sys-call-stop\n");
      decode_syscall(s);
      if (call_ptrace(PTRACE_SYSCALL, s, NULL) == -1) break;
    }
    else if (WSTOPSIG(s->status) == SIGTRAP && (s->status >> 16) != 0) {
      if (call_ptrace(PTRACE_SYSCALL, s, NULL) == -1) break;
    }
    else if ((WSTOPSIG(s->status) == SIGSTOP || WSTOPSIG(s->status) ==  SIGTSTP || WSTOPSIG(s->status) == SIGTTIN ||
          WSTOPSIG(s->status) == SIGTTOU) && (s->status >> 16) == PTRACE_EVENT_STOP) {
      if (s->started) fprintf(stderr, "--- stopped by SIGTSTP ---\n");
      if (call_ptrace(PTRACE_LISTEN, s, NULL) == -1) break;
    }
    else {
      if (s->started) print_signal(s);
      if (call_ptrace(PTRACE_SYSCALL, s, s->started ? (void*)(long)WSTOPSIG(s->status) : NULL) == -1) break;
    }
  }
  clock_gettime(CLOCK_MONOTONIC, &tp);

  s->stats->duration = (tp.tv_sec * 1000000000L + tp.tv_nsec) - s->stats->duration;
}

static int init_failed(pid_t pid, char* msg, int k) {
  fprintf(stderr, "strace: %s\n", msg);
  if (k) kill(pid, SIGKILL);
  return -1;
}

int init_tracee(t_strace* s) {
  if (waitpid(s->pid, &s->status, WUNTRACED) == -1) return init_failed(s->pid, strerror(errno), 1);

  if (WIFSTOPPED(s->status) && WSTOPSIG(s->status) == SIGSTOP) {
    if (ptrace(PTRACE_SEIZE, s->pid, NULL, PTRACE_O_TRACESYSGOOD | PTRACE_O_EXITKILL) == -1) 
      return init_failed(s->pid, strerror(errno), 1);

    
    s->memfd = -1;
    
    if (kill(s->pid, SIGCONT) == -1) return init_failed(s->pid, strerror(errno), 0);
    if (ptrace(PTRACE_SYSCALL, s->pid, NULL, NULL) == -1) return init_failed(s->pid, strerror(errno), 1);
  } else return init_failed(s->pid, "tracee did not stop", 1);

  return 0;
}
