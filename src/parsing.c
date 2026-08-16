#include "ft_strace.h"

int search_exe(t_strace* s) {
  struct stat st;
  
  if (strchr(s->args[0], '/') != NULL) {
    if (strlen(s->args[0]) > PATH_MAX) {
      errno = ENOENT;
      return -1;
    }
    strcpy(s->exe_path, s->args[0]);
    return stat(s->exe_path, &st);
  }

  char* env_path = getenv("PATH");

  if (env_path == NULL) { 
    errno = ENOENT;
    return -1;
  }

  char  buf[PATH_MAX];
  
  while (1) {
    char* end = strchr(env_path, ':');
    int len = end ? (size_t)(end - env_path) : strlen(env_path);
    if (len + strlen(s->args[0]) + 2 >= PATH_MAX) {
      if (end == NULL) {
        errno = ENOENT;
        return -1;
      } 
      env_path = end + 1;
      continue;
    }
    memset(buf, 0, sizeof(buf));
    char* seg = env_path;
    if (len == 0) {
      seg = ".";
      len = 1;
    }
    snprintf(buf, sizeof(buf), "%.*s/%s", len, seg, s->args[0]);
    if (access(buf, X_OK) == 0) return (strcpy(s->exe_path, buf), stat(s->exe_path, &st));
    if (end == NULL) break;
    env_path = end + 1;
  }
  errno = ENOENT;
  return -1;
}
