# This *MUST* be updated in lock-step with the riotbuild image in
# https://github.com/RIOT-OS/riotdocker. The idea is that when checking out
# a random RIOT merge commit, `make BUILD_IN_DOCKER=1` should always succeed.
#
# When the docker image is updated, checks at
# dist/tools/buildsystem_sanity_check/check.sh start complaining in CI, and
# provide the latest values to verify and fill in.

DOCKER_TESTED_IMAGE_REPO_DIGEST := a62c504bbeee0ad8a2df71e17cc3686454e71a50444ae5c6d2ff644e0ba5414a

# "DOCKER_IMAGE_VARIANT" is a placeholder that is substituted by `$(DOCKER_IMAGE_VARIANT)`
DOCKER_PULL_IDENTIFIER := docker.io/riot/DOCKER_IMAGE_VARIANT@sha256:$(DOCKER_TESTED_IMAGE_REPO_DIGEST)
export DOCKER_BUILD_ROOT ?= /data/riotbuild
DOCKER_RIOTBASE ?= $(DOCKER_BUILD_ROOT)/riotbase

# There are currently three flavors of build images: the legacy riotbuild and
# the new tinybuild and smallbuilds. The actual selection is done when all the
# USEMODULEs are fully evaluated, unless a variant was given on the command line.
# Please note that the DOCKER_IMAGE_VARIANT variable does *not* include the
# MCU architecture, that is determined automatically.
DOCKER_IMAGE_VARIANT ?= undefined
DOCKER_IMAGE_VARIANT := $(strip $(DOCKER_IMAGE_VARIANT))

# These targets need to be run before docker can be run
DEPS_FOR_RUNNING_DOCKER :=

# Overwrite if you want to use `docker` with sudo
DOCKER ?= docker

# List of Docker-enabled make goals
DOCKER_MAKECMDGOALS_POSSIBLE := \
  all \
  scan-build \
  scan-build-analyze \
  tests-% \
  #

# On native, we also can run the flash and test in docker
ifneq (, $(filter native%,$(BOARD)))
  DOCKER_MAKECMDGOALS_POSSIBLE += flash
  DOCKER_MAKECMDGOALS_POSSIBLE += test
endif

export DOCKER_MAKECMDGOALS_POSSIBLE
export DOCKER_MAKECMDGOALS := $(filter $(DOCKER_MAKECMDGOALS_POSSIBLE),$(MAKECMDGOALS))

# Docker creates the files .dockerinit and .dockerenv in the root directory of
# the container, we check for the files to determine if we are inside a container.
# Podman uses /run/.containerenv instead.
ifneq (,$(wildcard /.dockerinit /.dockerenv /run/.containerenv))
  export INSIDE_DOCKER := 1
else
  export INSIDE_DOCKER := 0
endif

# Default target for building inside a Docker container if nothing was given
export DOCKER_MAKECMDGOALS ?= all
# List of all exported environment variables that shall be passed on to the
# Docker container, they will only be passed if they are set from the
# environment, not if they are only default Makefile values.
DOCKER_RIOT_CONFIG_VARIABLES := $(filter RIOT_CONFIG_%,$(.VARIABLES))
export DOCKER_ENV_VARS += \
  APPDIR \
  AR \
  AS \
  ASFLAGS \
  BINDIRBASE \
  BOARD \
  BOARDS \
  BUILDRELPATH \
  BUILDTEST_MCU_GROUP \
  BUILDTEST_VERBOSE \
  CC \
  CC_NOCOLOR \
  CFLAGS \
  CONTINUE_ON_EXPECTED_ERRORS \
  CPPMIX \
  CXX \
  CXXEXFLAGS \
  CXXUWFLAGS \
  DEVELHELP \
  $(DOCKER_RIOT_CONFIG_VARIABLES) \
  ELFFILE \
  FLASHFILE \
  HEXFILE \
  IOTLAB_NODE \
  LINK \
  LINKFLAGPREFIX \
  LINKFLAGS \
  LTO \
  OBJCOPY \
  OFLAGS \
  PARTICLE_MONOFIRMWARE \
  PICOLIBC \
  PREFIX \
  PROGRAMMER \
  QUIET \
  QUIETER \
  RIOT_CI_BUILD \
  RIOT_VERSION \
  RIOT_VERSION_CODE \
  RUSTFLAGS \
  SCANBUILD_ARGS \
  SCANBUILD_OUTPUTDIR \
  SIZE \
  STATIC_ANALYSIS \
  TOOLCHAIN \
  UNDEF \
  WERROR \
  #

