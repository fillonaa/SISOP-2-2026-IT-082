# SISOP-2-2026-IT-082

| Nama | NRP |
|------|-----|
| Fiorellin Ilona | 5027251082 |

---

## Soal 1 - Kasbon Warga Kampung Durian Runtuh

### Deskripsi Soal

Uncle Muthu meminta Upin dan Ipin membuat program C bernama `kasir_muthu.c` yang mengamankan dan mengarsipkan data hutang secara otomatis menggunakan **Sequential Process** (berurutan) dengan kombinasi `fork()`, fungsi `exec()`, dan `waitpid()`.

Program harus:
1. Membuat folder `brankas_kedai` menggunakan perintah `mkdir`
2. Menyalin file `buku_hutang.csv` ke dalam folder tersebut menggunakan `cp`
3. Mencari semua data pelanggan berstatus **"Belum Lunas"** menggunakan `grep` lalu menyimpannya ke file `daftar_penunggak.txt` di dalam `brankas_kedai`
4. Mengarsipkan folder `brankas_kedai` menjadi file zip bernama `rahasia_muthu.zip` menggunakan `zip`

> **Keterangan tambahan:** Setiap proses harus menunggu proses sebelumnya selesai (sequential). Penggunaan `system()` dilarang, harus menggunakan `fork()` + `exec()`.

---

### Penyelesaian

**File:** `kasir_muthu.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

void check_status(int status) {
    if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
        printf("[ERROR] Aiyaa! Proses gagal, file atau folder tidak ditemukan.\n");
        exit(1);
    } else if (!WIFEXITED(status)) {
        printf("[ERROR] Aiyaa! Proses gagal, file atau folder tidak ditemukan.\n");
        exit(1);
    }
}

int main() {
    pid_t pid;
    int status;

    // Proses 1: mkdir brankas_kedai
    pid = fork();
    if (pid < 0) { perror("fork gagal"); exit(1); }
    else if (pid == 0) {
        execlp("mkdir", "mkdir", "brankas_kedai", NULL);
        perror("execlp mkdir gagal"); exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }

    // Proses 2: cp buku_hutang.csv brankas_kedai/
    pid = fork();
    if (pid < 0) { perror("fork gagal"); exit(1); }
    else if (pid == 0) {
        execlp("cp", "cp", "buku_hutang.csv", "brankas_kedai/", NULL);
        perror("execlp cp gagal"); exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }

    // Proses 3: grep "Belum Lunas" -> daftar_penunggak.txt
    pid = fork();
    if (pid < 0) { perror("fork gagal"); exit(1); }
    else if (pid == 0) {
        execlp("bash", "bash", "-c",
            "grep \"Belum Lunas\" brankas_kedai/buku_hutang.csv > brankas_kedai/daftar_penunggak.txt",
            NULL);
        perror("execlp grep gagal"); exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }

    // Proses 4: zip -r rahasia_muthu.zip brankas_kedai
    pid = fork();
    if (pid < 0) { perror("fork gagal"); exit(1); }
    else if (pid == 0) {
        execlp("zip", "zip", "-r", "rahasia_muthu.zip", "brankas_kedai", NULL);
        perror("execlp zip gagal"); exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }

    printf("[INFO] Fuhh, selamat! Buku hutang dan daftar penagihan berhasil diamankan.\n");
    return 0;
}
```

---

### Penjelasan Kode

#### Fungsi `check_status(int status)`

Fungsi ini digunakan untuk memvalidasi hasil eksekusi setiap child process setelah `waitpid()` selesai.

- `WIFEXITED(status)` — mengecek apakah proses anak keluar secara normal (bukan karena sinyal).
- `WEXITSTATUS(status)` — mengambil exit code dari proses anak. Jika tidak 0, berarti terjadi error.
- Jika proses tidak exit normal (`!WIFEXITED`), berarti proses dihentikan paksa (misalnya oleh sinyal), dan dianggap gagal.
- Jika terjadi error, program langsung mencetak pesan error dan memanggil `exit(1)` untuk menghentikan seluruh program.

#### Alur Main — Sequential Process

Setiap tugas dijalankan dalam pola yang sama dan **berurutan**:

```
fork() → child: exec() → parent: waitpid() → check_status()
```

