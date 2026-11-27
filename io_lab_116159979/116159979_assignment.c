#define _POSIX_C_SOURCE 200809L

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>

/* Fixed for this assignment. */
static const off_t SEEK_START = 6;
static const off_t SEEK_STEP = 1;
static const off_t SEEK_BACK = 0;
static const size_t READ_BLOCK = 4;
static const off_t SEEK_SPAN = 2;

#define OUTPUT_FILE "output.txt"

/* NULL during setup. "child" or "parent" once that process runs the stages. */
static const char *trace_who = NULL;

static void fail(const char *message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

/* Print the call before performing it, including when the call fails. */
static void show_call(const char *fmt, ...)
{
    va_list args;

    if (trace_who != NULL)
        fprintf(stderr, "%s: ", trace_who);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
    fflush(stderr);
}

static unsigned char read_byte(int fd, const char *which)
{
    unsigned char byte;

    show_call("read(%s, 1)", which);
    ssize_t count = read(fd, &byte, 1);

    if (count == -1)
        fail("read");
    if (count != 1) {
        fprintf(stderr, "Unexpected end of input\n");
        exit(EXIT_FAILURE);
    }
    return byte;
}

static void write_bytes(int fd, const unsigned char *bytes, size_t count,
                        const char *which)
{
    while (count > 0) {
        show_call("write(%s, %zu)", which, count);
        ssize_t written = write(fd, bytes, count);
        if (written == -1)
            fail("write");
        if (written == 0) {
            fprintf(stderr, "write made no progress\n");
            exit(EXIT_FAILURE);
        }
        bytes += written;
        count -= (size_t)written;
    }
}

static void seek_by(int fd, off_t distance, const char *which)
{
    show_call("lseek(%s, %lld, SEEK_CUR)", which, (long long)distance);
    if (lseek(fd, distance, SEEK_CUR) == (off_t)-1)
        fail("lseek");
}

/* Each process performs these three stages, in this order. */
static void run_stages(int fd1, int fd2, int fd3, int output_fd)
{
    unsigned char byte;
    unsigned char skipped[READ_BLOCK];

    /* Stage 1: seek, then read. */
    seek_by(fd1, SEEK_START, "fd1");
    byte = read_byte(fd1, "fd1");
    write_bytes(output_fd, &byte, 1, "output");

    /* Stage 2: seek, then read. */
    seek_by(fd2, SEEK_STEP, "fd2");
    byte = read_byte(fd2, "fd2");
    write_bytes(output_fd, &byte, 1, "output");

    /* Seek again, then consume a block through fd1. The block is not written. */
    seek_by(fd2, SEEK_BACK, "fd2");
    show_call("read(fd1, %zu)", READ_BLOCK);
    ssize_t count = read(fd1, skipped, READ_BLOCK);
    if (count == -1)
        fail("read block");
    if (count != (ssize_t)READ_BLOCK) {
        fprintf(stderr, "Unexpected end of input while reading block\n");
        exit(EXIT_FAILURE);
    }

    /* Move the independently opened input before stage 3. */
    seek_by(fd3, SEEK_SPAN, "fd3");

    /* Stage 3: read input, write output, then reread output. */
    byte = read_byte(fd3, "fd3");
    write_bytes(output_fd, &byte, 1, "output");
    seek_by(output_fd, -1, "output");
    if (read_byte(output_fd, "output") != byte) {
        fprintf(stderr, "Output reread did not match the written byte\n");
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char **argv)
{
    int fd1, fd2, fd3, output_fd;
    int status;
    pid_t child;

    if (argc != 2) {
        fprintf(stderr, "Usage: %s INPUT_FILE\n", argv[0]);
        return EXIT_FAILURE;
    }

    show_call("fd1 = open(\"%s\", O_RDONLY)", argv[1]);
    fd1 = open(argv[1], O_RDONLY);
    if (fd1 == -1)
        fail("open fd1");

    show_call("fd2 = dup2(fd1, 10)");
    fd2 = dup2(fd1, 10);
    if (fd2 == -1)
        fail("dup2");

    show_call("fd3 = open(\"%s\", O_RDONLY)", argv[1]);
    fd3 = open(argv[1], O_RDONLY);
    if (fd3 == -1)
        fail("open fd3");

    /* Check file identity before truncating so the input stays unchanged. */
    show_call("output = open(\"%s\", O_RDWR|O_CREAT)", OUTPUT_FILE);
    output_fd = open(OUTPUT_FILE, O_RDWR | O_CREAT, 0644);
    if (output_fd == -1)
        fail("open output");

    struct stat input_info, output_info;
    if (fstat(fd1, &input_info) == -1 || fstat(output_fd, &output_info) == -1)
        fail("fstat");
    if (input_info.st_dev == output_info.st_dev &&
        input_info.st_ino == output_info.st_ino) {
        fprintf(stderr, "Input and output must be different files\n");
        close(output_fd);
        return EXIT_FAILURE;
    }
    if (ftruncate(output_fd, 0) == -1)
        fail("truncate output");

    show_call("fork()");
    child = fork();
    if (child == -1)
        fail("fork");

    if (child == 0) {
        trace_who = "child";
        run_stages(fd1, fd2, fd3, output_fd);
        _exit(EXIT_SUCCESS);
    }

    if (waitpid(child, &status, 0) == -1)
        fail("waitpid");
    if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS)
        return EXIT_FAILURE;

    trace_who = "parent";
    run_stages(fd1, fd2, fd3, output_fd);

    if (close(output_fd) == -1)
        fail("close output");
    close(fd3);
    close(fd2);
    if (fd1 != fd2)
        close(fd1);
    return EXIT_SUCCESS;
}
