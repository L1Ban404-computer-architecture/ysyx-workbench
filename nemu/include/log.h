typedef struct fun_list {
  char name[128];
  int pc;
  int size;
  struct fun_list *next;
} fun_list;

fun_list *elf_decode(const char *elfname);
void free_fun(fun_list *head);