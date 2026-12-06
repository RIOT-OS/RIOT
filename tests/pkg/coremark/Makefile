include ../Makefile.pkg_common

USEPKG += coremark

# printf with floating point needs some more stack
CFLAGS += -DTHREAD_STACKSIZE_MAIN=\(THREAD_STACKSIZE_LARGE\)

# pass optional benchmark specific optimization flags into the build container
DOCKER_ENV_VARS += COREMARK_CFLAGS_OPT

include $(RIOTBASE)/Makefile.include
