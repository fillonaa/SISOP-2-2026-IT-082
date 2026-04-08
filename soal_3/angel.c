#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#define SURAT_CINTA  "LoveLetter.txt"
#define ETERAL       "ethereal.log"
#define ANGEL_PID    "/tmp/angel_maya.pid"
#define NAMA_PROSES  "maya"

static char base_dir[512];

static const char *sentences[] = {
    "aku akan fokus pada diriku sendiri",
    "aku mencintaimu dari sekarang hingga selamanya",
    "aku akan menjauh darimu, hingga takdir mempertemukan kita di versi kita yang terbaik.",
    "kalau aku dilahirkan kembali, aku tetap akan terus menyayangimu"
};
#define N_SENTENCES (int)(sizeof(sentences)/sizeof(sentences[0]))

static void full_path(char *out, size_t sz, const char *filename) {
    snprintf(out, sz, "%s/%s", base_dir, filename);
}

static void write_log(const char *process_name, const char *status)
{
    char path[600];
    full_path(path, sizeof(path), ETERAL);
    FILE *f = fopen(path, "a");
    if (!f) return;
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    fprintf(f, "[%02d:%02d:%04d]-[%02d:%02d:%02d]_%s_%s\n",
            t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
            t->tm_hour, t->tm_min, t->tm_sec,
            process_name, status);
    fclose(f);
}

static const char b64_table[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static char *base64_encode(const unsigned char *in, size_t in_len)
{
    size_t out_len = 4 * ((in_len + 2) / 3) + 1;
    char *out = malloc(out_len);
    if (!out) return NULL;

    size_t j = 0;
    for (size_t i = 0; i < in_len; i += 3) {
        unsigned int b0 = in[i];
        unsigned int b1 = (i + 1 < in_len) ? in[i+1] : 0;
        unsigned int b2 = (i + 2 < in_len) ? in[i+2] : 0;

        out[j++] = b64_table[(b0 >> 2) & 0x3F];
        out[j++] = b64_table[((b0 & 0x3) << 4) | ((b1 >> 4) & 0xF)];
        out[j++] = (i + 1 < in_len) ? b64_table[((b1 & 0xF) << 2) | ((b2 >> 6) & 0x3)] : '=';
        out[j++] = (i + 2 < in_len) ? b64_table[b2 & 0x3F] : '=';
    }
    out[j] = '\0';
    return out;
}

static int b64_val(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static unsigned char *base64_decode(const char *in, size_t in_len, size_t *out_len)
{
    if (in_len % 4 != 0) return NULL;
    *out_len = in_len / 4 * 3;
    if (in[in_len - 1] == '=') (*out_len)--;
    if (in[in_len - 2] == '=') (*out_len)--;
    unsigned char *out = malloc(*out_len + 1);
    if (!out) return NULL;
    size_t i = 0, j = 0;
    while (i < in_len) {
        int v0 = b64_val(in[i++]);
        int v1 = b64_val(in[i++]);
        int v2 = (in[i] == '=') ? (i++, 0) : b64_val(in[i++]);
        int v3 = (in[i] == '=') ? (i++, 0) : b64_val(in[i++]);
        if (v0 < 0 || v1 < 0) { free(out); return NULL; }
        unsigned int triple = ((unsigned)v0 << 18) | ((unsigned)v1 << 12) |
                              ((unsigned)v2 <<  6) |  (unsigned)v3;
        if (j < *out_len) out[j++] = (triple >> 16) & 0xFF;
        if (j < *out_len) out[j++] = (triple >>  8) & 0xFF;
        if (j < *out_len) out[j++] =  triple        & 0xFF;
    }
    out[*out_len] = '\0';
    return out;
}

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *len = (size_t)ftell(f);
    rewind(f);
    char *buf = malloc(*len + 1);
    if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, *len, f);
    buf[*len] = '\0';
    fclose(f);
    return buf;
}

static int write_file(const char *path, const void *data, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fwrite(data, 1, len, f);
    fclose(f);
    return 0;
}

static void save_pid(void)
{
    FILE *f = fopen(ANGEL_PID, "w");
    if (!f) return;
    fprintf(f, "%d\n", getpid());
    fclose(f);
}

static pid_t read_pid(void)
{
    FILE *f = fopen(ANGEL_PID, "r");
    if (!f) return -1;
    pid_t p = -1;
    fscanf(f, "%d", &p);
    fclose(f);
    return p;
}

static void do_secret(void)
{
    write_log("secret", "RUNNING");
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    int idx = rand() % N_SENTENCES;

    char sc_path[600];
    full_path(sc_path, sizeof(sc_path), SURAT_CINTA);
    if (write_file(sc_path, sentences[idx], strlen(sentences[idx])) < 0) {
        write_log("secret", "ERROR");
        return;
    }
    write_log("secret", "SUCCESS");
}

