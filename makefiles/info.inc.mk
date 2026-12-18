.PHONY: info-objsize info-buildsize info-build info-boards-supported \
        info-features-missing info-modules info-cpu \
        info-features-provided info-features-required \
        info-features-used info-kconfig-variables \
        info-debug-variable-% info-toolchains-supported \
        check-toolchain-supported \
        info-programmers-supported \
        info-rust \
        info-toolchain-capabilities \
        generate-Makefile.ci \
        #

info-objsize:
	@case "$(SORTROW)" in \
	  text) SORTROW=1 ;; \
	  data) SORTROW=2 ;; \
	  bss) SORTROW=3 ;; \
	  dec) SORTROW=4 ;; \
	  "") SORTROW=4 ;; \
	  *) echo "Usage: $(MAKE) info-objsize SORTROW=[text|data|bss|dec]" ; return ;; \
	esac; \
	printf '   text\t   data\t    bss\t    dec\t    hex\tmodule\n'; \
	for i in $(sort $(BASELIBS:%.module=%)); \
	do \
	$(SIZE) -t -d -B $(BINDIR)/$$i/*.o 2> /dev/null | \
	  tail -n1 | \
	  sed -e "s#(TOTALS)#$$i#" | \
	  sed -e 's#$(BINDIR)##'; \
	done | sort -n -r -k $${SORTROW}

info-buildsize:
	@$(SIZE) -d -B $(ELFFILE) || echo ''

info-build:
	@echo 'APPLICATION: $(APPLICATION)'
	@echo 'APPDIR:      $(APPDIR)'
	@echo ''
	@echo 'supported boards:'
	@echo $$(env -i PATH='$(PATH)' LANG='$(LANG)' HOME='$(HOME)' SHELL='$(SHELL)' $(MAKE) info-boards-supported -j)
	@echo ''
	@echo 'BOARD:   $(BOARD)'
	@echo 'CPU:     $(CPU)'
	@echo ''
	@echo 'RIOTBASE:    $(RIOTBASE)'
	@echo 'BOARDDIR:    $(BOARDDIR)'
	@echo 'EXTERNAL_BOARD_DIRS:$(EXTERNAL_BOARD_DIRS)'
	@echo 'RIOTCPU:     $(RIOTCPU)'
	@echo 'RIOTPKG:     $(RIOTPKG)'
	@echo ''
	@echo 'DEFAULT_MODULE: $(sort $(filter-out $(DISABLE_MODULE), $(DEFAULT_MODULE)))'
	@echo 'DISABLE_MODULE: $(sort $(DISABLE_MODULE))'
	@echo 'USEMODULE:      $(sort $(filter-out $(DEFAULT_MODULE), $(USEMODULE)))'
	@echo ''
	@echo 'ELFFILE: $(ELFFILE)'
	@echo 'HEXFILE: $(HEXFILE)'
	@echo 'BINFILE: $(BINFILE)'
	@echo 'FLASHFILE: $(FLASHFILE)'
	@echo ''
	@echo 'FEATURES_USED:'
	@echo '         $(or $(FEATURES_USED), -none-)'
	@echo 'FEATURES_REQUIRED:'
	@echo '         $(or $(sort $(FEATURES_REQUIRED)), -none-)'
	@echo 'FEATURES_REQUIRED_ANY:'
	@echo '         $(or $(sort $(FEATURES_REQUIRED_ANY)), -none-)'
	@echo 'FEATURES_OPTIONAL_ONLY (optional that are not required, strictly "nice to have"):'
	@echo '         $(or $(FEATURES_OPTIONAL_ONLY), -none-)'
	@echo 'FEATURES_OPTIONAL_MISSING (missing optional features):'
	@echo '         $(or $(FEATURES_OPTIONAL_MISSING), -none-)'
	@echo 'FEATURES_PROVIDED (by the board or USEMODULE'"'"'d drivers):'
	@echo '         $(or $(sort $(FEATURES_PROVIDED)), -none-)'
	@echo 'FEATURES_MISSING (only non optional features):'
	@echo '         $(or $(FEATURES_MISSING), -none-)'
	@echo 'FEATURES_BLACKLIST (blacklisted features):'
	@echo '         $(or $(sort $(FEATURES_BLACKLIST)), -none-)'
	@echo 'FEATURES_USED_BLACKLISTED (used but blacklisted features):'
	@echo '         $(or $(sort $(FEATURES_USED_BLACKLISTED)), -none-)'
	@echo ''
	@echo 'FEATURES_CONFLICT:     $(FEATURES_CONFLICT)'
	@echo 'FEATURES_CONFLICT_MSG: $(FEATURES_CONFLICT_MSG)'
	@echo 'FEATURES_CONFLICTING:'
	@echo '         $(or $(FEATURES_CONFLICTING), -none-)'
	@echo 'FEATURES_CONFLICTING_MSG:'
	@echo '         $(or $(FEATURES_CONFLICTING_MSG), -none-)'
	@echo ''
	@echo -e 'INCLUDES:$(patsubst %, \n\t%, $(INCLUDES))'
	@echo ''
	@echo 'CC:      $(CC)'
	@echo 'CFLAGS:$(patsubst %, \n\t%, $(subst ','"'"',$(CFLAGS)))'
	@echo ''
	@echo 'CXX:     $(CXX)'
	@echo -e 'CXXUWFLAGS:$(patsubst %, \n\t%, $(CXXUWFLAGS))'
	@echo -e 'CXXEXFLAGS:$(patsubst %, \n\t%, $(CXXEXFLAGS))'
	@echo ''
	@echo 'RUST_TARGET: $(RUST_TARGET)'
	@echo 'CARGO_PROFILE: $(CARGO_PROFILE)'
	@echo 'CARGO_OPTIONS: $(CARGO_OPTIONS)'
	@echo ''
	@echo 'LINK:    $(LINK)'
	@echo -e 'LINKFLAGS:$(patsubst %, \n\t%, $(LINKFLAGS))'
	@echo ''
	@echo 'OBJCOPY: $(OBJCOPY)'
	@echo 'OFLAGS:  $(OFLAGS)'
	@echo ''
	@echo 'FLASHER: $(FLASHER)'
	@echo 'FFLAGS:  $(FFLAGS)'
	@echo ''
	@echo 'TERMPROG:  $(TERMPROG)'
	@echo 'TERMFLAGS: $(TERMFLAGS)'
	@echo 'TERMENV:   $(TERMENV)'
	@echo 'PORT:      $(PORT)'
	@echo 'PROG_DEV:  $(PROG_DEV)'
	@echo ''
	@echo 'DEBUGGER:       $(DEBUGGER)'
	@echo 'DEBUGGER_FLAGS: $(DEBUGGER_FLAGS)'
	@echo
	@echo 'DLCACHE:            $(DLCACHE)'
	@echo 'DLCACHE_DIR:        $(DLCACHE_DIR)'
	@echo 'DOWNLOAD_TO_FILE:   $(DOWNLOAD_TO_FILE)'
	@echo 'UNZIP_HERE:         $(UNZIP_HERE)'
	@echo ''
	@echo 'DEBUGSERVER:       $(DEBUGSERVER)'
	@echo 'DEBUGSERVER_FLAGS: $(DEBUGSERVER_FLAGS)'
	@echo ''
	@echo 'DEBUGCLIENT:       $(DEBUGCLIENT)'
	@echo 'DEBUGCLIENT_FLAGS: $(DEBUGCLIENT_FLAGS)'
	@echo ''
	@echo 'RESET:       $(RESET)'
	@echo 'RESET_FLAGS: $(RESET_FLAGS)'
	@echo ''
	@echo -e 'MAKEFILE_LIST:$(patsubst %, \n\t%, $(abspath $(MAKEFILE_LIST)))'

define json_string_or_null
$(or $(1:%="%"), null)
endef

# Convert a space separated list to a JSON array
define _to_json_string_list
[$(filter-out "","$(subst $(space),"$(comma)$(space)",$(1))")]
endef

json_escape_swap := EsCaPe
json_escape_quote := QuOtE
# Corrects quotation and escape sequences in a string to be JSON compliant.
# This does not support the use of single quotation. All single quotation marks
# are removed.
define to_json_string_list
$(call _to_json_string_list,$(strip $(subst $(json_escape_swap),\,\
  $(subst $(json_escape_quote),",\
  $(subst \,$(json_escape_swap)$(json_escape_swap),\
  $(subst \/,$(json_escape_swap)/,\
  $(subst \b,$(json_escape_swap)b,\
  $(subst \f,$(json_escape_swap)f,\
  $(subst \n,$(json_escape_swap)n,\
  $(subst \r,$(json_escape_swap)r,\
  $(subst \t,$(json_escape_swap)t,\
  $(subst \u,$(json_escape_swap)u,\
  $(subst ',,\
  $(subst ",$(json_escape_swap)$(json_escape_quote),\
  $(1)))))))))))))))
endef

# Crude json encoded build info.
# The output generated here is a best-effort JSON encoding, it is not perfect,
# converting the space separated lists in Make to a JSON array is flawed, it
# doesn't consider quoted parts as a single list item.  This mainly shows up in
# cflags such as:  -DNIMBLE_HOST_PRIO="(NIMBLE_CONTROLLER_PRIO + 1)", this is
# splitted into 3 array elements.
info-build-json:
	@echo '{ '
	@echo '"APPLICATION": "$(APPLICATION)",'
	@echo '"APPDIR": "$(APPDIR)",'
	@echo '"BOARD": "$(BOARD)",'
	@echo '"CPU": "$(CPU)",'
	@echo '"RIOTBASE": "$(RIOTBASE)",'
	@echo '"BOARDDIR": "$(BOARDDIR)",'
	@echo '"RIOTCPU": "$(RIOTCPU)",'
	@echo '"RIOTPKG": "$(RIOTPKG)",'
	@echo '"EXTERNAL_BOARD_DIRS": $(call to_json_string_list,$(EXTERNAL_BOARD_DIRS)),'
	@echo '"BINDIR": "$(BINDIR)",'
	@echo '"ELFFILE": "$(ELFFILE)",'
	@echo '"HEXFILE": "$(HEXFILE)",'
	@echo '"BINFILE": "$(BINFILE)",'
	@echo '"FLASHFILE": "$(FLASHFILE)",'
	@echo '"EXTERNAL_MODULE_DIRS": $(call to_json_string_list,$(EXTERNAL_MODULE_DIRS)),'
	@echo '"EXTERNAL_MODULE_PATHS": $(call to_json_string_list,$(EXTERNAL_MODULE_PATHS)),'
	@echo '"EXTERNAL_PKG_DIRS": $(call to_json_string_list,$(EXTERNAL_PKG_DIRS)),'
	@echo '"DEFAULT_MODULE": $(call to_json_string_list,$(sort $(filter-out $(DISABLE_MODULE), $(DEFAULT_MODULE)))),'
	@echo '"DISABLE_MODULE": $(call to_json_string_list,$(sort $(DISABLE_MODULE))),'
	@echo '"USEMODULE": $(call to_json_string_list,$(sort $(filter-out $(DEFAULT_MODULE), $(USEMODULE)))),'
	@echo '"USEPKG": $(call to_json_string_list,$(sort $(USEPKG))),'
	@echo '"FEATURES_USED": $(call to_json_string_list,$(FEATURES_USED)),'
	@echo '"FEATURES_REQUIRED": $(call to_json_string_list,$(sort $(FEATURES_REQUIRED))),'
	@echo '"FEATURES_REQUIRED_ANY": $(call to_json_string_list,$(sort $(FEATURES_REQUIRED_ANY))),'
	@echo '"FEATURES_OPTIONAL_ONLY": $(call to_json_string_list,$(FEATURES_OPTIONAL_ONLY)),'
	@echo '"FEATURES_OPTIONAL_MISSING": $(call to_json_string_list,$(FEATURES_OPTIONAL_MISSING)),'
	@echo '"FEATURES_PROVIDED": $(call to_json_string_list,$(sort $(FEATURES_PROVIDED))),'
	@echo '"FEATURES_MISSING": $(call to_json_string_list,$(FEATURES_MISSING)),'
	@echo '"FEATURES_BLACKLIST": $(call to_json_string_list,$(sort $(FEATURES_BLACKLIST))),'
	@echo '"FEATURES_USED_BLACKLISTED": $(call to_json_string_list,$(sort $(FEATURES_USED_BLACKLISTED))),'
	@echo '"FEATURES_CONFLICT": $(call to_json_string_list,$(FEATURES_CONFLICT)),'
	@echo '"FEATURES_CONFLICTING": $(call to_json_string_list,$(FEATURES_CONFLICTING)),'
	@echo '"PREFIX": $(call json_string_or_null,$(PREFIX)),'
	@echo '"CC": "$(CC)",'
	@echo '"CXX": "$(CXX)",'
	@echo '"LINK": "$(LINK)",'
	@echo '"OBJCOPY": "$(OBJCOPY)",'
	@echo '"INCLUDES": $(call to_json_string_list,$(strip $(INCLUDES))),'
	@echo '"OFLAGS":  $(call to_json_string_list,$(OFLAGS)),'
	@echo '"CFLAGS": $(call to_json_string_list,$(CFLAGS)),'
	@echo '"CXXUWFLAGS": $(call to_json_string_list,$(CXXUWFLAGS)),'
	@echo '"CXXEXFLAGS": $(call to_json_string_list,$(CXXEXFLAGS)),'
	@echo '"LINKFLAGS": $(call to_json_string_list,$(LINKFLAGS))'
	@echo '}'


info-files: QUIET := 0
info-files:
	@( \
	  echo "$(abspath $(MAKEFILE_LIST))" | tr ' ' '\n'; \
	  CSRC="$$($(MAKE) USEPKG="" -Bn | grep -o -e "[^ ]\+\.[csS]$$" -e "[^ ]\+\.[csS][ \']" | grep -v -e "^\s*-D")"; \
	  echo "$$CSRC"; \
	  echo "$(RIOTBASE)/Makefile.base"; \
	  echo "$$CSRC" | xargs dirname -- | sort | uniq | xargs -I{} find {} -name "Makefile*"; \
	  echo "$$CSRC" | xargs $(CC) $(CFLAGS) $(INCLUDES) -MM 2> /dev/null | grep -o "[^ ]\+\.h"; \
	  if [ -n "$$SRCXX" ]; then \
	    CPPSRC="$$($(MAKE) -Bn USEPKG="" | grep -o -e "[^ ]\+\.cpp" | grep -v -e "^\s*-D")"; \
	    echo "$$CPPSRC"; \
	    echo "$$CPPSRC" | xargs dirname -- | sort | uniq | xargs -I{} find {} -name "Makefile*"; \
	    echo "$$CPPSRC" | xargs $(CXX) $(CXXFLAGS) $(INCLUDES) -MM 2> /dev/null | grep -o "[^ ]\+\.h"; \
	  fi; \
	  $(foreach pkg,$(USEPKG),find $(RIOTPKG)/$(pkg) -type f;) \
	) | sort | uniq | sed 's#$(RIOTBASE)/##'

info-modules:
	@for i in $(sort $(USEMODULE)); do echo $$i; done

info-packages:
	@for i in $(sort $(USEPKG)); do echo $$i; done

info-cpu:
	@echo $(CPU)

info-features-provided:
	@for i in $(sort $(FEATURES_PROVIDED)); do echo $$i; done

info-features-required:
	@for i in $(sort $(FEATURES_REQUIRED)); do echo $$i; done

info-features-missing:
	@for i in $(FEATURES_MISSING); do echo $$i; done

info-features-used:
	@for i in $(FEATURES_USED); do echo $$i; done

# This target prints all variables set via KConfig sorted alphabetically for
# debugging.
info-kconfig-variables:
	@for i in $(sort $(filter CONFIG_%,$(.VARIABLES))); do echo $$i; done

info-debug-variable-%:
	@echo $($*)

info-toolchains-supported:
	@echo $(filter-out $(TOOLCHAINS_BLACKLIST),$(TOOLCHAINS_SUPPORTED))

check-toolchain-supported:
	@exit $(if $(filter $(TOOLCHAIN),$(filter-out $(TOOLCHAINS_BLACKLIST),$(TOOLCHAINS_SUPPORTED))),0,1)

info-programmers-supported:
	@echo $(sort $(PROGRAMMERS_SUPPORTED))

# Prints the values discovered by the CC_SUPPORTS_*/LINKER_SUPPORTS_*/etc.
# `?=` checks, one KEY=VALUE pair per line. This lets the discovery be forced
# once (e.g. per BOARD/TOOLCHAIN) and the result be fed back into subsequent
# builds, instead of every build re-running the checks.
#
# If TOOLCHAIN_CAPABILITIES_MK is set, the pairs are written directly to that
# file instead of stdout. This is deliberately done from inside the recipe
# (via shell redirection), rather than by capturing this target's stdout
# from outside: GNU Make prints any '$(info ...)' encountered anywhere while
# parsing the makefiles (e.g. sys/ztimer/Makefile.include) to stdout as well,
# regardless of target, so capturing "make's stdout" would risk mixing such
# unrelated messages into the cached file.
info-toolchain-capabilities:
	@( $(foreach v,$(TOOLCHAIN_CAPABILITY_VARS),echo $(v)=$($(v));) ) $(if $(TOOLCHAIN_CAPABILITIES_MK),> $(TOOLCHAIN_CAPABILITIES_MK))

