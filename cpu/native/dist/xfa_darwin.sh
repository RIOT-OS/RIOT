#!/bin/sh
#
# SPDX-FileCopyrightText: 2026 crasbe <crasbe@gmail.com>
# SPDX-License-Identifier: LGPL-2.1-only
#
# Cross file array support for Darwin, see core/lib/include/xfa.h
#
# usage: [NM=nm] xfa_darwin.sh ORDER_FILE FLAGS_FILE OBJECT...
#
# Writes the symbols of all XFA elements to ORDER_FILE in the order they need to have.
# Writes the required linker flags to FLAGS_FILE (to be passed as @FLAGS_FILE):
# - use ORDER_FILE
# - the start symbol of each XFA is an alias of its first element
# - merge the numbered sections used with clang

order_file=$1
flags_file=$2
shift 2

# Run nm without its message about object files that have no symbols, which is
# "no name list" or "no symbols" depending on the version. Keep all other errors.
list_symbols() {
    {
        "${NM:-nm}" -o -n -m "$@" 2>&1 >&3 | grep -v -E ': no (name list|symbols)$' >&2
    } 3>&1
}

# Print a line for each label and each element in the output of nm:
#
#     <object> <position> label <label>
#     <object> <position> symbol <symbol> <section>
#
# The position is the number at the end of the section name for clang and the
# address for GCC. So a label always comes right before its element once sorted.
list_labels_and_symbols() {
    # input: <object>: <address> (<segment>,<section>) [non-]external [<flags>] <symbol>
    # shellcheck disable=SC2016 # the dollar signs are part of the labels
    sed -n -E \
        -e 's/^(.*): [0-9a-f]+ \(__TEXT,__xfa_meta\) .*(___xfa\$.*\$([0-9]+))$/\1 \3 label \2/p' \
        -e 's/^(.*): ([0-9a-f]+) \(__DATA,__(ro)?xfa\) .*(___xfa\$.*)$/\1 \2 label \4/p' \
        -e 's/^(.*): [0-9a-f]+ \(__DATA,(__(ro)?xfa_([0-9]+))\) external (.* )?([^ ]+)$/\1 \4 symbol \6 \2/p' \
        -e 's/^(.*): ([0-9a-f]+) \(__DATA,(__(ro)?xfa)\) external (.* )?([^ ]+)$/\1 \2 symbol \6 \3/p'
}

# Combine each label with the element following it: <xfa>$<prio> <symbol> <section>
join_labels_and_symbols() {
    while read -r _object _position type name section; do
        if [ "$type" = label ]; then
            # ___xfa$<xfa>$<prio>$<counter>
            label=${name#___xfa\$}
            label=${label%\$*}
        else
            echo "$label $name $section"
        fi
    done
}

# The start of each XFA is an alias of its first element
print_alias_flags() {
    last_xfa=
    while read -r label symbol _section; do
        xfa=${label%\$*}
        if [ "$xfa" != "$last_xfa" ]; then
            echo "-Wl,-alias,$symbol,_$xfa"
        fi
        last_xfa=$xfa
    done
}

# Merge __xfa_<number> into __xfa and __roxfa_<number> into __roxfa
print_rename_flags() {
    cut -d ' ' -f 3 | grep '_[0-9]' | sort -u | while read -r section; do
        echo "-Wl,-rename_section,__DATA,$section,__DATA,${section%_*}"
    done
}

# use the same order on all hosts
export LC_ALL=C

elements=$(list_symbols "$@" |
           list_labels_and_symbols | sort | join_labels_and_symbols | sort)

echo "$elements" | cut -d ' ' -f 2 > "$order_file"
{
    echo "\"-Wl,-order_file,$order_file\""
    echo "$elements" | print_alias_flags
    echo "$elements" | print_rename_flags
} > "$flags_file"
