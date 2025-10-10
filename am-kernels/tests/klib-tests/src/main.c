#include <klibtest.h>

void (*entry)() = NULL; // mp entry

static const char *tests[256] = {
    ['s'] = "string_test",
};

int main(const char *args) {
  // printf("ARGS:%s\n", args);
  switch (args[0]) {
    CASE('s', test_string);
  case 'h':
  default:
    printf("Usage: make run mainargs=*\n");
    for (int ch = 0; ch < 256; ch++) {
      if (tests[ch]) {
        printf("  %c: %s\n", ch, tests[ch]);
      }
    }
  }
  return 0;
}
