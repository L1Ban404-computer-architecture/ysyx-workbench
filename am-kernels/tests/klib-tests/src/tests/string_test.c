#include "klibtest.h"
#include <limits.h>
#include <string.h>
#define N 32

static uint32_t seed = 0x12345678; // 初始种子，禁止修改

uint32_t pseudo_rand() {
  // xorshift32 算法：快速、轻量、纯位操作
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return seed;
}

// 随机字符串生成
void generate_random_string(char *str, int length) {
  const char charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                         "abcdefghijklmnopqrstuvwxyz"
                         "0123456789";
  int charset_size = sizeof(charset) - 1;

  for (int i = 0; i < length; i++) {
    uint32_t r = pseudo_rand();
    str[i] = charset[r % charset_size];
  }
  str[length] = '\0';
}

void reset(uint8_t *data) {
  int i;
  for (i = 0; i < N; i++) {
    data[i] = i + 1;
  }
}
// 检查[l,r)区间中的值是否依次为val, val + 1, val + 2...
void check_seq(int l, int r, int val, uint8_t *data) {
  int i;
  for (i = l; i < r; i++) {
    assert(data[i] == val + i - l);
  }
}
// 检查[l,r)区间中的值是否均为val
void check_eq(int l, int r, int val, uint8_t *data) {
  int i;
  for (i = l; i < r; i++) {
    assert(data[i] == val);
  }
}
// 检查[l,r)区间中的值是否均为val
void check_eqstr(char *data1, char *data2) {
  int i;
  for (i = 0; data1[i]; i++) {
    assert(data1[i] == data2[i]);
  }
  assert(data1[i] == data2[i]);
}
// memset测试程序
void test_memset() {
  int l, r;
  uint8_t data[N];
  for (l = 0; l < N; l++) {
    for (r = l + 1; r <= N; r++) {
      reset(data);
      uint8_t val = (l + r) / 2;
      memset(data + l, val, r - l);
      check_seq(0, l, 1, data);
      check_eq(l, r, val, data);
      check_seq(r, N, r + 1, data);
    }
  }
}
// strcpy测试程序
void test_strcpy() {
  for (int i = 0; i < 10; i++) {
    int len = (pseudo_rand() % 50) + 1; // 随机长度 [1, 50]
    char src[60];
    char dest1[60];
    generate_random_string(src, len);
    strcpy(dest1, src);
    check_eqstr(dest1, src);
  }
}
// memcmp测试程序
void test_memcmp() {
  printf("==========\nmemcmp testing:\n");
  uint32_t a[100];
  uint32_t b[100];
  uint32_t c[100];
  uint32_t d[100];
  int rst[16] = {0,   -130, 20, 43, 130, 0,    150, 173,
                 -20, -150, 0,  23, -43, -173, -23, 0};
  void *data[4] = {a, b, c, d};
  int len32 = (pseudo_rand() % 80) + 1;
  int len8 = len32 * 4;
  for (int i = 0; i < len32; i++) {
    a[i] = pseudo_rand();
    b[i] = pseudo_rand();
    c[i] = pseudo_rand();
    d[i] = pseudo_rand();
  }
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < 4; j++) {
      int myrst = memcmp(data[i], data[j], len8);
      printf("%d, ", myrst);
      assert(rst[i * 4 + j] == myrst);
    }
  }
  printf("\n");
}
// strlen测试程序
void test_strlen() {
  for (int i = 0; i < 10; i++) {
    int len = (pseudo_rand() % 50); // 随机长度 [1, 50]
    char src[60];
    generate_random_string(src, len);
    assert(strlen(src) == len);
  }
}
// sprintf测试程序
void test_sprintf() {
  printf("==========\nsprintf testing:\n");
  char rst[16][200] = {
      "0 0 2 9AzpXZnXK6xRz",
      "126322567 7878787 p "
      "HnagbF6itRZ5Q9nZ5YcsdOZGN9pMeVlBXaxQEQpE68jqniQu8zz7h9LdzjpYF7jVPMnKc",
      "2147483647 7fffffff f OevLqnsLLkgTM0vUN5hJ39r",
      "-2147483648 80000000 9 "
      "1vVqdKHD2h3fuPfQj9nwcFReTF4Ccx1thnIUAvWnl3VrB6HSjs6NzGWCSuC6jjJfzwd56r",
      "-2147483647 80000001 3 rqq7HRQeTsh6NuCie1O1tJE8moGoA59LnGbZ4Pnlp6RycZ",
      "252645135 f0f0f0f A "
      "Efp7IezfM5gcbKEaJT6qqkBwBehzTJN4JKmU8Plrk9WWwhhGONAWULTPw7vaRGSAonO"
      "fH617Vw6qLk",
      "126322567 7878787 K "
      "ALgfzLwFKuPJ1RAaejjHj1EuZpaJvgZ3ZlZ9Y6oZMzqoezJRgnVK1SIWW",
      "-1 ffffffff L Oauzg89BHp8KQSrGhyOgbMlQsJNfaWuwcOgikFzqQb",
      "-1046653496 c19d55c8 j "
      "LGgMYQzv73iJlivXPC6tbEroScYgGCqMpO0iE5kr3QsvoxngVIf0kI9kVXZZL",
      "262695706 fa86b1a B MgfWM91Z2BVtHzS3IYgfsoIZ1CYWhT6fKKGM5tR4FKCS",
      "1538155935 5bae659f 5 Euk",
      "1956908081 74a40c31 v 5O6sXtyxfQpKxonjFfHDyk6",
      "1365803680 516882a0 b BK3dC00M0C4Ihdth5Pzs",
      "1722344958 66a8e5fe 8 kpnxRrE6j099aZvOe48B",
      "955516501 38f40655 k "
      "VcM7nIUR8fhXA17puLdq1j4OJEXMWCzbykILotx9rcmyD5apG66erM6UAjG3vo",
      "-1075727606 bfe1b30a 6 DJt2FsvIBwIn6mj"};
  int data_int[16] = {0,           INT_MAX / 17,  INT_MAX,      INT_MIN,
                      INT_MIN + 1, UINT_MAX / 17, INT_MAX / 17, UINT_MAX};
  char data_char[17];
  char data_str[16][100];

  for (int i = 8; i < 16; i++)
    data_int[i] = pseudo_rand();

  generate_random_string(data_char, 16);

  for (int i = 0; i < 16; i++)
    generate_random_string(data_str[i], pseudo_rand() % 100);

  for (int i = 0; i < 16; i++) {
    printf("%d %x %c %s\n", data_int[i], data_int[i], data_char[i],
           data_str[i]);
    char myrst[200];
    assert(sprintf(myrst, "%d %x %c %s", data_int[i], data_int[i], data_char[i],
                   data_str[i]) == strlen(myrst));
    printf("%s:%d\n", myrst, strcmp(myrst, rst[i]));
    assert(strcmp(myrst, rst[i]) == 0);
  }
}
// 总测试程序
void test_string() {
  test_memset();
  test_strcpy();
  test_memcmp();
  test_strlen();
  halt(0);
  test_sprintf();
  halt(0);
}