1. **`fork()`** — membuat child process baru. Mengembalikan 0 di child, PID child di parent, dan -1 jika gagal.
2. **`execlp()`** — mengganti image proses child dengan program eksternal (`mkdir`, `cp`, `bash`, `zip`). Jika `execlp` sukses, baris setelahnya tidak pernah dieksekusi.
3. **`waitpid(pid, &status, 0)`** — parent menunggu child dengan PID tertentu selesai sebelum melanjutkan ke proses berikutnya. Ini yang membuat alurnya **sequential**.
4. **`check_status(status)`** — validasi hasil setelah child selesai.

#### `bash -c` untuk grep

Perintah `grep "Belum Lunas" file > output.txt` mengandung **pipe/redirection** (`>`), yang merupakan fitur shell. `execlp` tidak mengerti sintaks shell secara langsung, sehingga kita memanggil `bash -c "..."` agar shell yang menginterpretasikan redirection tersebut.



---

## Soal 2 - The world never stops, even when you feel tired.

### Deskripsi Soal

Membuat program C bernama `contract_daemon.c` yang berjalan sebagai **daemon process** dan memantau file `contract.txt` menggunakan `inotify`.

Spesifikasi program:
1. Saat pertama berjalan, program membuat file `contract.txt` berisi:
   ```
   "A promise to keep going, even when unseen."

   created at: <timestamp>
   ```
2. Daemon harus menulis log `"still working..."` ke `work.log` setiap 5 detik, dengan status random: `[awake]`, `[drifting]`, atau `[numbness]`
3. Jika `contract.txt` **dihapus**, file harus dikembalikan dalam waktu 1–2 detik, dengan baris kedua diubah menjadi `restored at: <timestamp>`
4. Jika `contract.txt` **diubah** isinya (baris pertama tidak lagi sesuai), program menulis `"contract violated."` ke `work.log` lalu merestore file
5. Ketika daemon dihentikan, tulis `"We really weren't meant to be together"` ke `work.log`

> Tidak boleh menambahkan file secara manual.

---

### Penyelesaian

**File:** `contract_daemon.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/inotify.h>
#include <fcntl.h>
#include <errno.h>

#define CONTRACT_FILE "contract.txt"
#define WORK_LOG      "work.log"
#define CONTRACT_CONTENT "\"A promise to keep going, even when unseen.\""

static void get_timestamp(char *buf, size_t len) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", t);
}

static void append_log(const char *msg) {
    FILE *f = fopen(WORK_LOG, "a");
    if (!f) return;
    fprintf(f, "%s\n", msg);
    fclose(f);
}

static void write_contract(const char *second_line) {
    FILE *f = fopen(CONTRACT_FILE, "w");
    if (!f) return;
    fprintf(f, "%s\n\n%s\n", CONTRACT_CONTENT, second_line);
    fclose(f);
}

static void create_contract_initial(void) {
    char ts[32], line2[64];
    get_timestamp(ts, sizeof(ts));
    snprintf(line2, sizeof(line2), "created at: %s", ts);
    write_contract(line2);
}

static void restore_contract(void) {
    char ts[32], line2[64];
    get_timestamp(ts, sizeof(ts));
    snprintf(line2, sizeof(line2), "restored at: %s", ts);
    write_contract(line2);
}

static int contract_is_intact(void) {
    FILE *f = fopen(CONTRACT_FILE, "r");
    if (!f) return 0;
    char first[256] = {0};
    fgets(first, sizeof(first), f);
    fclose(f);
    first[strcspn(first, "\n")] = '\0';
    return (strcmp(first, CONTRACT_CONTENT) == 0);
}

static volatile int running = 1;
static void handle_signal(int sig) { (void)sig; running = 0; }

int main(void) {
    const char *statuses[3] = {"[awake]", "[drifting]", "[numbness]"};
    srand((unsigned)time(NULL));

    signal(SIGTERM, handle_signal);
    signal(SIGINT,  handle_signal);

    create_contract_initial();

    int ifd = inotify_init1(IN_NONBLOCK);
    if (ifd < 0) { perror("inotify_init1"); return 1; }

    int wd = inotify_add_watch(ifd, ".", IN_DELETE | IN_CLOSE_WRITE | IN_MOVED_FROM);
    if (wd < 0) { perror("inotify_add_watch"); close(ifd); return 1; }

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
```

---

### Penjelasan Kode

#### Konsep Daemon

Program ini **tidak** melakukan double-fork (berbeda dari daemon sejati), tapi berjalan di foreground dengan loop utama yang terus memantau. Di soal ini, "daemon" merujuk pada program yang berjalan terus-menerus di background.

#### `inotify` — Pemantau Filesystem

