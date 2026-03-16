#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define NUM_WORKERS  3
#define LOGS_PER_WORKER 4

static const char *sample_logs[] = {
    "user login",
    "file read",
    "db query",
    "cache miss",
};

int main(void) {
    atomic_int *counter = mmap(
        NULL,
        sizeof(atomic_int),
        PROT_READ | PROT_WRITE,
        MAP_SHARED | MAP_ANONYMOUS,
        -1, 0
    );

    if (counter == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    atomic_init(counter, 0);

    for (int i = 0; i < NUM_WORKERS; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            return 1;
        }

        if (pid == 0) {
            /* each worker enriches its log entries with a globally unique id */
            for (int j = 0; j < LOGS_PER_WORKER; j++) {
                int log_id = atomic_fetch_add(counter, 1);
                printf("[pid=%-6d log_id=%-3d] %s\n",
                       getpid(), log_id, sample_logs[j]);
            }
            exit(0);
        }
    }

    for (int i = 0; i < NUM_WORKERS; i++) {
        wait(NULL);
    }

    printf("\ntotal log entries stamped: %d\n", atomic_load(counter));

    munmap(counter, sizeof(atomic_int));
    return 0;
}
