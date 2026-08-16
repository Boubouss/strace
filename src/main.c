#include "ft_strace.h"

int main(int ac, char** av, char **env) {
  if (ac < 2) {
    fprintf(stderr, "strace: must have PROG [ARGS] or -p PID\n");
    return 1;
  }

  t_strace s;
  memset((void*)&s, 0, sizeof(t_strace));

  t_stats stats;
  memset((void*)&stats, 0, sizeof(t_stats));

  s.stats = &stats;
  s.args = av + 1;

  if (av[1][0] == '-' && av[1][1] == 'c' && av[1][2] == '\0') {
    s.mode = MODE_STATS;
    s.args++;
  } 
  
  // Tester aves stat le fichier tel quel, si non construire et tester en utilisant le PATH (comme minishell), sinon renvoyer une erreur 
  if (search_exe(&s) == -1) return (fprintf(stderr, "strace: Can't stat '%s': %s\n", s.args[0], strerror(errno)), 1);
  
  s.pid = fork();

  if (s.pid == -1) return (fprintf(stderr, "strace: %s\n", strerror(errno)), 1);

  if (s.pid == 0) {
    if (raise(SIGSTOP) != 0) _exit(1);
    execve(s.exe_path, s.args, env);
    _exit(1);
  } 

  if (init_tracee(&s) == -1) return 1;
  tracer_loop(&s);
  if (s.mode == MODE_STATS) print_stats(&s);
  else print_end(&s);
  if (s.memfd != -1) close(s.memfd);

  return s.res;
}
