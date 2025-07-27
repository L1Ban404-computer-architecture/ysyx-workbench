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

#include <isa.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>

enum
{
  TK_NOTYPE = 256,
  TK_EQ,
  TK_INT
  /* TODO: Add more token types */

};

static struct rule
{
  const char *regex;
  int token_type;
  int priority;
} rules[] = {

    /* TODO: Add more rules.
     * Pay attention to the precedence level of different rules.
     */

    {" +", TK_NOTYPE, 0}, // spaces
    {"\\+", '+', 4},      // plus
    {"\\-", '-', 4},
    {"\\*", '*', 3},
    {"\\/", '/', 3},
    {"\\(", '(', 1},
    {"\\)", ')', 1},
    {"[0-9]+", TK_INT, 0},
    {"==", TK_EQ}, // equal
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex()
{
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i++)
  {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0)
    {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token
{
  int type;
  int priority;
  char *substr_start;
  int substr_len;
} Token;

static Token tokens[65536] __attribute__((used)) = {};
static int nr_token __attribute__((used)) = 0;

static bool make_token(char *e)
{
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0')
  {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i++)
    {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0)
      {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;
        // Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
        //    i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type)
        {
        default:
        {
          if (nr_token == sizeof(tokens) / sizeof(tokens[0]))
          {
            printf("Too many tokens.\n");
            return false;
          }
          tokens[nr_token].type = rules[i].token_type;
          tokens[nr_token].priority = rules[i].priority;
          tokens[nr_token].substr_start = substr_start;
          tokens[nr_token].substr_len = substr_len;
          nr_token++;
        }
        }

        break;
      }
    }

    if (i == NR_REGEX)
    {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

static bool check_parentheses(int p, int q, int *err_code)
{
  int cnt = 0;
  bool result = true;
  for (int i = p; i <= q; i++)
  {
    cnt += tokens[i].type == '(';
    cnt -= tokens[i].type == ')';
    if (cnt < 0)
    {
      *err_code = i;
      printf("extra right brackets\n");
      return false;
    }
    if ((cnt == 0) & (tokens[i].type != ')'))
      result = false;
  }
  cnt = 0;
  for (int i = q; i >= p; i--)
  {
    cnt += tokens[i].type == ')';
    cnt -= tokens[i].type == '(';
    if (cnt < 0)
    {
      *err_code = i;
      printf("extra left brackets\n");
      return false;
    }
  }
  return result;
}

static uint32_t eval(int p, int q, int *err_code)
{
  int op = -1; // 主运算符
  int cnt = 0;
  int i;
  uint32_t val1, val2;
  *err_code = -1;
  if (p > q)
  {
    printf("meaningless index\n");
    *err_code = 0;
    return 0;
  };
  if (p == q)
  {
    if (tokens[p].type != TK_INT)
    {
      *err_code = p;
      printf("illegitimate token\n");
      return 0;
    }
    else
      return strtol(tokens[p].substr_start, NULL, 10);
  }
  if (check_parentheses(p, q, err_code))
  {
    return eval(p + 1, q - 1, err_code);
  }

  if (*err_code == -1)
  {
    for (i = p; i <= q; i++)
    {
      if (tokens[i].type == TK_INT)
        continue;
      cnt += tokens[i].type == '(';
      cnt -= tokens[i].type == ')';
      if ((cnt > 0) | (tokens[i].type == ')'))
        continue;
      if (op == -1)
        op = i;
      if (tokens[i].priority >= tokens[op].priority)
        op = i;
    }

    if (op == -1)
    {
      *err_code = 0;
      printf("missing main operator\n");
      return 0;
    }

    val1 = eval(p, op - 1, err_code);
    if (*err_code != -1)
      return 0;
    val2 = eval(op + 1, q, err_code);
    if (*err_code != -1)
      return 0;

    switch (tokens[op].type)
    {
    case '+':
      return val1 + val2;
    case '-':
      return val1 - val2;
    case '*':
      return val1 * val2;
    case '/':
      return val1 / val2;
    default:
      assert(0);
    }
  }
  return 0;
}

uint32_t expr(char *e, bool *success)
{
  if (!make_token(e))
  {
    *success = false;
    return 0;
  }

  int err_code;
  uint32_t result = eval(0, nr_token - 1, &err_code);
  if (err_code != -1)
  {
    printf("%s\n%*.s^\n", e, (int)(tokens[err_code].substr_start - e), "");
    *success = false;
    return 0;
  }
  *success = true;
  return result;
}