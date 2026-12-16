/* SOIL_load_OGL_single_cubemap_from_memory (one strip image split into six faces, face-order
 * handling) and SOIL_load_OGL_cubemap_from_memory (six buffers; here the same one six times).
 * Byte 0: face-order permutation (single) or six-buffer mode; byte 1: force_channels;
 * bytes 2-3: flags; rest: the image file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	static const char faces[] = "EWUDNS";
	char order[6];
	unsigned int flags;
	int fc, len, i, sel;
	unsigned char *b;
	if (size < 4 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	fc = data[1] % 5;
	flags = (unsigned)(data[2] | (data[3] << 8)) & 0x3FFF;
	b = soil2_fuzz_copy(data + 4, size - 4);
	if (!b) return 0;
	len = (int)(size - 4);
	if (data[0] == 0xFF) {
		soil2_fuzz_release(SOIL_load_OGL_cubemap_from_memory(b, len, b, len, b, len, b, len, b, len, b, len, fc, 0, flags));
		free(b);
		return 0;
	}
	/* Rotate the canonical order by byte 0, plus one swap: a valid face_order either way. */
	sel = data[0];
	for (i = 0; i < 6; i++) order[i] = faces[(i + sel) % 6];
	{ int a = (sel >> 3) % 6, c = (sel >> 5) % 6; char t = order[a]; order[a] = order[c]; order[c] = t; }
	soil2_fuzz_release(SOIL_load_OGL_single_cubemap_from_memory(b, len, order, fc, 0, flags));
	free(b);
	return 0;
}
