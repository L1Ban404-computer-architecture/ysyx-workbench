# Loaded after Verilator's generated Vtop.mk. Older CI releases only define
# Vtop__ALL.a; use the same object lists to build PIC model and runtime archives.
libVtop.a: $(VK_OBJS) $(VK_USER_OBJS) $(VM_HIER_LIBS)
libverilated.a: $(VK_GLOBAL_OBJS)
