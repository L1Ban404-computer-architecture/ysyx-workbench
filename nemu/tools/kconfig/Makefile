CONF := build/conf
SOURCES := conf.c confdata.c expr.c preprocess.c symbol.c util.c \
	build/lexer.lex.c build/parser.tab.c

$(CONF): $(SOURCES) $(wildcard *.h) menu.c Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) -O2 -I. -DYYDEBUG $(SOURCES) -o $@ $(LDFLAGS)

build/parser.tab.c build/parser.tab.h &: parser.y
	@mkdir -p $(@D)
	bison -d -o build/parser.tab.c $<

build/lexer.lex.c: lexer.l build/parser.tab.h
	flex -o $@ $<
