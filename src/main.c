#include "container.h"
#include "minidock.h"
#include "util.h"
#include <stdio.h>
#include <string.h>

static void usage(const char *prog) {
    fprintf(stderr,
        "minidock " MINIDOCK_VERSION "\n"
        "usage:\n"
        "  %s run <cmd> [args...]   run in fresh namespaces\n"
        "  %s --version\n"
        "  %s -h | --help\n",
        prog, prog, prog);
}

int main(int argc, char *argv[], char *envp[]) {
    if (argc < 2) { usage(argv[0]); return 1; }

    const char *cmd = argv[1];

    if (!strcmp(cmd, "-h") || !strcmp(cmd, "--help")) {
        usage(argv[0]); return 0;
    }
    if (!strcmp(cmd, "-v") || !strcmp(cmd, "--version")) {
        printf("minidock %s\n", MINIDOCK_VERSION); return 0;
    }
    if (!strcmp(cmd, "run")) {
        if (argc < 3) die("run: missing command");

        container_config cfg = {
            .argv     = &argv[2],
            .envp     = envp,
            .hostname = "minidock",
        };
        return container_run(&cfg);
    }

    die("unknown command: %s", cmd);
}
