/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only ELF proxy for launch-policy tests. Never packaged as a game. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
int main(int argc, char **argv) {
    char *script = malloc(strlen(argv[0]) + 6);
    char **args = calloc((size_t)argc + 2, sizeof(char *));
    if (!script || !args) return 125;
    sprintf(script, "%s.stub", argv[0]);
    args[0] = "/bin/bash"; args[1] = script;
    for (int i=1; i<argc; ++i) args[i+1] = argv[i];
    execv(args[0], args); perror("test dispatcher"); return 125;
}
