#include <common.h>
#include <elf.h>
#include <log.h>

typedef MUXDEF(CONFIG_ISA64, Elf64_Ehdr, Elf32_Ehdr) Elf_Ehdr;
typedef MUXDEF(CONFIG_ISA64, Elf64_Shdr, Elf32_Shdr) Elf_Shdr;
typedef MUXDEF(CONFIG_ISA64, Elf64_Sym, Elf32_Sym) Elf_Sym;
typedef MUXDEF(CONFIG_ISA64, Elf64_Word, Elf32_Word) Elf_Word;

static FILE *elf_fp = NULL;
static Elf_Ehdr *ehdr = NULL;
static Elf_Shdr *shdr = NULL;
static Elf_Sym *sym_tab = NULL;
static char *str_sec = NULL;

/* ELF header (Ehdr) initialization */
static void ehdr_init() {
  ehdr = malloc(sizeof(Elf_Ehdr));
  assert(ehdr);
  assert(fread(ehdr, 1, sizeof(Elf_Ehdr), elf_fp) == sizeof(Elf_Ehdr));
  // Format check
  assert(memcmp(ehdr->e_ident, ELFMAG, SELFMAG) == 0);
  assert(ehdr->e_ident[EI_CLASS] ==
         MUXDEF(CONFIG_ISA64, ELFCLASS64, ELFCLASS32));
  assert(ehdr->e_ident[EI_DATA] == ELFDATA2LSB);
  return;
}
/* Section header (Shdr) initialization */
static Elf_Word shdr_init() {
  assert(ehdr->e_shoff != 0);
  Elf_Word shnum = ehdr->e_shnum;
  assert(shnum); // Ignore the expansion of e_shnum of 0 for the time being
  shdr = malloc(ehdr->e_shentsize * shnum);
  assert(shdr);
  fseek(elf_fp, ehdr->e_shoff, SEEK_SET);
  assert(fread(shdr, ehdr->e_shentsize, shnum, elf_fp) ==
         ehdr->e_shentsize * shnum);
  return shnum;
}
/* Shdr entry initialization */
static void *shdr_entry_init(Elf_Shdr *entry) {
  void *section = malloc(entry->sh_size);
  assert(section);
  fseek(elf_fp, entry->sh_offset, SEEK_SET);
  assert(fread(section, 1, entry->sh_size, elf_fp) == entry->sh_size);
  return section;
}
/* Shdr entry with type initialization */
static Elf_Word shdr_type_entry_init(Elf_Word shnum, int type) {
  for (Elf_Word i = shnum - 1; i >= 0; i--) {
    if (shdr[i].sh_type == type) {
      sym_tab = shdr_entry_init(shdr + i);
      return i;
    }
  }
  return shnum;
}
/* Free ptrs */
static void elf_free() {
  fclose(elf_fp);
  free(ehdr);
  free(shdr);
  free(sym_tab);
  free(str_sec);
}
/* Sym table entry witn type initialization */
fun_list *get_fun_list(Elf_Word sym_num) {
  fun_list *cur = NULL;
  fun_list *head = NULL;
  for (Elf_Word i = 0; i < sym_num; i++) {
    if (ELF32_ST_TYPE(sym_tab[i].st_info) != STT_FUNC)
      continue;
    if (!head) {
      head = malloc(sizeof(fun_list));
      assert(head);
      strncpy(head->name, str_sec + sym_tab[i].st_name, 127);
      head->pc = sym_tab[i].st_value;
      head->size = sym_tab[i].st_size;
      cur = head;
      continue;
    }
    cur->next = malloc(sizeof(fun_list));
    cur = cur->next;
    assert(cur);
    strncpy(cur->name, str_sec + sym_tab[i].st_name, 127);
    cur->pc = sym_tab[i].st_value;
    cur->size = sym_tab[i].st_size;
  }
  return head;
}
/* Print info of funcs*/
void print_fun(fun_list *head) {
  assert(head);
  for (fun_list *cur = head; cur; cur = cur->next) {
    printf("Name: %s; Pc: 0x%02X; Size: %d\n", cur->name, cur->pc, cur->size);
  }
}
/* Free info of funcs*/
void free_fun(fun_list *head) {
  fun_list *cur = head;
  while (cur) {
    fun_list *next = cur->next;
    free(cur);
    cur = next;
  }
}
/* ELF decode */
fun_list *elf_decode(const char *elfname) {
  elf_fp = fopen(elfname, "rb");
  assert(elf_fp);
  // Ehdr initialization
  ehdr_init();
  // Shdr initialization
  Elf_Word shnum = shdr_init();
  // Symbol table initialization
  Elf_Word sym_index = shdr_type_entry_init(shnum, SHT_SYMTAB);
  Elf_Word sym_num = shdr[sym_index].sh_size / shdr[sym_index].sh_entsize;
  str_sec = shdr_entry_init(shdr + shdr[sym_index].sh_link);
  // Print the name of fun_name
  fun_list *fun_lists = get_fun_list(sym_num);
  elf_free();
  return fun_lists;
}
/* Template */
// int main() {
//   fun_list *fun_lists = elf_decode("example.elf");
//   print_fun(fun_lists);
//   free_fun(fun_lists);
//   return 0;
// }