#ifndef MINIDOCK_CONTAINER_H
#define MINIDOCK_CONTAINER_H

typedef struct container_config{
	char **argv;
	char **envp;
	const char *hostname//rest go down from here

}container_config;

/*
 * Spawn a process in new namespaces, exec cfg->argv, wait for it.
 * Returns the child's exit code (or 128+signal).
 */
int container_run(container_config *conf);

#endif