# List of all exported environment variables that shall be passed on to the
# Docker container since they might have been set through the command line
# and environment.
# Their origin cannot be checked since they are often redefined or overridden
# in Makefile/Makefile.include, etc. and their origin is changed to file
export DOCKER_ENV_VARS_ALWAYS += \
  DISABLE_MODULE \
  DEFAULT_MODULE \
  FEATURES_REQUIRED \
  FEATURES_BLACKLIST \
  FEATURES_OPTIONAL \
  USEMODULE \
  USEPKG \
 #

# Find which variables were set using the command line or the environment and
# pass those to Docker.
# DOCKER_ENVIRONMENT_CMDLINE must be immediately assigned (:=) or otherwise some
# of the environment variables will be overwritten by Makefile.include and their
# origin is changed to "file"
DOCKER_ENVIRONMENT_CMDLINE_AUTO := $(foreach varname,$(DOCKER_ENV_VARS), \
  $(if $(filter environment command,$(origin $(varname))), \
  -e '$(varname)=$(subst ','\'',$($(varname)))', \
  ))
DOCKER_ENVIRONMENT_CMDLINE += $(strip $(DOCKER_ENVIRONMENT_CMDLINE_AUTO))

# Pass variables potentially set through command line or environment
# DOCKER_ENVIRONMENT_CMDLINE_ALWAYS is immediately assigned since this only wants
# to capture variables set via the environment or command line. This will still
# include variables set with '=' or '+=' in the application Makefile since these
# are included before evaluating DOCKER_ENVIRONMENT_CMDLINE_ALWAYS
DOCKER_ENVIRONMENT_CMDLINE_ALWAYS := $(foreach varname,$(DOCKER_ENV_VARS_ALWAYS), \
  -e '$(varname)=$(subst ','\'',$(sort $($(varname))))')
DOCKER_ENVIRONMENT_CMDLINE += $(strip $(DOCKER_ENVIRONMENT_CMDLINE_ALWAYS))

# The variables set on the command line will also be passed on the command line
# in Docker
DOCKER_OVERRIDE_CMDLINE_AUTO := $(foreach varname,$(DOCKER_ENV_VARS), \
    $(if $(filter command,$(origin $(varname))), \
    '$(varname)=$($(varname))', \
    ))
DOCKER_OVERRIDE_CMDLINE += $(strip $(DOCKER_OVERRIDE_CMDLINE_AUTO))

_docker_is_podman = $(call memoized,_docker_is_podman,$(shell \
    $(DOCKER) --version | grep podman 2>/dev/null))

# Set default run flags:
# - allocate a pseudo-tty
# - remove container on exit
# - set username/UID to executor
DOCKER_USER ?= $$(id -u):$$(id -g)
DOCKER_USER_OPT = $(if $(_docker_is_podman),--userns keep-id,--user $(DOCKER_USER))
DOCKER_RUN_FLAGS ?= --rm --tty $(DOCKER_USER_OPT)

# Explicitly set the platform to what the image is expecting
DOCKER_RUN_FLAGS += --platform linux/amd64

# With --platform, podman ignores the pull policy "missing" and queries the
# registry on every run, even for an image pinned by digest. With Docker Hub
# rate limiting this adds about 30 s to every build. Hence, skip the pull if
# the image is already present.
_docker_image_exists = $(shell $(DOCKER) image exists $(DOCKER_IMAGE) && echo 1)
DOCKER_RUN_FLAGS += $(if $(_docker_is_podman),$(if $(_docker_image_exists),--pull=never))

# allow setting make args from command line like '-j'
DOCKER_MAKE_ARGS ?=

# Extract timezone name from /etc/localtime, for passing to the container. This
# avoids mounting /etc/localtime which fails for some container runtimes under
# macOS.
HOST_TIMEZONE = $(shell readlink /etc/localtime 2>/dev/null | sed 's|.*/zoneinfo/||')

# Fetch the number of jobs from the MAKEFLAGS
# With $MAKE_VERSION < 4.2, the amount of parallelism is not available in
# $MAKEFLAGS, only that parallelism is requested. So only -j, even if
# something like -j3 is specified. This can be unexpected and dangerous
# in older make so don't enable parallelism if $MAKE_VERSION < 4.2
MAKE_JOBS_NEEDS = 4.2.0
MAKE_VERSION_OK = $(call memoized,MAKE_VERSION_OK,$(call \
    version_is_greater_or_equal,$(MAKE_VERSION),$(MAKE_JOBS_NEEDS)))
DOCKER_MAKE_JOBS = $(if $(MAKE_VERSION_OK),$(filter -j%,$(MAKEFLAGS)),)
DOCKER_MAKE_ARGS += $(DOCKER_MAKE_JOBS)

# # # # # # # # # # # # # # # #
# Directory mapping functions #
# # # # # # # # # # # # # # # #
#
# This part handles mapping and mounting directories variables from the
# host system in the docker container.
#
# In the container all directories are mapped in subdirectories of
# `DOCKER_BUILD_ROOT` (`/data/riotbuild` by default).
#
#
# The RIOT directory `RIOTBASE` is mounted to `DOCKER_RIOTBASE`
# (`DOCKER_BUILD_ROOT/riotbase` by default).
#
# For other directories variables:
#
# * if the directory is contained within the `RIOT` repository,
#   the variable is mapped to a path inside `DOCKER_RIOTBASE` in the container.
#
# * if the directory is not contained in the `RIOT` repository,
#   the directory must be mounted in the container.
#   The variable and directory are mapped to a path outside `DOCKER_RIOTBASE`.
#   Some variables have hardwritten mapping directories (`RIOTCPU` for example),
#   and other have a mapping directory based on their directory name.


# Test if a directory is a subdirectory of `RIOTBASE`
#
#   dir_is_outside_riotbase <directory>
#
# $1 = directory
# Returns: a non empty value if it is True
#
# From env:
#  * RIOTBASE
#
# The terminating '/' in patsubst is important to match $1 == $(RIOTBASE)
# It also handles relative directories

define dir_is_outside_riotbase
$(filter $(abspath $1)/,$(patsubst $(RIOTBASE)/%,%,$(abspath $1)/))
endef

# Mapping of directories inside docker
#
# Return the path of directories from the host within the container
#
#   path_in_docker <directories> <map base directory|> <mapname|>
#
# $1 = directories (can be a list of relative directories)
# $2 = docker remap base directory (defaults to DOCKER_BUILD_ROOT)
# $3 = mapname (defaults to each directory name).
#      If provided $1 must only contain one directory.
# Returns: the path the directory would have in docker
#
# For each directory:
#  * if inside $(RIOTBASE), returns $(DOCKER_RIOTBASE)/<relative_path_in_riotbase>
#  * if outside $(RIOTBASE), returns <docker remapbase>/<mapname>
#
# From env:
#  * RIOTBASE
#  * DOCKER_RIOTBASE
#  * DOCKER_BUILD_ROOT

path_in_docker = $(foreach d,$1,$(strip $(call _dir_path_in_docker,$d,$2,$3)))
define _dir_path_in_docker
      $(if $(call dir_is_outside_riotbase,$1),\
        $(if $2,$2,$(DOCKER_BUILD_ROOT))/$(if $3,$3,$(notdir $(abspath $1))),\
        $(patsubst %/,%,$(patsubst $(RIOTBASE)/%,$(DOCKER_RIOTBASE)/%,$(abspath $1)/)))
endef

# Volume mapping and environment arguments
#
# Docker arguments for mapping directories:
#
# * volume mapping for each directory not in RIOT
# * remap environment variable directories to the docker ones
#
#
#   docker_volume_and_env  <path_in_docker_args|...>
#     docker_volumes_mapping and docker_environ_mapping on different lines
#
#   docker_volumes_mapping <path_in_docker_args|...>
#     Command line argument for mapping volumes, if it should be mounted
#       -v 'directory:docker_directory'
#
#   docker_environ_mapping <path_in_docker_args|...>
#     Command line argument for mapping environment variables
#       -e variable=docker_directory
#
#   docker_cmdline_mapping <path_in_docker_args|...>
#     Command line argument for mapping environment variables
#       variable=docker_directory
#
# Arguments are the same as 'path_in_docker'
# If the 'directories' variable is empty, it will not be exported to docker

# docker_volume command line arguments. Allows giving volume mount options.
# By default 'DOCKER_VOLUME_OPTIONS'. Argument option ignore the default.
DOCKER_VOLUME_OPTIONS ?= delegated
docker_volume = -v '$1:$2$(addprefix :,$(or $3,$(DOCKER_VOLUME_OPTIONS)))'

docker_volume_and_env = $(strip $(call _docker_volume_and_env,$1,$2,$3))
define _docker_volume_and_env
  $(call docker_volumes_mapping,$($1),$2,$3)
  $(call docker_environ_mapping,$1,$2,$3)
endef
docker_volumes_mapping = $(foreach d,$1,$(call _docker_volume_mapping,$d,$2,$3))
_docker_volume_mapping = $(if $1,$(if $(call dir_is_outside_riotbase,$1),$(call docker_volume,$(abspath $1),$(call path_in_docker,$1,$2,$3))))
docker_environ_mapping = $(addprefix -e ,$(call docker_cmdline_mapping,$1,$2,$3))
docker_cmdline_mapping = $(if $($1),'$1=$(call path_in_docker,$($1),$2,$3)')


# Application directory relative to either riotbase or riotproject
DOCKER_RIOTPROJECT = $(call path_in_docker,$(RIOTPROJECT),,riotproject)
DOCKER_APPDIR = $(DOCKER_RIOTPROJECT)/$(BUILDRELPATH)


# Directory mapping in docker and directories environment variable configuration
DOCKER_VOLUMES_AND_ENV += $(call docker_volume,$(RIOTBASE),$(DOCKER_RIOTBASE))
# Selective components of Cargo to ensure crates are not re-downloaded (and
# subsequently rebuilt) on every run. Not using all of ~/.cargo as ~/.cargo/bin
# would be run by Cargo and that'd be very weird.
DOCKER_VOLUMES_AND_ENV += $(call docker_volume,$(HOME)/.cargo/registry,$(DOCKER_BUILD_ROOT)/.cargo/registry)
DOCKER_VOLUMES_AND_ENV += $(call docker_volume,$(HOME)/.cargo/git,$(DOCKER_BUILD_ROOT)/.cargo/git)
DOCKER_VOLUMES_AND_ENV += -e 'TZ=$(HOST_TIMEZONE)'
DOCKER_VOLUMES_AND_ENV += -e 'RIOTBASE=$(DOCKER_RIOTBASE)'
DOCKER_VOLUMES_AND_ENV += -e 'CCACHE_BASEDIR=$(DOCKER_RIOTBASE)'

# Only export the BINDIR path if it is not the standard path.
# We have to check it this way since BINDIR is often overridden and we can not
# reliably check it's origin.
ifneq ($(BINDIR),$(BINDIRBASE)/$(BOARD))
  DOCKER_VOLUMES_AND_ENV += $(call docker_volume_and_env,BINDIR,,bindir)
endif

DOCKER_VOLUMES_AND_ENV += $(call docker_volume_and_env,BUILD_DIR,,build)

# Prevent recursive invocation of docker by explicitly disabling docker via env variable,
# overwriting potential default in application Makefile
DOCKER_VOLUMES_AND_ENV += -e 'BUILD_IN_DOCKER=0'

DOCKER_VOLUMES_AND_ENV += $(call docker_volume_and_env,RIOTPROJECT,,riotproject)
DOCKER_VOLUMES_AND_ENV += $(call docker_volume_and_env,RIOTCPU,,riotcpu)
DOCKER_VOLUMES_AND_ENV += $(call docker_volume_and_env,RIOTBOARD,,riotboard)
DOCKER_VOLUMES_AND_ENV += $(call docker_volume_and_env,RIOTMAKE,,riotmake)

# GIT_CACHE_DIR is created before going into docker if the directory does not
# exist. It needs to be mounted at the *exact same absolute path* as it is
# located on the host system, as git (not git-cache-rs) is adding fully resolved
# absolute paths into the checkouts to the cache dir. If we stick with the
# default dir (~/.gitcache or /data/riotbuild/.gitcache in case of docker),
# building on host can (if switching between branches with different versions
# of packages) fail with errors such as:
#
#   error: unable to normalize alternate object path: /data/riotbuild/.gitcache/github.com/mpaland/printf.git/objects
GIT_CACHE_DIR ?= $(HOME)/.gitcache
GIT_CACHE_DIR := $(abspath $(GIT_CACHE_DIR))
DOCKER_VOLUMES_AND_ENV += $(call docker_volume,$(GIT_CACHE_DIR),$(GIT_CACHE_DIR))
DOCKER_VOLUMES_AND_ENV += -e 'GIT_CACHE_DIR=$(GIT_CACHE_DIR)'

# Remap external module directories.
#
# This remaps directories from EXTERNAL_MODULE_DIRS to subdirectories of
# $(DOCKER_BUILD_ROOT)/external
#
# Remapped directories must all have different basenames
#
# Limitation: If a directory is inside RIOTPROJECT and not in RIOT it is
# remapped anyway instead of loading from inside RIOTPROJECT.
#
# As EXTERNAL_MODULE_DIRS should ignore the 'Makefile' configuration, they must
# be set using command line variable settings to not be modified within docker.
DOCKER_VOLUMES_AND_ENV += $(call docker_volumes_mapping,$(EXTERNAL_MODULE_DIRS),$(DOCKER_BUILD_ROOT)/external,)
DOCKER_OVERRIDE_CMDLINE += $(call docker_cmdline_mapping,EXTERNAL_MODULE_DIRS,$(DOCKER_BUILD_ROOT)/external,)

# Remap 'EXTERNAL_BOARD_DIRS' if they are external
DOCKER_VOLUMES_AND_ENV += $(call docker_volumes_mapping,$(EXTERNAL_BOARD_DIRS),$(DOCKER_BUILD_ROOT)/external,)
# Value is overridden from command line if it is not the default value
# This allows handling even if the value is set in the 'Makefile'.
DOCKER_OVERRIDE_CMDLINE += $(call docker_cmdline_mapping,EXTERNAL_BOARD_DIRS,$(DOCKER_BUILD_ROOT)/external,)

# External module directories sanity check:
#
# Detect if there are remapped directories with the same name as it is not handled.
# Having EXTERNAL_MODULE_DIRS = /path/to/dir/name \
#                               /another/directory/also/called/name
# would lead to both being mapped to '$(DOCKER_BUILD_ROOT)/external/name'
_mounted_dirs = $(foreach d,$(EXTERNAL_MODULE_DIRS),$(if $(call dir_is_outside_riotbase,$(d)),$(d)))
ifneq ($(words $(sort $(notdir $(_mounted_dirs)))),$(words $(sort $(_mounted_dirs))))
  ifeq (1, $(BUILD_IN_DOCKER))
    $(warning Mounted EXTERNAL_MODULE_DIRS: $(_mounted_dirs))
    $(error Mapping EXTERNAL_MODULE_DIRS in docker is not supported for directories with the same name)
  endif
endif

# Handle worktree by mounting the git common dir in the same location
_is_git_worktree = $(shell grep '^gitdir: ' $(RIOTBASE)/.git 2>/dev/null)
GIT_WORKTREE_COMMONDIR = $(abspath $(shell git rev-parse --git-common-dir))
DOCKER_VOLUMES_AND_ENV += $(if $(_is_git_worktree),$(call docker_volume,$(GIT_WORKTREE_COMMONDIR),$(GIT_WORKTREE_COMMONDIR)))

# Run a make command in a docker container
#   $1: make targets to run in docker
#   $2: docker image to use
#   $3: additional docker flags for specific targets
#   $4: additional make args like '-j'
docker_run_make = \
	$(DOCKER) run $(DOCKER_RUN_FLAGS) \
	$(DOCKER_VOLUMES_AND_ENV) \
	$(DOCKER_ENVIRONMENT_CMDLINE) \
	$3 \
	-w '$(DOCKER_APPDIR)' '$2' \
	$(MAKE) $(DOCKER_OVERRIDE_CMDLINE) $4 $1

# create cargo folders
# This prevents cargo inside docker from creating them with root permissions
# (should they not exist), and also from re-building everything every time
# because the .cargo inside is as ephemeral as the build container.
DEPS_FOR_RUNNING_DOCKER += $(HOME)/.cargo/git
DEPS_FOR_RUNNING_DOCKER += $(HOME)/.cargo/registry
DEPS_FOR_RUNNING_DOCKER += $(GIT_CACHE_DIR)

$(HOME)/.cargo/git:
	$(Q)mkdir -p $@

$(HOME)/.cargo/registry:
	$(Q)mkdir -p $@

$(GIT_CACHE_DIR):
	$(Q)mkdir -p $@

# This will execute `make $(DOCKER_MAKECMDGOALS)` inside a Docker container.
# We do not push the regular $(MAKECMDGOALS) to the container's make command in
# order to only perform building inside the container and defer executing any
# extra commands such as flashing or debugging until after leaving the
# container.
# The `flash`, `term`, `debugserver` etc. targets usually require access to
# hardware which may not be reachable from inside the container.
#
# The image type that will be used for the build is determined automatically
# based on the input given through `DOCKER_IMAGE_VARIANT`, the `CPU_ARCH` and
# the `USEMODULE`s selected.
# Tinybuild is the default choice, smallbuild is selected when C++ or Rust are
# used and the legacy riotbuild is the fallback for anything not covered by
# the former two.
#
# REMOVE WHEN FIXED: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=119953
# The upstream g++ currently does not support MSP430, so we fallback to
# riotbuild if C++ is used.
..in-docker-container: $(DEPS_FOR_RUNNING_DOCKER)
	@mkdir -p $(HOME)/.cargo/git
	@mkdir -p $(HOME)/.cargo/registry
	@DOCKER_IMAGE_VARIANT=$$( \
	  if [ "$(DOCKER_IMAGE_VARIANT)" != "undefined" ]; then \
      if [ "$(DOCKER_IMAGE_VARIANT)" = "riotbuild" ]; then \
        echo "riotbuild"; \
      elif [ "$(DOCKER_IMAGE_VARIANT)" = "tinybuild" ] || \
           [ "$(DOCKER_IMAGE_VARIANT)" = "smallbuild" ]; then \
        echo "$(DOCKER_IMAGE_VARIANT)"; \
      else \
        $(COLOR_ECHO) '$(COLOR_RED)Unknown Docker Image Variant \
                       "$(DOCKER_IMAGE_VARIANT)"!$(COLOR_RESET)' 1>&2; \
        echo "invalid"; \
      fi; \
    else \
	    if echo "$${USEMODULE}" | grep -q "cpp" || \
         [ -n "$${APPLICATION_RUST_MODULE:-}" ]; then \
	      echo "smallbuild"; \
	    else \
	      echo "tinybuild"; \
      fi; \
    fi; \
	); \
	if [ "$${DOCKER_IMAGE_VARIANT}" = "invalid" ]; then \
	  exit 1; \
	fi; \
	if [ "$${DOCKER_IMAGE_VARIANT}" != "riotbuild" ]; then \
	  DOCKER_IMAGE_VARIANT=$$( \
	    case "$${CPU_ARCH}" in \
	    "armv4m"|"native32"|"xtensa") \
	      echo "riotbuild"; \
	      ;; \
	    "msp430") \
	      if echo "$${USEMODULE}" | grep -q "cpp"; then \
	        echo "riotbuild"; \
	      else \
	        echo "$${DOCKER_IMAGE_VARIANT}-msp430"; \
	      fi; \
	      ;; \
	    "armv6m"|"armv7m"|"armv8m") \
	      echo "$${DOCKER_IMAGE_VARIANT}-arm"; \
	      ;; \
	    "avr8") \
	      echo "$${DOCKER_IMAGE_VARIANT}-avr"; \
	      ;; \
	    "native64") \
	      echo "$${DOCKER_IMAGE_VARIANT}-native64"; \
	      ;; \
	    "rv32") \
	      if echo "$${USEMODULE}" | grep -q "esp_riscv"; then \
	        echo "riotbuild"; \
	      else \
	        echo "$${DOCKER_IMAGE_VARIANT}-risc-v"; \
	      fi \
	      ;; \
	    *) \
	      echo "riotbuild"; \
	      ;; \
	    esac; \
	  ); \
	fi; \
	if [ -z "$${DOCKER_IMAGE:-}" ]; then \
	  DOCKER_IMAGE=$$(echo "$(DOCKER_PULL_IDENTIFIER)" | sed "s|DOCKER_IMAGE_VARIANT|$${DOCKER_IMAGE_VARIANT}|"); \
	else \
	  DOCKER_IMAGE=$(DOCKER_IMAGE); \
  fi; \
	$(COLOR_ECHO) '$(COLOR_GREEN)Launching build container using image "'$${DOCKER_IMAGE}'".$(COLOR_RESET)'; \
	$(call docker_run_make,$(DOCKER_MAKECMDGOALS),'$${DOCKER_IMAGE}',,$(DOCKER_MAKE_ARGS))
