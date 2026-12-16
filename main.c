#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE *out) {
    fprintf(out, "Usage: binstrings [-n MIN_LENGTH] [--help] FILE [-o OUTPUT]\n"
                 "Extract printable ASCII runs (0x20-0x7e) and print hex offsets.\n");
}

static int emit(FILE *out, const char *text, size_t length, uint64_t offset, size_t minimum) {
    if (length < minimum) return 1;
    if (fprintf(out, "%08" PRIx64 "  ", offset) < 0 ||
        fwrite(text, 1, length, out) != length || fputc('\n', out) == EOF) return 0;
    return 1;
}

int main(int argc, char **argv) {
    size_t minimum = 4;
    const char *input_path = NULL, *output_path = NULL;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            usage(stdout); return 0;
        } else if (strcmp(argv[i], "-n") == 0) {
            char *end = NULL;
            errno = 0;
            unsigned long value = i + 1 < argc ? strtoul(argv[++i], &end, 10) : 0;
            if (errno || !end || *end || value == 0 || value > 1000000) {
                fprintf(stderr, "Invalid minimum length (expected 1..1000000).\n"); return 2;
            }
            minimum = (size_t)value;
        } else if (strcmp(argv[i], "-o") == 0) {
            if (++i >= argc || output_path) { usage(stderr); return 2; }
            output_path = argv[i];
        } else if (argv[i][0] == '-') { usage(stderr); return 2; }
        else if (input_path) { usage(stderr); return 2; }
        else input_path = argv[i];
    }
    if (!input_path) { usage(stderr); return 2; }
    if (output_path && strcmp(input_path, output_path) == 0) {
        fprintf(stderr, "Input and output paths must differ.\n"); return 2;
    }
    FILE *input = fopen(input_path, "rb");
    if (!input) { perror(input_path); return 1; }
    FILE *output = stdout;
    if (output_path) {
        output = fopen(output_path, "wbx");
        if (!output) {
            if (errno == EEXIST) fprintf(stderr, "Output already exists; refusing to overwrite: %s\n", output_path);
            else perror(output_path);
            fclose(input);
            return 1;
        }
    }

    char *run = NULL;
    size_t used = 0, capacity = 0;
    uint64_t run_offset = 0, offset = 0;
    unsigned char buffer[8192];
    bool failed = false;
    size_t count;
    while ((count = fread(buffer, 1, sizeof buffer, input)) > 0) {
        for (size_t i = 0; i < count; ++i, ++offset) {
            unsigned char byte = buffer[i];
            if (byte >= 0x20 && byte <= 0x7e) {
                if (!used) run_offset = offset;
                if (used == capacity) {
                    size_t next = capacity ? capacity * 2 : 256;
                    if (next < capacity || next > SIZE_MAX - 1) { failed = true; break; }
                    char *grown = (char *)realloc(run, next);
                    if (!grown) { failed = true; break; }
                    run = grown; capacity = next;
                }
                run[used++] = (char)byte;
            } else {
                if (!emit(output, run, used, run_offset, minimum)) { failed = true; break; }
                used = 0;
            }
        }
        if (failed) break;
    }
    if (!failed && ferror(input)) { perror("read"); failed = true; }
    if (!failed && !emit(output, run, used, run_offset, minimum)) { perror("write"); failed = true; }
    free(run);
    if (fclose(input) != 0) failed = true;
    if (output != stdout && fclose(output) != 0) failed = true;
    return failed ? 1 : 0;
}