`inotify` adalah fitur kernel Linux untuk memantau perubahan pada file/direktori secara event-driven, tanpa perlu terus-terus membaca file (polling).

- `inotify_init1(IN_NONBLOCK)` — membuat file descriptor inotify dalam mode non-blocking, sehingga `read()` tidak akan memblokir program jika tidak ada event.
- `inotify_add_watch(ifd, ".", IN_DELETE | IN_CLOSE_WRITE | IN_MOVED_FROM)` — memantau direktori saat ini (`.`) untuk event:
  - `IN_DELETE` — file dihapus
  - `IN_CLOSE_WRITE` — file yang dibuka untuk ditulis kemudian ditutup (artinya sudah selesai ditulis)
  - `IN_MOVED_FROM` — file dipindahkan keluar dari direktori

#### Loop Utama

Setiap iterasi loop melakukan dua hal:

1. **Cek waktu logging** — jika sudah 5 detik sejak log terakhir, tulis `"still working... [status]"` ke `work.log`. Status dipilih secara acak dari 3 pilihan menggunakan `rand() % 3`.

2. **Baca event inotify** — `read(ifd, evbuf, sizeof(evbuf))` mengambil semua event yang tersedia. Jika tidak ada event, langsung lanjut (non-blocking). Jika ada event, iterasi setiap `inotify_event` dan cek apakah file yang terlibat adalah `contract.txt`.

#### Penanganan Event

- **DELETE / MOVED_FROM** → `sleep(1)` lalu `restore_contract()`. Sleep 1 detik memastikan restore terjadi dalam rentang 1–2 detik seperti yang diminta soal.
- **CLOSE_WRITE** → cek isi file dengan `contract_is_intact()`. Jika baris pertama tidak sesuai dengan `CONTRACT_CONTENT`, log `"contract violated."` lalu restore.

#### Signal Handler

`SIGTERM` dan `SIGINT` di-handle oleh `handle_signal()` yang mengubah flag `running = 0`. Ini membuat loop utama keluar dengan bersih, lalu menulis log penutup `"We really weren't meant to be together"` sebelum program benar-benar berhenti.



---

## Soal 3 - One letter for destiny

### Deskripsi Soal

Membuat program C bernama `angel.c` yang berjalan sebagai **daemon sejati** dan secara periodik menulis surat cinta ke file `LoveLetter.txt`, lalu meng-encode isinya dengan **Base64**.

Spesifikasi:
1. Program berjalan sebagai daemon (nama proses berubah menjadi `"maya"`)
2. Fitur `secret` — setiap 10 detik, tulis kalimat cinta acak ke `LoveLetter.txt`
3. Fitur `surprise` — setelah `secret`, encode isi `LoveLetter.txt` dengan Base64
4. Program menyediakan command: `./angel -daemon`, `./angel -decrypt`, `./angel -kill`
5. Setiap aktivitas dicatat ke `ethereal.log` dengan format: `[DD:MM:YYYY]-[HH:MM:SS]_nama_STATUS`
6. Fitur `-decrypt` untuk mendekripsi `LoveLetter.txt` yang sudah di-encode
7. Fitur `-kill` untuk menghentikan daemon

---

### Penyelesaian

