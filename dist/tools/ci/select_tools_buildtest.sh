#!/usr/bin/env bash

# SPDX-FileCopyrightText: 2026 AnnsAnn <git@annsann.eu>
# SPDX-License-Identifier: LGPL-2.1-only

# Selects host tools whose build tests should run based on files changed since
# BASE_BRANCH, reusing the filter logic from test_selection.sh.
#
# Prints a JSON array of {"name", "path"} objects for the tools-buildtest
# GitHub Actions matrix.

RIOTBASE="$(cd "$(dirname "${0}")/../../.." && pwd)"
cd "${RIOTBASE}" || exit 1

# shellcheck source=dist/tools/ci/test_selection.sh
. "${RIOTBASE}/dist/tools/ci/test_selection.sh"

if [ -z "${GITHUB_RUN_ID}" ] && [ -z "${BASE_BRANCH+x}" ]; then
    # only default to master when not running in a GitHub action
    # (so GitHub can check release branches and full push builds too)
    CI_BASE_BRANCH=${CI_BASE_BRANCH:-master}
fi

export BASE_BRANCH="${BASE_BRANCH-${CI_BASE_BRANCH}}"

# Changes to the workflow or selection logic itself trigger all tool builds.
TEST_PATHS[tools_buildtest_ci]=".github/workflows/tools-buildtest.yml"
TEST_PATHS[tools_buildtest_ci]+=" dist/tools/ci/test_selection.sh"
TEST_PATHS[tools_buildtest_ci]+=" dist/tools/ci/select_tools_buildtest.sh"

TOOLS=()

# Register a tool and any extra paths outside its directory affecting its build.
# parameters:
#   $1: tool directory relative to RIOTBASE (e.g. dist/tools/uhcpd)
#   $@: optional additional paths that should also trigger rebuilding the tool
function add_tool {
    local dir="$1"
    local name="${dir##*/}"
    TOOLS+=("${dir}")
    TEST_PATHS["${name}"]="$*"
}

# List of tools sorted alphabetically by name
add_tool dist/tools/benchmark_udp \
    core/lib/include/list.h \
    core/lib/include/kernel_defines.h \
    sys/include/test_utils/benchmark_udp.h
add_tool dist/tools/bossa-1.8 makefiles/tools/bossa-build.inc.mk pkg/pkg.mk
add_tool dist/tools/bossa-1.9 makefiles/tools/bossa-build.inc.mk pkg/pkg.mk
add_tool dist/tools/bossa-nrf52 makefiles/tools/bossa-build.inc.mk pkg/pkg.mk
add_tool cpu/kinetis/dist/calc_spi_scalers
add_tool cpu/stm32/dist/clk_conf
add_tool dist/tools/edbg pkg/pkg.mk
add_tool dist/tools/ethos
add_tool dist/tools/fixdep
add_tool dist/tools/flatc pkg/pkg.mk
add_tool dist/tools/lpc2k_pgm
add_tool dist/tools/mosquitto_rsmb pkg/pkg.mk
add_tool dist/tools/riotboot_serial sys/include/riotboot/serial.h
add_tool dist/tools/setsid pkg/pkg.mk
add_tool dist/tools/uhcpd \
    sys/net/application_layer/uhcp/uhcp.c \
    sys/include/net/uhcp.h
add_tool dist/tools/zep_dispatch \
    sys/net/link_layer/ieee802154/ieee802154.c \
    sys/include/net/ieee802154.h \
    sys/include/net/zep.h \
    sys/fmt/fmt.c \
    sys/include/fmt.h \
    sys/net/link_layer/l2util/l2util.c \
    sys/include/net/l2util.h \
    sys/libc/string.c \
    core/lib/include/list.h \
    core/lib/include/kernel_defines.h

run_all=0
# TEMP: disabled so this test commit only triggers a single tool build
# should_run tools_buildtest_ci && run_all=1

JSON_ENTRIES=()
for dir in "${TOOLS[@]}"; do
    name="${dir##*/}"
    if [ "${run_all}" -eq 1 ] || should_run "${name}"; then
        JSON_ENTRIES+=("{\"name\":\"${name}\",\"path\":\"${dir%/*}\"}")
    fi
done

IFS=','
printf '[%s]\n' "${JSON_ENTRIES[*]}"
