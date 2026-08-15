#include "ft_strace.h"

static void print_escap(char c) {
  if (c == 9) fprintf(stderr, "\\t");
  else if (c == 10) fprintf(stderr, "\\n");
  else if (c == 13) fprintf(stderr, "\\r");
  else if (c == 34) fprintf(stderr, "\\\"");
  else if (c == 92) fprintf(stderr, "\\\\");
}

static void print_str_from_tracee(t_strace* s, unsigned long str_ptr) {
  char buf[32 + 1];
  memset(buf, 0, 33);
  
  if (s->memfd == -1) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/mem", s->pid);
    s->memfd = open(path, O_RDONLY);
  }

  ssize_t n = s->memfd != -1 ? pread(s->memfd, buf, sizeof(buf) - 1, (off_t)str_ptr) : -1;
  if (n <= 0) {
      fprintf(stderr, "0x%lx", str_ptr);
      return;
  }
  fprintf(stderr, "\"");
  for (int i = 0; i < n; i++) {
    
    if (buf[i] == '\0') break;

    if (buf[i] == 9 || buf[i] == 10 || buf[i] == 13 || buf[i] == 34 || buf[i] == 92)
      print_escap(buf[i]);
    else if (isprint(buf[i])) fprintf(stderr, "%c", (unsigned char)buf[i]);
    else fprintf(stderr, "\\%03o", (unsigned char)buf[i]);
    
  }
  fprintf(stderr, "\"");

  if (strlen(buf) == 32) fprintf(stderr, "...");
}

static void print_arg(t_strace* s, unsigned long val, int type) {
  switch (type) {
    case ARG_INT:
      fprintf(stderr, "%ld", (long)val);
      break;
    case ARG_STR:
      print_str_from_tracee(s, val);
      break;
    default:
      fprintf(stderr, "0x%lx", val);
  }
}

void  print_syscall_entry(t_strace* s, const t_syscall* sc) {

  int na;

  if (sc == NULL) {
    fprintf(stderr, "syscall_0x%lx(", s->regs.ncall);
    na = MAXNARGS;
  } else {
    fprintf(stderr, "%s(", sc->name);
    na = sc->nargs;
  } 

  for (int i = 0; i < na; i++) {
    print_arg(s, s->regs.args[i], sc != NULL ? sc->argtypes[i] : 0);
    if (i != na - 1) fprintf(stderr, ", ");
  }
  
  fprintf(stderr, ")");

  if((s->regs.is_32 && s->regs.ncall == 252) || (!s->regs.is_32 && s->regs.ncall == 231)) fprintf(stderr, " = ?\n");
 
}

void print_syscall_exit(t_strace* s, const t_syscall* sc) {
  if (s->regs.ret < 0 && s->regs.ret > -NERRNO) {
    fprintf(stderr, " = -1 %s (%s)\n", g_errno_names[-1 * s->regs.ret] != NULL ? g_errno_names[-1 * s->regs.ret] : "INVALID_ERRNO", strerror(-1 * s->regs.ret));
    
    if (((s->regs.is_32 && s->regs.ncall == 11) || (!s->regs.is_32 && s->regs.ncall == 59))) {
      fprintf(stderr, "strace: exec: %s\n", strerror(-1 * s->regs.ret));
    }
    return;
  } 
  
  if(s->regs.ret == 0 && ((s->regs.is_32 && s->regs.ncall == 11) || (!s->regs.is_32 && s->regs.ncall == 59)) && s->memfd != -1) {
    close(s->memfd);
    s->memfd = -1;
  }

  if (sc != NULL && sc->rettype == RET_PTR) {
    fprintf(stderr, " = 0x%lx\n", s->regs.is_32 ? (s->regs.ret & 0xffffffff) : s->regs.ret);
    return;
  }

  fprintf(stderr, " = %ld\n", s->regs.ret);
}

static const char *si_code_generic(int code) {
  switch (code) {
    case SI_USER:    return "SI_USER";
    case SI_KERNEL:  return "SI_KERNEL";
    case SI_QUEUE:   return "SI_QUEUE";
    case SI_TIMER:   return "SI_TIMER";
    case SI_MESGQ:   return "SI_MESGQ";
    case SI_ASYNCIO: return "SI_ASYNCIO";
    case SI_SIGIO:   return "SI_SIGIO";
    case SI_TKILL:   return "SI_TKILL";
    default:         return NULL;
  }
}

void  print_signal(t_strace* s) {
  siginfo_t si;
  ptrace(PTRACE_GETSIGINFO, s->pid, NULL, &si);
  
  if (s->regs.ret == -ENOSYS) fprintf(stderr, "\n");
  
  const char *abbr = sigabbrev_np(si.si_signo);
  fprintf(stderr, "--- SIG%s {si_signo=SIG%s, ", abbr ? abbr : "???", abbr ? abbr : "???");
  
  const char *code = si_code_generic(si.si_code);
  if (code != NULL) fprintf(stderr, "si_code=%s, ", code);
  else fprintf(stderr, "si_code=%d, ", si.si_code);

  fprintf(stderr, "si_pid=%d, si_uid=%u} ---\n", si.si_pid, si.si_uid);

}

void print_end(t_strace* s) {
  if (WIFSIGNALED(s->status)) {
    const char* abbr = sigabbrev_np(WTERMSIG(s->status)); 
    fprintf(stderr, "+++ killed by SIG%s +++\n", abbr != NULL ? abbr : "???");
  } else if (WIFEXITED(s->status)) fprintf(stderr, "+++ exited with %d +++\n", WEXITSTATUS(s->status));
}

static void prepare_stat_tab(t_syscall_stat** stat_tab, t_syscall_stat* st) {
  for (int i = 0; i < NSYSCALL; i++) {
    stat_tab[i] = st;
    st = st->next;
    if (st == NULL) break;
  }
  int swp = 0;
  for (int i = 0; i < NSYSCALL; i++) {
    swp = 0;
    for (int j = 0; j < NSYSCALL - 1; j++) {
      if (stat_tab[j] != NULL && stat_tab[j + 1] != NULL && stat_tab[j]->duration < stat_tab[j + 1]->duration)
      {
        t_syscall_stat* tmp = stat_tab[j];
        stat_tab[j] = stat_tab[j + 1];
        stat_tab[j + 1] = tmp;
        swp = 1;
      }
    }
    if (swp == 0) break;
  }

}

void  print_stats(t_strace* s) {

  t_syscall_stat* stat_tab[NSYSCALL];
  memset(stat_tab, 0, NSYSCALL * sizeof(t_syscall_stat*));
  t_syscall_stat* st = s->stats->first;
  if (st == NULL) return;
  
  prepare_stat_tab(stat_tab, st);

  const t_syscall* sc;

  fprintf(stderr, "%% time     seconds  usecs/call     calls    errors syscall\n");
  fprintf(stderr, "------ ----------- ----------- --------- --------- ----------------\n");
  for (int i = 0; i < NSYSCALL; i++) {
    st = stat_tab[i];
    if (st == NULL) break;
    sc = get_syscall(st->id, s->regs.is_32);
    float pct = s->stats->duration != 0 ? 100.0 * st->duration / s->stats->duration : 0;
    float secs = st->duration / 1000000000.0;
    long usecs = st->duration / st->calls / 1000;

    fprintf(stderr, "%6.2f %11.6f %11ld %9d %9d %s\n", pct, secs, usecs, st->calls, st->errs, sc != NULL ? sc->name : "???");

  }
  fprintf(stderr, "------ ----------- ----------- --------- --------- ----------------\n");
} 