**File:** `angel.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#define SURAT_CINTA "LoveLetter.txt"
#define ETERAL      "ethereal.log"
#define ANGEL_PID   "/tmp/angel_maya.pid"
#define NAMA_PROSES "maya"

static char base_dir[512];

static const char *sentences[] = {
    "aku akan fokus pada diriku sendiri",
    "aku mencintaimu dari sekarang hingga selamanya",
    "aku akan menjauh darimu, hingga takdir mempertemukan kita di versi kita yang terbaik.",
    "kalau aku dilahirkan kembali, aku tetap akan terus menyayangimu"
};
#define N_SENTENCES (int)(sizeof(sentences)/sizeof(sentences[0]))

// --- Utilitas ---

static void full_path(char *out, size_t sz, const char *filename) {
    snprintf(out, sz, "%s/%s", base_dir, filename);
}

static void write_log(const char *process_name, const char *status) {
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

// --- Base64 ---

static const char b64_table[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static char *base64_encode(const unsigned char *in, size_t in_len) {
    size_t out_len = 4 * ((in_len + 2) / 3) + 1;
    char *out = malloc(out_len);
    if (!out) return NULL;
    size_t j = 0;
    for (size_t i = 0; i < in_len; i += 3) {
        unsigned int b0 = in[i];
        unsigned int b1 = (i+1 < in_len) ? in[i+1] : 0;
        unsigned int b2 = (i+2 < in_len) ? in[i+2] : 0;
        out[j++] = b64_table[(b0 >> 2) & 0x3F];
        out[j++] = b64_table[((b0 & 0x3) << 4) | ((b1 >> 4) & 0xF)];
        out[j++] = (i+1 < in_len) ? b64_table[((b1 & 0xF) << 2) | ((b2 >> 6) & 0x3)] : '=';
        out[j++] = (i+2 < in_len) ? b64_table[b2 & 0x3F] : '=';
    }
    out[j] = '\0';
    return out;
}

static int b64_val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static unsigned char *base64_decode(const char *in, size_t in_len, size_t *out_len) {
    if (in_len % 4 != 0) return NULL;
    *out_len = in_len / 4 * 3;
    if (in[in_len-1] == '=') (*out_len)--;
    if (in[in_len-2] == '=') (*out_len)--;
    unsigned char *out = malloc(*out_len + 1);
    if (!out) return NULL;
    size_t i = 0, j = 0;
    while (i < in_len) {
        int v0 = b64_val(in[i++]), v1 = b64_val(in[i++]);
        int v2 = (in[i]=='=') ? (i++,0) : b64_val(in[i++]);
        int v3 = (in[i]=='=') ? (i++,0) : b64_val(in[i++]);
        if (v0 < 0 || v1 < 0) { free(out); return NULL; }
        unsigned int triple = ((unsigned)v0<<18)|((unsigned)v1<<12)|((unsigned)v2<<6)|(unsigned)v3;
        if (j < *out_len) out[j++] = (triple>>16)&0xFF;
        if (j < *out_len) out[j++] = (triple>>8)&0xFF;
        if (j < *out_len) out[j++] = triple&0xFF;
    }
    out[*out_len] = '\0';
    return out;
}

// --- File I/O ---

static char *read_file(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); *len = (size_t)ftell(f); rewind(f);
    char *buf = malloc(*len + 1);
    if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, *len, f); buf[*len] = '\0';
    fclose(f); return buf;
}

static int write_file(const char *path, const void *data, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fwrite(data, 1, len, f); fclose(f); return 0;
}

// --- PID Management ---

static void save_pid(void) {
    FILE *f = fopen(ANGEL_PID, "w");
    if (!f) return;
    fprintf(f, "%d\n", getpid()); fclose(f);
}

static pid_t read_pid(void) {
    FILE *f = fopen(ANGEL_PID, "r");
    if (!f) return -1;
    pid_t p = -1; fscanf(f, "%d", &p); fclose(f); return p;
}

// --- Core Features ---

static void do_secret(void) {
    write_log("secret", "RUNNING");
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    int idx = rand() % N_SENTENCES;
    char sc_path[600];
    full_path(sc_path, sizeof(sc_path), SURAT_CINTA);
    if (write_file(sc_path, sentences[idx], strlen(sentences[idx])) < 0) {
        write_log("secret", "ERROR"); return;
    }
    write_log("secret", "SUCCESS");
}

static void do_surprise(void) {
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
        free(encoded); write_log("surprise", "ERROR"); return;
    }
    free(encoded);
    write_log("surprise", "SUCCESS");
}

// --- Daemon ---

static volatile sig_atomic_t running = 1;
static void handle_sigterm(int sig) { (void)sig; running = 0; }

static void set_proc_name(char *argv0) {
    size_t len = strlen(argv0);
    strncpy(argv0, NAMA_PROSES, len);
    for (size_t i = strlen(NAMA_PROSES); i < len; i++) argv0[i] = '\0';
}

static void run_daemon(char *argv0) {
    pid_t pid = fork();
    if (pid < 0) { perror("fork"); exit(EXIT_FAILURE); }
    if (pid > 0) exit(EXIT_SUCCESS); // parent keluar

    if (setsid() < 0) { perror("setsid"); exit(EXIT_FAILURE); }

    pid = fork(); // fork kedua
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

// --- Command: decrypt & kill ---

static void do_decrypt(void) {
    write_log("decrypt", "RUNNING");
    char sc_path[600];
    full_path(sc_path, sizeof(sc_path), SURAT_CINTA);
    size_t enc_len;
    char *enc = read_file(sc_path, &enc_len);
    if (!enc) { fprintf(stderr, "Error: file %s tidak ditemukan.\n", SURAT_CINTA);
        write_log("decrypt", "ERROR"); return; }
    while (enc_len > 0 && (enc[enc_len-1]=='\n'||enc[enc_len-1]=='\r'||enc[enc_len-1]==' '))
        enc[--enc_len] = '\0';
    size_t dec_len;
    unsigned char *dec = base64_decode(enc, enc_len, &dec_len);
    free(enc);
    if (!dec) { fprintf(stderr, "Error: gagal mendekripsi.\n");
        write_log("decrypt", "ERROR"); return; }
    if (write_file(sc_path, dec, dec_len) < 0) {
        free(dec); write_log("decrypt", "ERROR"); return; }
    free(dec);
    printf("LoveLetter.txt berhasil didekripsi.\n");
    write_log("decrypt", "SUCCESS");
}

static void do_kill(void) {
    write_log("kill", "RUNNING");
    pid_t p = read_pid();
    if (p < 0) { fprintf(stderr, "Error: PID tidak ditemukan.\n");
        write_log("kill", "ERROR"); return; }
    if (kill(p, SIGTERM) < 0) { perror("kill");
        write_log("kill", "ERROR"); return; }
    printf("Proses daemon (PID=%d) berhasil dihentikan.\n", p);
    write_log("kill", "SUCCESS");
}

// --- Main ---

int main(int argc, char *argv[]) {
    getcwd(base_dir, sizeof(base_dir));
    if (argc < 2) {
        printf("Penggunaan:\n");
        printf("  ./angel -daemon  : jalankan sebagai daemon\n");
        printf("  ./angel -decrypt : decrypt LoveLetter.txt\n");
        printf("  ./angel -kill    : kill proses\n");
        return EXIT_SUCCESS;
    }
    if      (strcmp(argv[1], "-daemon")  == 0) run_daemon(argv[0]);
    else if (strcmp(argv[1], "-decrypt") == 0) do_decrypt();
    else if (strcmp(argv[1], "-kill")    == 0) do_kill();
    else {
        printf("Argumen tidak dikenal: %s\n", argv[1]);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
```

