COMPILE_FLAGS_STAMP := $(BUILD_DIR)/.compile-flags
LINK_FLAGS_STAMP    := $(BUILD_DIR)/.link-flags
quote_for_shell = '$(subst ','\'',$(1))'

.PHONY: FORCE_FLAGS_STAMP
FORCE_FLAGS_STAMP:

$(COMPILE_FLAGS_STAMP): FORCE_FLAGS_STAMP
	@mkdir -p $(dir $@)
	@{ \
		printf '%s\n' $(call quote_for_shell,CXX=$(CXX)); \
		printf '%s\n' $(call quote_for_shell,PROJECT_CXXFLAGS=$(PROJECT_CXXFLAGS)); \
		printf '%s\n' $(call quote_for_shell,CXXFLAGS=$(CXXFLAGS)); \
	} > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp

$(LINK_FLAGS_STAMP): FORCE_FLAGS_STAMP
	@mkdir -p $(dir $@)
	@{ \
		printf '%s\n' $(call quote_for_shell,LD=$(LD)); \
		printf '%s\n' $(call quote_for_shell,PROJECT_LDFLAGS=$(PROJECT_LDFLAGS)); \
		printf '%s\n' $(call quote_for_shell,LDFLAGS=$(LDFLAGS)); \
		printf '%s\n' $(call quote_for_shell,ARCHIVES=$(ARCHIVES)); \
		printf '%s\n' $(call quote_for_shell,LIBS=$(LIBS)); \
	} > $@.tmp
	@cmp -s $@.tmp $@ || mv $@.tmp $@
	@rm -f $@.tmp
