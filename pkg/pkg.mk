#
# Include this file if your package needs to be checked out by git
#
# A package is up to date when its '.git-prepared' file is up to date.
# Any change to the package makefile will force updating the repository
#
# Packages should include this file just after defining the PKG_* variables
# This will ensure the variables are defined in the Makefile.

RIOTMAKE ?= $(RIOTBASE)/makefiles

include $(RIOTMAKE)/utils/ansi.mk
include $(RIOTMAKE)/utils/strings.mk
include $(RIOTMAKE)/color.inc.mk

ifneq (,$(.DEFAULT_GOAL))
  $(error $(lastword $(MAKEFILE_LIST)) must be included at the beginning of the file after defining the PKG_* variables)
endif

ifeq (,$(PKG_NAME))
  $(error PKG_NAME not defined)
endif
ifeq (,$(PKG_URL))
  $(error PKG_URL not defined)
endif
ifeq (,$(PKG_VERSION))
  $(error PKG_VERSION not defined)
endif
ifeq (,$(PKG_LICENSE))
  $(error PKG_LICENSE not defined)
endif

ifneq (, $(PKG_MIRROR_URL))
  ifneq (0, $(PKG_USE_MIRROR))
    PKG_URL = $(PKG_MIRROR_URL)
  endif
endif

# Third-party code is not (yet) expected to pass static analysis. Export this,
# so that it also applies to all modules built from the package's sources.
export MODULE_SUPPORTS_STATIC_ANALYSIS ?= 0

PKG_DIR ?= $(CURDIR)
PKG_PATCH_DIR ?= $(PKG_DIR)/patches

PKG_BUILD_OUT_OF_SOURCE ?= 1
ifeq (1,$(PKG_BUILD_OUT_OF_SOURCE))
  PKG_SOURCE_DIR ?= $(PKGDIRBASE)/$(PKG_NAME)
  PKG_BUILD_DIR ?= $(BINDIR)/pkg-build/$(PKG_NAME)
else
  # in-source builds: packages are cloned within the application build
  # directory in a separate pkg tree
  PKG_SOURCE_DIR ?= $(BINDIR)/pkg/$(PKG_NAME)
  PKG_BUILD_DIR = $(PKG_SOURCE_DIR)
endif

# If CARGO_HOME is set, use it to search for `git-cache-rs` (git-cache),
# otherwise try the local default directory. The git-cache can also be set
# directly with GIT_CACHE_RS.
CARGO_HOME ?= $(HOME)/.cargo

DEFAULT_GIT_CACHE_RS ?= $(CARGO_HOME)/bin/git-cache
ifeq ($(DEFAULT_GIT_CACHE_RS),$(wildcard $(DEFAULT_GIT_CACHE_RS)))
  GIT_CACHE_RS ?= $(DEFAULT_GIT_CACHE_RS)
endif

# The PKG_SOURCE_LOCAL and PKG_SOURCE_LOCAL_$(PKG_NAME) variables can be used to
# override the package source with a local folder, which is useful during
# development.
ifeq ("environment", "$(origin PKG_SOURCE_LOCAL)")
  $(call echowarn,("Warning: You set a global PKG_SOURCE_LOCAL in the"\
         "environment. This can have effects on all packages! Consider using"\
         "PKG_SOURCE_LOCAL_$(call uppercase_and_underscore,$(PKG_NAME)) instead!"))
endif

PKG_SOURCE_LOCAL ?= $(PKG_SOURCE_LOCAL_$(call uppercase_and_underscore,$(PKG_NAME)))

ifneq (,$(PKG_SOURCE_LOCAL))
  $(call echowarn,("Warning: PKG_SOURCE_LOCAL in use! Remember to remove it"\
         "before committing!"))

  include $(RIOTBASE)/pkg/local.mk
else

ifeq ($(QUIET),1)
  GIT_QUIET ?= --quiet
endif

GITFLAGS ?= -c user.email=buildsystem@riot -c user.name="RIOT buildsystem"

ifneq (,$(GITAMFLAGS))
  $(call echowarn,("Setting GITAMFLAGS is deprecated and will be removed after"\
                   "the 2027.04 Release. Modify your patch to be applicable"\
                   "with the default settings!"))
else
  # These flags will be amended to the `git am` command after the deprecation
  # period has ended.
  GITAMFLAGS ?= $(GIT_QUIET)
  GITAMFLAGS += --no-gpg-sign --ignore-whitespace --whitespace=nowarn
endif

.PHONY: all prepare clean distclean FORCE

