// SPDX-License-Identifier: MIT
#pragma once
#include <getopt.h>
#include <stdint.h>

// pkgconf accumulates 64-bit flags. musl accepts only int flags, so use
// the matched index to apply the original mask after parsing each option.
struct pkgconfcli_option {
    const char *name;
    int has_arg;
    uint64_t *flag;
    uint64_t val;
};
#define pkgconfcli_optarg optarg
#define pkgconfcli_optind optind

static inline int pkgconfcli_getopt_long_only(int argc, char *const argv[], const char *shorts,
                                             const struct pkgconfcli_option *options, int *index)
{
    int count = 0;
    while (options[count].name) count++;
    struct option table[count+1];
    for (int i=0; i<count; ++i)
        table[i] = (struct option){options[i].name, options[i].has_arg, 0, 0};
    table[count] = (struct option){0};
    int match = -1;
    int rc = getopt_long_only(argc, argv, shorts, table, &match);
    if (rc || match < 0) return rc;
    if (index) *index = match;
    if (!options[match].flag) return (int)options[match].val;
    *options[match].flag |= options[match].val;
    return 0;
}
