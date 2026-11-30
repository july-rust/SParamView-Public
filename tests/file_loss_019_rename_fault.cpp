// Test-only Linux fault injection: no hooks in production code.
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <unistd.h>
extern "C" int rename(const char *from, const char *to) {
  const char *target = std::getenv("SPARAMVIEW_TEST_RENAME_TARGET");
  if (target && std::strcmp(target, to) == 0) {
    constexpr char message[] = "RENAME_FAULT_INJECTED\n";
    (void)::write(STDERR_FILENO, message, sizeof(message)-1);
    errno = EACCES;
    return -1;
  }
  using Fn = int (*)(const char *, const char *);
  auto fn = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "rename"));
  if (!fn) { errno = ENOSYS; return -1; }
  return fn(from, to);
}
