#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/inotify.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>

#define CONTRACT_FILE "contract.txt"
#define WORK_LOG      "work.log"
#define CONTRACT_CONTENT "\"A promise to keep going, even when unseen.\""

static char base_dir[512];

static void get_timestamp(char *buf, size_t len)
{
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", t);
}

static void append_log(const char *msg)
{
    char path[600];
    snprintf(path, sizeof(path), "%s/%s", base_dir, WORK_LOG);
    FILE *f = fopen(path, "a");
    if (!f) return;
    fprintf(f, "%s\n", msg);
    fclose(f);
}

static void write_contract(const char *second_line)
{
    char path[600];
    snprintf(path, sizeof(path), "%s/%s", base_dir, CONTRACT_FILE);
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "%s\n\n%s\n", CONTRACT_CONTENT, second_line);
    fclose(f);
}

static void create_contract_initial(void)
{
    char ts[32], line2[64];
    get_timestamp(ts, sizeof(ts));
    snprintf(line2, sizeof(line2), "created at: %s", ts);
    write_contract(line2);
}

static void restore_contract(void)
{
    char ts[32], line2[64];
    get_timestamp(ts, sizeof(ts));
    snprintf(line2, sizeof(line2), "restored at: %s", ts);
    write_contract(line2);
}

static int contract_is_intact(void)
{
    char path[600];
    snprintf(path, sizeof(path), "%s/%s", base_dir, CONTRACT_FILE);
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char first[256] = {0};
    fgets(first, sizeof(first), f);
    fclose(f);
    first[strcspn(first, "\n")] = '\0';
    return (strcmp(first, CONTRACT_CONTENT) == 0);
}

static volatile int running = 1;

static void handle_signal(int sig)
{
    (void)sig;
    running = 0;
}

static void daemonize(void)
{
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS); // parent keluar

    setsid();

    pid = fork();
    if (pid < 0) { perror("fork2"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS); // session leader keluar

    umask(0);
    chdir(base_dir); // tetap di direktori soal

    int fd = open("/dev/null", O_RDWR);
    if (fd >= 0) {
        dup2(fd, STDIN_FILENO);
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        if (fd > 2) close(fd);
    }
}

int main(void)
{
    getcwd(base_dir, sizeof(base_dir)); // simpan direktori awal sebelum daemonize

    daemonize();

    const char *statuses[3] = {"[awake]", "[drifting]", "[numbness]"};
    srand((unsigned)time(NULL));

    signal(SIGTERM, handle_signal);
    signal(SIGINT,  handle_signal);

    create_contract_initial();

    int ifd = inotify_init1(IN_NONBLOCK);
    if (ifd < 0) { return 1; }

    int wd = inotify_add_watch(ifd, base_dir,
                 IN_DELETE | IN_CLOSE_WRITE | IN_MOVED_FROM);
    if (wd < 0) { close(ifd); return 1; }

    char evbuf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));

    time_t last_log = 0;

    while (running) {
        time_t now = time(NULL);

        if (now - last_log >= 5) {
            const char *st = statuses[rand() % 3];
            char msg[64];
            snprintf(msg, sizeof(msg), "still working... %s", st);
            append_log(msg);
            last_log = now;
        }

        ssize_t len = read(ifd, evbuf, sizeof(evbuf));
        if (len > 0) {
            const struct inotify_event *ev;
            for (char *ptr = evbuf; ptr < evbuf + len;
                 ptr += sizeof(struct inotify_event) + ev->len) {

                ev = (const struct inotify_event *)ptr;
                if (ev->len == 0) continue;

                int is_contract = (strcmp(ev->name, CONTRACT_FILE) == 0);
                if (!is_contract) continue;

                if (ev->mask & (IN_DELETE | IN_MOVED_FROM)) {
                    sleep(1);
                    restore_contract();
                }
                if (ev->mask & IN_CLOSE_WRITE) {
                    if (!contract_is_intact()) {
                        append_log("contract violated.");
                        restore_contract();
                    }
                }
            }
        }

        usleep(200000);
    }

    append_log("We really weren't meant to be together");
    close(ifd);
    return 0;
}
