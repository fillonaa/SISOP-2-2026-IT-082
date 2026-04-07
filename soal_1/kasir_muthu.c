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

    pid = fork();
    if (pid < 0) {
        perror("fork gagal");
        exit(1);
    } else if (pid == 0) {
        execlp("mkdir", "mkdir", "brankas_kedai", NULL);
        perror("execlp mkdir gagal");
        exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }
    pid = fork();
    if (pid < 0) {
        perror("fork gagal");
        exit(1);
    } else if (pid == 0) {
        execlp("cp", "cp", "buku_hutang.csv", "brankas_kedai/", NULL);
        perror("execlp cp gagal");
        exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }
    pid = fork();
    if (pid < 0) {
        perror("fork gagal");
        exit(1);
    } else if (pid == 0) {
        execlp("bash", "bash", "-c",
               "grep \"Belum Lunas\" brankas_kedai/buku_hutang.csv > brankas_kedai/daftar_penunggak.txt",
               NULL);
        perror("execlp grep gagal");
        exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }
    pid = fork();
    if (pid < 0) {
        perror("fork gagal");
        exit(1);
    } else if (pid == 0) {
        execlp("zip", "zip", "-r", "rahasia_muthu.zip", "brankas_kedai", NULL);
        perror("execlp zip gagal");
        exit(1);
    } else {
        waitpid(pid, &status, 0);
        check_status(status);
    }

    printf("[INFO] Fuhh, selamat! Buku hutang dan daftar penagihan berhasil diamankan.\n");
    return 0;
}
