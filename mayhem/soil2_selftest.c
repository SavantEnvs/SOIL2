/* Known-answer self-test for SOIL2 (the functional oracle run by mayhem/test.sh).
 * Usage: soil2_selftest <file>...
 * For each fixture prints one line:
 *   <file> decode <w> <h> <channels> <fnv1a64 of pixels, forced to RGBA>
 *   <file> texture <id> <uploaded w> <uploaded h>
 * test.sh compares the lines against mayhem/selftest.expected. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "SOIL2.h"

extern int glstub_last_w, glstub_last_h;

static unsigned char *slurp(const char *p, int *len) {
	FILE *f = fopen(p, "rb");
	unsigned char *b;
	long n;
	if (!f) return NULL;
	fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
	b = malloc(n ? n : 1);
	if (b && fread(b, 1, n, f) != (size_t)n) { free(b); b = NULL; }
	fclose(f);
	*len = (int)n;
	return b;
}

static int ends(const char *s, const char *suf) {
	size_t a = strlen(s), b = strlen(suf);
	return a >= b && !strcmp(s + a - b, suf);
}

int main(int argc, char **argv) {
	int i;
	for (i = 1; i < argc; i++) {
		int len = 0, w = 0, h = 0, c = 0;
		unsigned char *buf = slurp(argv[i], &len), *img;
		const char *name = strrchr(argv[i], '/') ? strrchr(argv[i], '/') + 1 : argv[i];
		unsigned int tex;
		if (!buf) { printf("%s missing\n", name); continue; }
		img = SOIL_load_image_from_memory(buf, len, &w, &h, &c, SOIL_LOAD_RGBA);
		if (img) {
			uint64_t hsh = 1469598103934665603ULL;
			size_t k, n = (size_t)w * h * 4;
			for (k = 0; k < n; k++) { hsh ^= img[k]; hsh *= 1099511628211ULL; }
			printf("%s decode %d %d %d %016llx\n", name, w, h, c, (unsigned long long)hsh);
			SOIL_free_image_data(img);
		} else {
			printf("%s decode fail\n", name);
		}
		glstub_last_w = glstub_last_h = 0;
		if (ends(name, ".dds"))
			tex = SOIL_direct_load_DDS_from_memory(buf, len, 0, 0, 0);
		else if (ends(name, ".pvr"))
			tex = SOIL_direct_load_PVR_from_memory(buf, len, 0, 0, 0);
		else if (ends(name, ".pkm"))
			tex = SOIL_direct_load_PKM_from_memory(buf, len, 0, 0);
		else if (ends(name, ".astc"))
			tex = SOIL_direct_load_ASTC_from_memory(buf, len, 0, 0);
		else if (ends(name, ".hdr"))
			tex = SOIL_load_OGL_HDR_texture_f32_from_memory(buf, len, SOIL_HDR_TEXTURE_RGB32F, 0, 0);
		else
			tex = SOIL_load_OGL_texture_from_memory(buf, len, SOIL_LOAD_AUTO, 0, SOIL_FLAG_POWER_OF_TWO);
		printf("%s texture %u %d %d\n", name, tex, glstub_last_w, glstub_last_h);
		free(buf);
	}
	return 0;
}
