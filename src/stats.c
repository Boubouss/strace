#include "ft_strace.h"

void  stats_syscall_entry(t_strace* s) {
  t_syscall_stat *st = &s->stats->tab[s->regs.ncall];
  if (s->stats->first == NULL) s->stats->first = st;
  if (st->calls == 0) {
    if (s->stats->current != NULL) s->stats->current->next = st;
    st->prev = s->stats->current;
    s->stats->current = st;
    st->id = s->regs.ncall;
  }

  struct timespec tp;
  clock_gettime(CLOCK_MONOTONIC, &tp);
  st->start = tp.tv_sec * 1000000000L + tp.tv_nsec;
  st->calls++;
}

void  stats_syscall_exit(t_strace* s) {
  t_syscall_stat *st = &s->stats->tab[s->regs.ncall];
  struct timespec tp;
  clock_gettime(CLOCK_MONOTONIC, &tp);

  st->duration += (tp.tv_sec * 1000000000L + tp.tv_nsec) - st->start;
  if (s->regs.ret < 0 && s->regs.ret > -NERRNO) {
    st->errs++;
  }
}
