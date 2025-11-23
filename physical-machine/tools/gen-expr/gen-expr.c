/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static char buf[65536] = {};
static char buf_u[65536] = {};
static char code_buf[65536 + 128] = {};  // a little larger than `buf`
char *ptr = buf;
char *ptr_u = buf_u;
static char *code_format =
    "#include <stdio.h>\n"
    "#include <stdint.h>\n"
    "int main() { "
    "  unsigned result = %s; "
    "  printf(\"%%u\", result); "
    "  return -1; "
    "}";

uint32_t urand(uint32_t n) {
  if (n == 0) return 0;
  uint32_t r, limit = UINT32_MAX - UINT32_MAX % n;
  do {
    r = (uint32_t)(rand() << 16) | (uint32_t)rand();
  } while (r > limit);
  return r % n;
}

static void gen_rand_op() {
  switch (urand(4)) {
    case 0:
      *ptr = '+';
      *ptr_u = '+';
      break;
    case 1:
      *ptr = '-';
      *ptr_u = '-';
      break;
    case 2:
      *ptr = '*';
      *ptr_u = '*';
      break;
    default:
      *ptr = '/';
      *ptr_u = '/';
      break;
  }
  ptr++;
  ptr_u++;
  return;
}

static void gen_rand_expr() {
  int len;
  if (ptr_u > buf_u + 65536 / 2) {
    *ptr = '1';
    ptr++;
    *ptr_u = '1';
    ptr_u++;
    return;
  }
  switch (urand(3)) {
    case 0:
      uint32_t tmp = urand(UINT32_MAX);
      len = sprintf(ptr, "%u", tmp);
      ptr += len;
      len = sprintf(ptr_u, "(uint32_t)%u", tmp);
      ptr_u += len;
      break;
    case 1:
      *ptr = '(';
      ptr++;
      *ptr_u = '(';
      ptr_u++;
      gen_rand_expr();
      *ptr = ')';
      ptr++;
      *ptr_u = ')';
      ptr_u++;
      break;
    default:
      gen_rand_expr();
      gen_rand_op();
      gen_rand_expr();
      break;
  }
  return;
}

int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 100;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i++) {
    memset(buf, 0, sizeof(buf));
    memset(buf_u, 0, sizeof(buf_u));
    ptr = buf;
    ptr_u = buf_u;
    gen_rand_expr();

    sprintf(code_buf, code_format, buf_u);

    FILE *fp = fopen("./build/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc -Wfatal-errors -Werror ./build/.code.c -o ./build/.expr 2>/dev/null");
    if (ret != 0) continue;

    fp = popen("./build/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);

    printf("%u %s\n", result, buf);
  }
  return 0;
}
