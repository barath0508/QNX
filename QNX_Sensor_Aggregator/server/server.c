#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include "config.h"
#include "error_codes.h"
#include "server_ipc.h"

static volatile sig_atomic_t g_shutdown_flag = 0;

static void handle_signal(int signo)
{
    (void)signo;
    g_shutdown_flag = 1;
}

static void print_usage(const char *prog)
{
    printf("Usage: %s [options]\n"
           "Options:\n"
           "  -n <name>     QNX service attach name (default: %s)\n"
           "  -m <count>    Exit cleanly after processing <count> jobs (default: 0 = run forever)\n"
           "  -v            Verbose logging\n"
           "  -h            Show this help message\n",
           prog, DEFAULT_SERVER_NAME);
}

int main(int argc, char *argv[])
{
    const char *attach_name = DEFAULT_SERVER_NAME;
    uint32_t max_requests = 0U;
    bool verbose = false;
    int i;
    struct sigaction sa;
    sigset_t block_set;
    sigset_t old_set;
    server_ipc_ctx_t ctx;
    volatile int stop_flag = 0;
    int rc;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0 && (i + 1) < argc) {
            attach_name = argv[++i];
        } else if (strcmp(argv[i], "-m") == 0 && (i + 1) < argc) {
            long val = strtol(argv[++i], NULL, 10);
            if (val < 0) {
                fprintf(stderr, "[server] Invalid -m value\n");
                return EXIT_FAILURE;
            }
            max_requests = (uint32_t)val;
        } else if (strcmp(argv[i], "-v") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        } else {
            fprintf(stderr, "[server] Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    /* Install SIGINT/SIGTERM without SA_RESTART so MsgReceivev unblocks with EINTR */
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("[server] sigaction");
        return EXIT_FAILURE;
    }

    /* Block SIGINT/SIGTERM before creating worker threads so only main handles shutdown signals */
    sigemptyset(&block_set);
    sigaddset(&block_set, SIGINT);
    sigaddset(&block_set, SIGTERM);
    if (pthread_sigmask(SIG_BLOCK, &block_set, &old_set) != 0) {
        perror("[server] pthread_sigmask(SIG_BLOCK)");
        return EXIT_FAILURE;
    }

    rc = server_ipc_init(&ctx, attach_name, max_requests, verbose);

    /* Unblock signals in main thread now that thread pool threads inherited the blocked mask */
    if (pthread_sigmask(SIG_SETMASK, &old_set, NULL) != 0) {
        perror("[server] pthread_sigmask(SIG_SETMASK)");
        server_ipc_destroy(&ctx);
        return EXIT_FAILURE;
    }

    if (rc != ERR_OK) {
        fprintf(stderr, "[server] Initialization failed: %s\n",
                agg_error_to_str((agg_error_t)rc));
        return EXIT_FAILURE;
    }

    printf("[server] Waiting for client sensor batches (Ctrl+C to shut down cleanly)...\n");
    fflush(stdout);

    while (!g_shutdown_flag && !stop_flag) {
        rc = server_ipc_run(&ctx, &stop_flag);
        if (g_shutdown_flag) {
            stop_flag = 1;
            break;
        }
        if (rc != ERR_OK) {
            fprintf(stderr, "[server] IPC loop terminated with error: %s\n",
                    agg_error_to_str((agg_error_t)rc));
            break;
        }
        if (max_requests > 0U) {
            break;
        }
    }

    printf("[server] Shutting down and cleaning up resources...\n");
    server_ipc_destroy(&ctx);
    printf("[server] Clean shutdown complete.\n");
    return (rc == ERR_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}
