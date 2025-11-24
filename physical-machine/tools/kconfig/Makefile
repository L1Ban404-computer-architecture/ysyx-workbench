NAME = conf
KCONFIG_HOME = $(PM_HOME)/tools/kconfig
obj := $(KCONFIG_HOME)/build
SRCS += $(KCONFIG_HOME)/confdata.c $(KCONFIG_HOME)/expr.c $(KCONFIG_HOME)/preprocess.c $(KCONFIG_HOME)/symbol.c $(KCONFIG_HOME)/util.c
SRCS += $(obj)/lexer.lex.c $(obj)/parser.tab.c
CC = gcc
CFLAGS += -DYYDEBUG
INC_PATH += .
DISTRO = $(shell cat /etc/os-release | grep PRETTY_NAME | sed 's/PRETTY_NAME=//')

ifeq ($(DISTRO),"Gentoo Linux")
LIBS += -ltinfo
endif

ifeq ($(NAME),conf)
SRCS += $(KCONFIG_HOME)/conf.c
else ifeq ($(NAME),mconf)
SRCS += $(KCONFIG_HOME)/mconf.c $(shell find $(KCONFIG_HOME)/lxdialog/ -name "*.c")

LIBS += -lncurses
else
$(error bad target=$(NAME))
endif

include $(NEMU_HOME)/scripts/build.mk

$(obj)/lexer.lex.o: $(obj)/parser.tab.h
$(obj)/lexer.lex.c: lexer.l $(obj)/parser.tab.h
	@echo + LEX $@
	@flex -o $@ $<

$(obj)/parser.tab.c $(obj)/parser.tab.h: parser.y
	@echo + YACC $@
	@bison -v $< --defines=$(obj)/parser.tab.h -o $(obj)/parser.tab.c

conf:
	@$(MAKE) -s

mconf:
	@$(MAKE) -s NAME=mconf

.PHONY: conf mconf
