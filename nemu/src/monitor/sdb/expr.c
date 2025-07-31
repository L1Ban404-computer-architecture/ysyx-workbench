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
#include <stdio.h>
#include <ctype.h>
#include <isa.h>
#include <memory/paddr.h>
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>

enum
{
  TK_EQ = 256,
  TK_NEQ,
  TK_INT,
  TK_0X,
  TK_PR,
  TK_REG,
  TK_AND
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

    {"\\+", '+', 4}, // plus
    {"\\-", '-', 4},
    {"\\*", '*', 3},
    {"\\/", '/', 3},
    {"\\(", '(', 1},
    {"\\)", ')', 1},
    {"==", TK_EQ, 7},
    {"!=", TK_NEQ, 7},
    {"0[xX][0-9a-fA-F]+", TK_0X, 0},
    {"[0-9]+", TK_INT, 0},
    {"\\$\\$0|\\$[a-zA-Z0-9]+", TK_REG, 0},
    {"&&", TK_AND, 11},
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

void remove_spaces(char *str)
{
  char *src = str, *dst = str;
  while (*src)
  {
    if (!isspace((unsigned char)*src))
      *dst++ = *src;
    src++;
  }
  *dst = '\0';
}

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
  struct rule now_rule;
  nr_token = 0;
  remove_spaces(e);
  while (e[position] != '\0')
  {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i++)
    {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0)
      {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;
        position += substr_len;
        if (nr_token == sizeof(tokens) / sizeof(tokens[0]))
        {
          printf("Too many tokens.\n");
          return false;
        }
        switch (rules[i].token_type)
        {
        case '*':
          if (nr_token == 0 || tokens[nr_token - 1].priority > 2)
          {
            now_rule.token_type = TK_PR;
            now_rule.priority = 2;
            break;
          }
        default:
          now_rule = rules[i];
        }
        tokens[nr_token].type = now_rule.token_type;
        tokens[nr_token].priority = now_rule.priority;
        tokens[nr_token].substr_start = substr_start;
        tokens[nr_token].substr_len = substr_len;
        nr_token++;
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
  int op = -1; // 主运算符位置
  int cnt = 0;
  int i;
  uint32_t val1, val2;
  *err_code = -1; // 错误token位置
  if (p > q)
  {
    printf("meaningless index\n");
    *err_code = 0;
    return 0;
  };
  // 处理纯数字表达式
  if (p == q)
  {
    if (tokens[p].type == TK_INT || tokens[p].type == TK_0X)
      return strtol(tokens[p].substr_start, NULL, 0);
    if (tokens[p].type == TK_REG)
    {
      char str_reg[4];
      bool success;
      uint32_t rst_reg;
      memcpy(str_reg, tokens[p].substr_start + 1, tokens[p].substr_len - 1);
      rst_reg = isa_reg_str2val(str_reg, &success);
      if (success)
        return rst_reg;
    }
    *err_code = p;
    printf("illegitimate token, the type is %d\n", tokens[p].type);
    return 0;
  }
  // 检验括号格式，处理括号包裹的表达式
  if (check_parentheses(p, q, err_code))
  {
    return eval(p + 1, q - 1, err_code);
  }
  if (*err_code != -1)
    return 0;
  // 处理无外圈括号的非数字表达式
  // 寻找优先级最低的主运算符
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
  // 处理单目运算符
  if (op == p) // 运算符在第一位的单目运算符
  {
    val1 = eval(p + 1, q, err_code);
    if (*err_code != -1)
      return 0;
    if (tokens[op].type == TK_PR) // 指针运算符
    {
      if (val1 < PMEM_LEFT || val1 > PMEM_RIGHT)
      {
        printf("pointer overflows: %#010x\n", val1);
        *err_code = p;
        return 0;
      }
      uint8_t *haddr = guest_to_host(val1);
      assert(haddr != NULL);
      uint32_t val;
      memcpy(&val, haddr, 4);
      return val;
    }
    printf("Unidentified monocular operator %d\n", tokens[op].type);
    *err_code = p;
    return 0;
  }
  // 处理双目运算符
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
  case TK_EQ:
    return val1 == val2;
  case TK_NEQ:
    return val1 != val2;
  case TK_AND:
    return val1 && val2;
  default:
    assert(0);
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