PKG_PATCHES = $(sort $(wildcard $(PKG_PATCH_DIR)/*.patch))

PKG_STATE_FILE = .pkg-state.git
PKG_STATE      = $(PKG_SOURCE_DIR)/$(PKG_STATE_FILE)

PKG_PREPARED   = $(PKG_STATE)-prepared
PKG_PATCHED    = $(PKG_STATE)-patched
PKG_DOWNLOADED = $(PKG_STATE)-downloaded

# Custom prepared target that can be defined in packages Makefile.
PKG_CUSTOM_PREPARED ?=

# Declare 'all' first to have it being the default target
all: prepare

BUILD_DIR ?= $(RIOTBASE)/build

$(BUILD_DIR)/CACHEDIR.TAG:
	$(Q)mkdir -p "$(BUILD_DIR)"
	$(Q)echo "Signature: 8a477f597d28d172789f06886806bc55" > "$@"
	$(Q)echo "# This folder contains RIOT's build cache" >> "$@"

# Ensure that packages that have dynamic sparse paths (e.g., pkg/cmsis) or
# packages that can be built sparse and non-sparse (e.g. nrfx) are rebuilt
# when the (sparse) paths of the time of checkout are not the same as needed now.
# Example 1: Build a) only needs CMSIS/Core. Build b) also needs CMSIS/DSP.
#   If b) is built after a), the sources need to be checked out again.
# Example 2: Build a) only needs nRF vendor headers. Build b) needs the full nrfx
#   package. If b) is built after a), the package is incomplete and the sources
#   need to be checked out again.
#
# This snippet is doing an ad-hoc (but faster) "|$(LAZYSPONGE)". The sparse
# paths (also the empty list!) of a compilation run are saved in
# `$(PKG_SOURCE_DIR).sparse` as `$(PKG_SPARSE_TAG)` and compared to the current
# sparse paths in `$(PKG_SPARSE_PATHS)`. A mismatch triggers a rebuild.
PKG_SPARSE_TAG = $(PKG_SOURCE_DIR).sparse
$(PKG_SPARSE_TAG): FORCE
	$(Q)if test -f $@; then \
	  test "$$(cat $@)" = "$(PKG_SPARSE_PATHS)" && exit 0; \
	fi; \
	mkdir -p $$(dirname $@) && echo "$(PKG_SPARSE_PATHS)" > $@

# Add noop builtin to avoid "Nothing to be done for prepare" message
prepare: $(PKG_PREPARED) | $(BUILD_DIR)/CACHEDIR.TAG
	@:

# Allow packages to add a custom step to be `prepared`.
# It should be a dependency of `$(PKG_PREPARED)` and depend on `$(PKG_PATCHED)`
$(PKG_PREPARED): $(PKG_PATCHED)
	@touch $@

# Use explicit '--git-dir' and '--work-tree' to prevent issues when the
# directory is not a git repository for any reason (clean -xdff or others)
GIT_IN_PKG = git -C $(PKG_SOURCE_DIR) --git-dir=.git --work-tree=.

# When $(PKG_PATCHED).d is included $(PKG_PATCHED) prerequisites will include
# the old prerequisites forcing a rebuild on prerequisite removal, but we do
# not want to generate $(PKG_PATCHED).d with the old prerequisites.
# If the git repo changes, the files have to be patched again.
PKG_PATCHED_PREREQUISITES = $(PKG_PATCHES) $(PKG_DOWNLOADED) $(PKG_SOURCE_DIR)/.git $(MAKEFILE_LIST)

# Generate dependency file. Force rebuilding on dependency deletion
# Warning: It will be evaluated before target execution, so use as first step
#   $1: output file name
gen_dependency_files = $(file >$1,$@: $2)$(foreach f,$2,$(file >>$1,$(f):))

# Patch the package
# * create dependencies files
# * clean, without removing the 'state' files
# * checkout the wanted base commit
# * apply patches if there are any. (If none, it does nothing)
#   * CI builds use `git apply`, which is >10x faster than `git am`, but does
#     not create individual commits.
$(PKG_PATCHED): $(PKG_PATCHED_PREREQUISITES)
	$(if $(QUIETER),,@echo "[INFO] patching $(PKG_NAME)")
	$(call gen_dependency_files,$@.d,$(PKG_PATCHED_PREREQUISITES))
	$(Q)$(GIT_IN_PKG) clean $(GIT_QUIET) -xdff '**' -e $(PKG_STATE:$(PKG_SOURCE_DIR)/%='%*')
	$(Q)$(GIT_IN_PKG) checkout $(GIT_QUIET) -f $(PKG_VERSION)
	$(Q) if test -n "$(PKG_PATCHES)" ; then \
	       if test "$(RIOT_CI_BUILD)" = "1" ; then \
	         $(GIT_IN_PKG) apply --index --ignore-whitespace --whitespace=nowarn $(PKG_PATCHES) ; \
	       else \
	         $(GIT_IN_PKG) $(GITFLAGS) am $(GITAMFLAGS) $(PKG_PATCHES) ; \
	       fi ; \
	     fi
	$(Q)touch $@

$(PKG_DOWNLOADED): $(MAKEFILE_LIST) $(PKG_SPARSE_TAG) | $(PKG_SOURCE_DIR)/.git
	$(if $(QUIETER),,@echo "[INFO] updating $(PKG_NAME) $(PKG_DOWNLOADED)")
	$(Q)if ! $(GIT_IN_PKG) cat-file -e $(PKG_VERSION); then \
		$(if $(QUIETER),,printf "[INFO] fetching new $(PKG_NAME) version "$(PKG_VERSION)"\n";) \
		$(GIT_IN_PKG) fetch $(GIT_QUIET) "$(PKG_URL)" "$(PKG_VERSION)"; \
	fi
	$(Q)echo $(PKG_VERSION) > $@

ifneq (,$(GIT_CACHE_RS))
$(PKG_SOURCE_DIR)/.git: $(PKG_SPARSE_TAG) | $(PKG_CUSTOM_PREPARED)
	$(if $(QUIETER),,@echo "[INFO] cloning $(PKG_NAME) with git-cache-rs")
	$(Q)rm -Rf $(PKG_SOURCE_DIR)
	$(Q)$(GIT_CACHE_RS) clone --commit $(PKG_VERSION) $(addprefix --sparse-add ,$(PKG_SPARSE_PATHS)) -- $(PKG_URL) $(PKG_SOURCE_DIR)
else
# redirect stderr so git sees a pipe and not a terminal see https://github.com/git/git/blob/master/progress.c#L138
$(PKG_SOURCE_DIR)/.git: $(PKG_SPARSE_TAG) | $(PKG_CUSTOM_PREPARED)
	$(if $(QUIETER),,@echo "[INFO] cloning $(PKG_NAME) without cache")
	@$(call sh_echowarn,("[INFO] Consider using git-cache-rs to speed up your build"\
	  "and reduce network traffic! See:" \
	  "https://guides.riot-os.org/build-system/advanced_build_system_tricks/#speed-up-builds-with-git-cache-rs"))
	$(Q)rm -Rf $(PKG_SOURCE_DIR)
	$(Q)mkdir -p $(PKG_SOURCE_DIR)
	$(Q)git init $(GIT_QUIET) $(PKG_SOURCE_DIR)
	$(Q)if [ -n "$(PKG_SPARSE_PATHS)" ]; then \
	  # iff the package uses sparse paths, initialize the repository as sparse \
	  $(if $(QUIETER),,echo "[INFO] using sparse checkout";) \
	  $(GIT_IN_PKG) sparse-checkout init --no-cone; \
	  $(GIT_IN_PKG) sparse-checkout set -- $(foreach p,$(PKG_SPARSE_PATHS),"$(p)"); \
	fi
	$(Q)$(GIT_IN_PKG) remote add origin $(PKG_URL)
	$(Q)$(GIT_IN_PKG) config remote.origin.promisor true
	$(Q)$(GIT_IN_PKG) config remote.origin.partialclonefilter blob:none
	$(Q)$(GIT_IN_PKG) config advice.detachedHead false
	$(Q)$(GIT_IN_PKG) fetch $(GIT_QUIET) --depth=1 -t --filter=blob:none origin $(PKG_VERSION)
	$(Q)$(GIT_IN_PKG) checkout $(GIT_QUIET) $(PKG_VERSION) 2>&1 | cat
endif

ifeq ($(PKG_SOURCE_DIR),$(PKG_BUILD_DIR))
# This is the case for packages that are built within their source directory
# e.g. micropython and openthread
clean::
	@-test -d $(PKG_SOURCE_DIR) && $(GIT_IN_PKG) clean -xdff '**' -e $(PKG_STATE:$(PKG_SOURCE_DIR)/%='%*')
else
clean::
	rm -rf $(PKG_BUILD_DIR)
endif

distclean:: clean
	rm -rf $(PKG_SOURCE_DIR) $(PKG_SPARSE_TAG)

# Dependencies to 'patches'
-include $(PKG_PATCHED).d

# Reset goal for package
.DEFAULT_GOAL =
endif

# Disabling some diagnostics: These issues needs to be fixed upstream
CFLAGS += -Wno-maybe-uninitialized
ifeq (llvm,$(TOOLCHAIN))
  CFLAGS += -Wno-documentation
endif

# Disabling -Wunterminated-string-initialization on toolchains that support this
# warning
ifeq (1,$(call version_is_greater_or_equal,$(GCC_VERSION),15))
  CFLAGS += -Wno-unterminated-string-initialization
  # this flag should not be passed to g++, only gcc:
  CXXUWFLAGS += -Wno-unterminated-string-initialization
endif
