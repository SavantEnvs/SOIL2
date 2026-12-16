/* Shared helpers for the SOIL2 harnesses. */
#ifndef SOIL2_FUZZ_UTIL_H
#define SOIL2_FUZZ_UTIL_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <GL/gl.h>
#include "SOIL2.h"

/* Inputs are at most 4 MiB: SOIL2 takes the buffer length as an int. */
#define SOIL2_FUZZ_MAX_LEN (4u << 20)

/* Write data to a fresh file under $TMPDIR (default /tmp) for the filename-only APIs.
 * Returns a malloc'd path the caller unlinks and frees, or NULL. */
static char *soil2_fuzz_tmpfile(const uint8_t *data, size_t size, const char *suffix) {
	const char *dir = getenv("TMPDIR");
	char *path;
	int fd;
	size_t off = 0;
	if (!dir || !*dir) dir = "/tmp";
	path = malloc(strlen(dir) + 32 + strlen(suffix));
	if (!path) return NULL;
	sprintf(path, "%s/soil2fuzz-XXXXXX%s", dir, suffix);
	fd = mkstemps(path, (int)strlen(suffix));
	if (fd < 0) { free(path); return NULL; }
	while (off < size) {
		ssize_t w = write(fd, data + off, size - off);
		if (w <= 0) break;
		off += (size_t)w;
	}
	close(fd);
	if (off != size) { unlink(path); free(path); return NULL; }
	return path;
}

/* Copy the file part of the input into its own allocation: callers hand SOIL2 a buffer from
 * malloc/fread (suitably aligned, exact length), not a pointer into the middle of another one. */
static unsigned char *soil2_fuzz_copy(const uint8_t *data, size_t size) {
	unsigned char *b = malloc(size ? size : 1);
	if (b && size) memcpy(b, data, size);
	return b;
}

static void soil2_fuzz_release(unsigned int tex) {
	if (tex) glDeleteTextures(1, &tex);
}
#endif
