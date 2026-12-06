#include "container.h"
#include "util.h"

#include <sched.h>
#include <signal.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/wait.h>

/* ---- child: namespace setup, then exec ---- */
static int child_main(container_config *conf,
                      unsigned int host_uid, unsigned int host_gid) {
    char buf[32];

    /* 1. user namespace — setgroups must be denied before gid_map */
    if (write_file("/proc/self/setgroups", "deny") != 0)
        warn("write setgroups: %s", strerror(errno));

    snprintf(buf, sizeof(buf), "0 %u 1\n", host_uid);
    if (write_file("/proc/self/uid_map", buf) != 0) {
        warn("write uid_map: %s", strerror(errno));
        return 1;
    }

    snprintf(buf, sizeof(buf), "0 %u 1\n", host_gid);
    if (write_file("/proc/self/gid_map", buf) != 0) {
        warn("write gid_map: %s", strerror(errno));
        return 1;
    }
    info("child: uid 0 -> %u, gid 0 -> %u", host_uid, host_gid);

    /* 2. UTS namespace */
    if (conf->hostname) {
        if (syscall(SYS_sethostname, conf->hostname,
                    strlen(conf->hostname)) < 0)
            warn("sethostname: %s", strerror(errno));
        else
            info("child: hostname -> \"%s\"", conf->hostname);
    }

    /* 3. exec the payload (never returns on success) */
    info("child: execve %s", conf->argv[0]);
    syscall(SYS_execve, conf->argv[0], conf->argv, conf->envp);
    warn("execve %s: %s", conf->argv[0], strerror(errno));
    return 127;
}

/* ---- parent: clone, wait, report ---- */
int container_run(container_config *conf) {
    unsigned int host_uid = (unsigned int)syscall(SYS_getuid);
    unsigned int host_gid = (unsigned int)syscall(SYS_getgid);

    /*
     * flags = namespace bits | SIGCHLD in the low byte.
     * Stack pointer = 0 → fork semantics (child gets a COW copy of our
     * address space and returns 0 from this same syscall()). No mmap,
     * no trampoline needed with raw SYS_clone.
     */
    int flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWUTS
              | CLONE_NEWIPC | CLONE_NEWNET | CLONE_NEWUSER
              | SIGCHLD;

    info("clone: pid|mnt|uts|ipc|net|user + SIGCHLD");
    long rc = syscall(SYS_clone, flags, 0, 0, 0, 0);
    if (rc < 0) {
        if (errno == EPERM || errno == EINVAL)
            die("clone: %s (unprivileged userns disabled? check "
                "/proc/sys/kernel/unprivileged_userns_clone)",
                strerror(errno));
        die("clone: %s", strerror(errno));
    }

    if (rc == 0) {
        /* ---- CHILD ---- */
        int code = child_main(conf, host_uid, host_gid);
        syscall(SYS_exit_group, code);
        __builtin_unreachable();
    }

    /* ---- PARENT ---- */
    pid_t pid = (pid_t)rc;
    info("parent: child pid=%d", pid);

    int  status = 0;
    long w;
    while ((w = syscall(SYS_wait4, (int)pid, &status, 0, (void *)0)) < 0
           && errno == EINTR)
        ;
    if (w < 0)
        die("wait4: %s", strerror(errno));

    if (WIFEXITED(status)) {
        int code = WEXITSTATUS(status);
        info("parent: child exit status %d", code);
        return code;
    }
    if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        info("parent: child killed by signal %d", sig);
        return 128 + sig;
    }
    info("parent: child ended abnormally (status=0x%x)", status);
    return 1;
}
