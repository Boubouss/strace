#include "ft_strace.h"

int search_exe(t_strace* s) {
  // Ajouter la logique de la recherche d'exec dans PATH
  struct stat st;
  return stat(s->args[0], &st);
}