# Optional makefile fragment with pre-discovered toolchain capability
# variables for this exact BOARD/TOOLCHAIN combination, e.g. as written by
# `make info-toolchain-capabilities` above with TOOLCHAIN_CAPABILITIES_MK set
# to a file, by an external caller (such as CI). This must be included
# before the CC_SUPPORTS_*/LINKER_SUPPORTS_*/etc. `?=` checks below and in
# the other makefiles that populate TOOLCHAIN_CAPABILITY_VARS, so their
# checks are skipped once the values are already known. Silently does
# nothing if unset or the file does not exist.
-include $(TOOLCHAIN_CAPABILITIES_MK)

info-rust:
	cargo version
	c2rust --version
	@echo "To use this setup of Rust in an IDE, add these command line arguments to the \`cargo check\` or \`rust-analyzer\`:"
	@echo "    --profile $(CARGO_PROFILE) $(CARGO_OPTIONS)"
	@echo "and export these environment variables:"
	@echo "    CARGO_BUILD_TARGET=\"$(RUST_TARGET)\""
	@echo "    RIOT_COMPILE_COMMANDS_JSON=\"$(CARGO_COMPILE_COMMANDS)\""
	@echo "    RIOTBUILD_CONFIG_HEADER_C=\"$(RIOTBUILD_CONFIG_HEADER_C)\""
	@echo "You can also call cargo related commands with \`make cargo-command CARGO_COMMAND=\"cargo check\"\`."
	@echo "Beware that the way command line arguments are passed in is not consistent across cargo commands, so adding \`--profile $(CARGO_PROFILE)\` or other flags from above as part of CARGO_COMMAND may be necessary."