---

### Penjelasan Kode

#### Daemonisasi — Double Fork

Proses menjadi daemon sejati melalui serangkaian langkah di fungsi `run_daemon()`:

1. **Fork pertama** — parent langsung `exit()`. Child melanjutkan. Tujuannya: melepaskan program dari terminal yang memanggilnya.
2. **`setsid()`** — child menjadi pemimpin sesi baru, benar-benar terlepas dari terminal kontrolnya.
3. **Fork kedua** — ini adalah kunci agar proses tidak bisa mengakuisisi terminal baru. Session leader bisa membuka terminal; dengan fork kedua, proses yang berjalan bukan session leader lagi.
4. **`umask(0)`** — menghapus permission mask agar file yang dibuat daemon punya permission penuh sesuai yang diset program.
5. **Redirect stdin/stdout/stderr ke `/dev/null`** — daemon tidak boleh punya I/O terminal.

#### Mengubah Nama Proses (`set_proc_name`)

```c
strncpy(argv0, NAMA_PROSES, len);
```

`argv[0]` adalah pointer ke string nama proses di memory. Dengan menulis langsung ke sana, nama proses yang terlihat di `ps aux` berubah menjadi `"maya"`. Karakter sisa di-null-kan agar tidak ada karakter lama yang tersisa.

#### Base64 Encode/Decode

Base64 mengonversi binary data menjadi karakter ASCII yang aman. Cara kerjanya:

- Setiap 3 byte (24 bit) input dipecah menjadi 4 grup 6-bit.
- Tiap grup 6-bit dipetakan ke 1 karakter dari `b64_table` (64 karakter: A-Z, a-z, 0-9, +, /).
- Jika input tidak habis dibagi 3, padding `=` ditambahkan.

Decode adalah kebalikannya: setiap karakter dikembalikan ke nilai 6-bit, lalu 4 grup digabung menjadi 3 byte.

#### Fitur Secret dan Surprise (Loop Daemon)

```c
while (running) {
    do_secret();   // tulis kalimat acak ke LoveLetter.txt
    do_surprise(); // encode isi LoveLetter.txt dengan Base64
    for (int i = 0; i < 10 && running; i++) sleep(1); // tunggu ~10 detik
}
```

Loop `for` dengan `sleep(1)` digunakan agar daemon tetap responsif terhadap SIGTERM (tidak tertidur dalam satu `sleep(10)` yang panjang).

#### Manajemen PID

PID daemon disimpan ke `/tmp/angel_maya.pid` setelah daemonisasi. Fitur `-kill` membaca file ini untuk mendapatkan PID, lalu mengirim `SIGTERM`. Fitur `-decrypt` tidak membutuhkan PID karena langsung membaca file.

