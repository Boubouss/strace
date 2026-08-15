#include "ft_strace.h"

static void convert_regs_32(t_strace* s, t_user_regs_struct_32* regs) {
  s->regs.is_32 = 1;
  s->regs.ncall = regs->orig_eax;
  s->regs.ret = (int32_t)regs->eax;
  s->regs.args[0] = regs->ebx;
  s->regs.args[1] = regs->ecx;
  s->regs.args[2] = regs->edx;
  s->regs.args[3] = regs->esi;
  s->regs.args[4] = regs->edi;
  s->regs.args[5] = regs->ebp;
}

static void convert_regs_64(t_strace* s, struct user_regs_struct* regs) {
  s->regs.ncall = regs->orig_rax;
  s->regs.ret = (int64_t)regs->rax;
  s->regs.args[0] = regs->rdi;
  s->regs.args[1] = regs->rsi;
  s->regs.args[2] = regs->rdx;
  s->regs.args[3] = regs->r10;
  s->regs.args[4] = regs->r8;
  s->regs.args[5] = regs->r9;
}

const t_syscall* get_syscall(unsigned long id, int is_32) {
  if (id >= NSYSCALL) return NULL;

  if (is_32) return g_syscall32[id].name != NULL ? &g_syscall32[id] : NULL;
  
  return g_syscall64[id].name != NULL ? &g_syscall64[id] : NULL;
}

void  decode_syscall(t_strace* s) {
  union u_regs u;
  struct iovec iov = { .iov_base = &u, .iov_len = sizeof(u) };
  if (ptrace(PTRACE_GETREGSET, s->pid, (void *)NT_PRSTATUS, &iov) == -1) return; 
  
  if (iov.iov_len == sizeof(t_user_regs_struct_32)) convert_regs_32(s, &u.r32);
  else convert_regs_64(s, &u.r64);

  const t_syscall* sc = get_syscall(s->regs.ncall, s->regs.is_32);

  if (s->regs.ret == -ENOSYS) {
    if (s->mode == MODE_CALLS) print_syscall_entry(s, sc);
    else stats_syscall_entry(s);
  } 
  else {
    if (s->mode == MODE_CALLS) print_syscall_exit(s, sc);
    else stats_syscall_exit(s);
  }
}
