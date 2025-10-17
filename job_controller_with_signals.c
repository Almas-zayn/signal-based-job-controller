#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

#define NUM_WORKERS 5

pid_t workers[NUM_WORKERS];
int running = 1; // Main controller loop flag

// Function prototypes
void spawn_workers();
void kill_workers();
void restart_workers();
void handle_signal(int sig);

// Worker code
void worker_process(int id)
{
    printf("Worker %d (PID %d) started.\n", id, getpid());
    while (1)
    {
        printf("Worker %d doing work...\n", id);
        sleep(3);
    }
}

void spawn_workers()
{
    for (int i = 0; i < NUM_WORKERS; i++)
    {
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork failed");
            exit(1);
        }
        if (pid == 0)
        {
            // Child process (worker)
            worker_process(i);
            exit(0);
        }
        else
        {
            // Parent
            workers[i] = pid;
        }
    }
}

// Gracefully terminate workers
void kill_workers()
{
    printf("Stopping all workers...\n");
    for (int i = 0; i < NUM_WORKERS; i++)
    {
        if (workers[i] > 0)
        {
            kill(workers[i], SIGTERM);
            waitpid(workers[i], NULL, 0);
            printf("Worker %d (PID %d) stopped.\n", i, workers[i]);
        }
    }
}

// Restart all workers
void restart_workers()
{
    printf("Restarting workers...\n");
    kill_workers();
    spawn_workers();
}

// Signal handler
void handle_signal(int sig)
{
    switch (sig)
    {
    case SIGHUP:
        printf("\n[Controller] Received SIGHUP → Restarting workers...\n");
        restart_workers();
        break;
    case SIGTERM:
    case SIGINT:
        printf("\n[Controller] Received SIGTERM/SIGINT → Stopping workers and exiting...\n");
        running = 0;
        break;
    default:
        printf("\n[Controller] Received unhandled signal %d\n", sig);
        break;
    }
}

int main()
{
    printf("[Controller] PID: %d\n", getpid());

    // Setup signal handlers
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGHUP, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    // Start workers
    spawn_workers();

    // Main supervisor loop
    while (running)
    {
        sleep(1);
    }

    kill_workers();
    printf("[Controller] Exiting cleanly.\n");
    return 0;
}
