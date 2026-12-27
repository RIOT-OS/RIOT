# $(call flags_for_family,<var>,<family>): the value of <var> (one of CFLAGS,
# INCLUDES, CXXINCLUDES or CXXEXFLAGS) as it would be for the compiler family
# <family> (gnu or llvm), e.g. to generate compile commands for clang while
# building with GCC.
#
# Makefile.include appends <var>_$(TOOLCHAIN_FAMILY) to <var> as one block,
# which is replaced by <var>_<family>. Module specific additions to <var> are
# kept. If a module removed parts of the block, the remaining flags of the
# block are filtered out instead.
flags_for_family = $(if $(filter $2,$(TOOLCHAIN_FAMILY)),$($1),\
  $(call _flags_replace,$(strip $($1)),$(strip $($1_$(TOOLCHAIN_FAMILY))),$(strip $($1_$2))))

# $1: flags, $2: block to replace, $3: replacement
_flags_replace = $(strip \
  $(if $(and $2,$(findstring $(space)$2$(space),$(space)$1$(space))),\
    $(subst $(space)$2$(space),$(space)$3$(space),$(space)$1$(space)),\
    $(filter-out $2,$1) $3))
