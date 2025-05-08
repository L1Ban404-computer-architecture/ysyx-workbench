TOP=top
OBJ_DIR=build

VFLAGS=--trace-fst --top-module $(TOP) $(OPTVFLAGS) 
V_SOURCES:=$(wildcard vsrc/**/*.v vsrc/*.v)
V_TARGET:=$(OBJ_DIR)/V$(TOP)__ALL.a

CC=g++
CFLAGS=-std=c++17 -g -Wall $(OPTCFLAGS)
C_SOURCES:=$(wildcard csrc/**/*.c csrc/*.c csrc/**/*.cpp csrc/*.cpp)
INCLUDES:=-I$(OBJ_DIR) -I$(VERILATOR_ROOT)/include -I$(VERILATOR_ROOT)/include/vltstd
C_OBJS:=$(patsubst csrc/%.cpp, $(OBJ_DIR)/%.o, $(filter %.cpp, $(C_SOURCES))) \
        $(patsubst csrc/%.c, $(OBJ_DIR)/%.o, $(filter %.c, $(C_SOURCES)))

VERILATED_LIBS:=$(shell \
  find ./csrc -type f \( -name "*.c" -o -name "*.cpp" -o -name "*.h" \) | \
  xargs grep -hE '^\s*#\s*include' | \
  sed -E 's/^\s*#\s*include\s*[<"]([^">]+)[">].*/\1/' | \
  grep '^verilated.*\.h$$' | \
  sed -E 's/\.h$$//' | \
  sort -u | \
  sed 's/^/-l/' \
) -lz

all: sim

$(OBJ_DIR)/V$(TOP).mk: $(V_SOURCES)
	verilator --cc $(V_SOURCES) --Mdir $(OBJ_DIR) $(VFLAGS)
 
$(V_TARGET): $(OBJ_DIR)/V$(TOP).mk
	make -C $(OBJ_DIR) -f V$(TOP).mk

$(OBJ_DIR)/%.o: csrc/%.cpp $(OBJ_DIR)/V$(TOP).mk
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJ_DIR)/%.o: csrc/%.c $(OBJ_DIR)/V$(TOP).mk
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

verilate: $(OBJ_DIR)/V$(TOP).mk

sim: $(C_OBJS) $(V_TARGET)
	$(CC) -o $@ $^ -L$(VERILATOR_ROOT)/lib $(VERILATED_LIBS)

run: sim
	./$<
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	gtkwave waveform.fst

clean:
	rm -rf build sim waveform.fst compile_commands.json 

include ../Makefile