#### Format Log `ethereal.log`

```
[DD:MM:YYYY]-[HH:MM:SS]_namaproses_STATUS
```

Contoh:
```
[09:04:2026]-[14:32:01]_maya_RUNNING
[09:04:2026]-[14:32:01]_secret_RUNNING
[09:04:2026]-[14:32:01]_secret_SUCCESS
[09:04:2026]-[14:32:01]_surprise_RUNNING
[09:04:2026]-[14:32:01]_surprise_SUCCESS
```

Status yang mungkin: `RUNNING`, `SUCCESS`, `ERROR`.

#### Cara Penggunaan

```bash
# Kompilasi
gcc -o angel angel.c

# Jalankan sebagai daemon (nama proses jadi "maya")
./angel -daemon

# Lihat proses
ps aux | grep maya

# Dekripsi LoveLetter.txt
./angel -decrypt

# Hentikan daemon
./angel -kill
```

---

## Cara Kompilasi dan Hasil atau Outputnya

### Soal 1

```bash
gcc -o kasir_muthu kasir_muthu.c
# Pastikan buku_hutang.csv ada di direktori yang sama
./kasir_muthu
```

### Output

<img width="885" height="606" alt="Cuplikan layar 2026-04-12 190903" src="https://github.com/user-attachments/assets/fc12ec83-a685-426d-8f14-283362e1ab8b" />


### Soal 2

### Revisi
karena ./contract_daemon tidak berjalan di latar belakang maka:

### Sebelum Revisi
- Tidak ada proses daemonisasi, harus dijalankan dengan `./contract_daemon &`
- Path file menggunakan nama langsung seperti `"contract.txt"`
- inotify watch menggunakan `"."`

### Sesudah Revisi
- Ditambahkan `base_dir` untuk menyimpan direktori kerja via `getcwd()`
- Ditambahkan fungsi `daemonize()` dengan double fork + setsid + redirect ke `/dev/null`
- Semua path file dan inotify watch menggunakan `base_dir`
- Cukup dijalankan dengan `./contract_daemon` tanpa `&`

```bash
gcc -o contract_daemon contract_daemon.c
./contract_daemon
# Di terminal lain, coba hapus atau ubah contract.txt
# Ctrl+C atau kill untuk menghentikan
```

### Output

<img width="794" height="329" alt="Cuplikan layar 2026-04-12 193718" src="https://github.com/user-attachments/assets/74da5cf8-dd4b-4811-935e-340e2a2615af" />

<img width="820" height="569" alt="Cuplikan layar 2026-04-12 193901" src="https://github.com/user-attachments/assets/ecde8630-2e30-4eab-81f9-3e7aea0f5131" />

<img width="794" height="401" alt="Cuplikan layar 2026-04-12 193818" src="https://github.com/user-attachments/assets/9085c1f9-01c3-4198-8e1d-cf105a17eed1" />


### Soal 3

```bash
gcc -o angel angel.c
./angel -daemon
./angel -decrypt   # untuk membaca LoveLetter.txt
./angel -kill      # untuk menghentikan daemon
```

### Output

<img width="798" height="458" alt="Cuplikan layar 2026-04-12 192419" src="https://github.com/user-attachments/assets/ab5bc3f0-083b-42de-82d4-a590db573cde" />

## Kendala dan Solusi

### Kendala 1 - Daemonisasi `contract_daemon.c`
- Program awalnya tidak memiliki proses daemonisasi sehingga harus dijalankan dengan `./contract_daemon &`
- Solusinya Ditambahkan fungsi `daemonize()` dengan double fork + setsid + redirect ke `/dev/null` serta `base_dir` untuk menyimpan direktori kerja via `getcwd()` agar inotify watch tetap benar setelah daemon berjalan
- Hasilnya program cukup dijalankan dengan `./contract_daemon` tanpa `&`

### Kendala 2 - `LoveLetter.txt` Gagal Didekripsi
- Saat demo soal_3, `LoveLetter.txt` tidak bisa didekripsi dengan `./angel -decrypt`
- Diduga karena daemon masih berjalan sehingga file langsung di-encode kembali setelah didekripsi
- Akhirnya menjalankan `./angel -kill` terlebih dahulu sebelum `./angel -decrypt` agar daemon berhenti dan file tidak di-encode ulang
- Setelah dicoba kembali tanpa mengubah apapun, dekripsi berhasil dan output sesuai yang diharapkan