static void do_surprise(void)
{
    write_log("surprise", "RUNNING");

    char sc_path[600];
    full_path(sc_path, sizeof(sc_path), SURAT_CINTA);

    size_t raw_len;
    char *raw = read_file(sc_path, &raw_len);
    if (!raw) { write_log("surprise", "ERROR"); return; }
    char *encoded = base64_encode((unsigned char *)raw, raw_len);
    free(raw);
    if (!encoded) { write_log("surprise", "ERROR"); return; }
    if (write_file(sc_path, encoded, strlen(encoded)) < 0) {
        free(encoded);
        write_log("surprise", "ERROR");
        return;
    }
    free(encoded);
    write_log("surprise", "SUCCESS");
}

static volatile sig_atomic_t running = 1;
static void handle_sigterm(int sig) { (void)sig; running = 0; }

static void set_proc_name(char *argv0)
{
    size_t len = strlen(argv0);
    strncpy(argv0, NAMA_PROSES, len);
    for (size_t i = strlen(NAMA_PROSES); i < len; i++) argv0[i] = '\0';
}

static void run_daemon(char *argv0)
{
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS);

    if (setsid() < 0) { perror("setsid"); exit(EXIT_FAILURE); }

    pid = fork();
    if (pid < 0) { perror("fork2"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS);

    umask(0);
    chdir(".");

    int fd = open("/dev/null", O_RDWR);
    if (fd >= 0) {
        dup2(fd, STDIN_FILENO);
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        if (fd > 2) close(fd);
    }

    set_proc_name(argv0);
    save_pid();
    signal(SIGTERM, handle_sigterm);
    write_log(NAMA_PROSES, "RUNNING");

    while (running) {
        do_secret();
        do_surprise();
        for (int i = 0; i < 10 && running; i++) sleep(1);
    }

    write_log(NAMA_PROSES, "SUCCESS");
    remove(ANGEL_PID);
}

static void do_decrypt(void)
{
    write_log("decrypt", "RUNNING");

    char sc_path[600];
    full_path(sc_path, sizeof(sc_path), SURAT_CINTA);

    size_t enc_len;
    char *enc = read_file(sc_path, &enc_len);
    if (!enc) {
        fprintf(stderr, "Error: file %s tidak ditemukan.\n", SURAT_CINTA);
        write_log("decrypt", "ERROR");
        return;
    }
    while (enc_len > 0 && (enc[enc_len-1] == '\n' || enc[enc_len-1] == '\r' || enc[enc_len-1] == ' '))
        enc[--enc_len] = '\0';

    size_t dec_len;
    unsigned char *dec = base64_decode(enc, enc_len, &dec_len);
    free(enc);
    if (!dec) {
        fprintf(stderr, "Error: gagal mendekripsi %s.\n", SURAT_CINTA);
        write_log("decrypt", "ERROR");
        return;
    }
    if (write_file(sc_path, dec, dec_len) < 0) {
        free(dec);
        write_log("decrypt", "ERROR");
        return;
    }
    free(dec);
    printf("LoveLetter.txt berhasil didekripsi.\n");
    write_log("decrypt", "SUCCESS");
}

static void do_kill(void)
{
    write_log("kill", "RUNNING");
    pid_t p = read_pid();
    if (p < 0) {
        fprintf(stderr, "Error: program belum berjalan atau PID tidak ditemukan.\n");
        write_log("kill", "ERROR");
        return;
    }
    if (kill(p, SIGTERM) < 0) {
        perror("kill");
        fprintf(stderr, "Error: gagal menghentikan proses (PID=%d).\n", p);
        write_log("kill", "ERROR");
        return;
    }
    printf("Proses daemon (PID=%d) berhasil dihentikan.\n", p);
    write_log("kill", "SUCCESS");
}

int main(int argc, char *argv[])
{
    getcwd(base_dir, sizeof(base_dir));

    if (argc < 2) {
        printf("Penggunaan:\n");
        printf("  ./angel -daemon   : jalankan sebagai daemon (nama proses: maya)\n");
        printf("  ./angel -decrypt  : decrypt LoveLetter.txt\n");
        printf("  ./angel -kill     : kill proses\n");
        return EXIT_SUCCESS;
    }

    if      (strcmp(argv[1], "-daemon")  == 0) run_daemon(argv[0]);
    else if (strcmp(argv[1], "-decrypt") == 0) do_decrypt();
    else if (strcmp(argv[1], "-kill")    == 0) do_kill();
    else {
        printf("Penggunaan:\n");
        printf("  ./angel -daemon   : jalankan sebagai daemon (nama proses: maya)\n");
        printf("  ./angel -decrypt  : decrypt LoveLetter.txt\n");
        printf("  ./angel -kill     : kill proses\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
