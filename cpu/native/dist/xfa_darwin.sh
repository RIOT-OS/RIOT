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

order=$1
flags=$2
shift 2

# Get "<xfa>$<prio> <symbol> <section>" of each element. The label of an element is
# ___xfa$<xfa>$<prio>$<counter>. It is either followed by the element (GCC) or the
# counter is also part of the section name of the element (clang).
elements=$(${NM:-nm} -o -n -m "$@" | awk '
    function add(label, elem, sect) { split(label, l, "$"); print l[2] "$" l[3], elem, sect }
    !match($0, /\(__[A-Z]+,__(ro)?xfa[_0-9a-z]*\)/) { next }
    {
        # <object>: <address> (<segment>,<section>) ... <symbol>
        sect = substr($0, RSTART + 1, RLENGTH - 2)
        sub(/.*,/, "", sect)
        num = sect
        is_numbered = sub(/.*xfa_/, "", num)
        prefix = substr($0, 1, RSTART - 2)
        addr = prefix
        sub(/.* /, "", addr)
        object = substr(prefix, 1, length(prefix) - length(addr))
        if (object != last_object) { label = ""; last = ""; last_object = object }
        id = object num
    }
    $NF ~ /^___xfa\$/ && num == "meta" {
        split($NF, l, "$")
        labels[object l[4]] = $NF
        next
    }
    $NF ~ /^___xfa\$/ {
        # nm sorts symbols of the same address by name
        if (last != "" && addr == last_addr) { add($NF, last, sect); last = "" }
        else { label = $NF }
        next
    }
    / non-external / { next }
    is_numbered { elems[id] = $NF; sects[id] = sect; next }
    label != "" { add(label, $NF, sect); label = ""; last = ""; next }
    { last = $NF; last_addr = addr }
    END { for (id in elems) { if (id in labels) { add(labels[id], elems[id], sects[id]) } } }' |
    LC_ALL=C sort -u)

echo "$elements" | awk '{ print $2 }' > "$order"
{
    echo "\"-Wl,-order_file,$order\""
    echo "$elements" | awk '
        NF != 3 { next }
        { split($1, l, "$") }
        !(l[1] in started) { started[l[1]] = 1; print "-Wl,-alias," $2 ",_" l[1] }
        $3 ~ /_[0-9]+$/ && !($3 in merged) {
            merged[$3] = 1
            to = $3
            sub(/_[0-9]+$/, "", to)
            print "-Wl,-rename_section,__DATA," $3 ",__DATA," to
        }'
} > "$flags"
