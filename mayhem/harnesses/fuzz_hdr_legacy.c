/* SOIL_load_OGL_HDR_texture: the legacy RGBE path (.hdr decoded to RGBE, then RGBdivA/RGBdivA2
 * conversions) and texture creation. Filename-only API, so the input goes to a temp file.
 * Byte 0: fake_HDR_format (0-2) and bit 7 = rescale_to_max; bytes 1-2: flags; rest: the .hdr file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	char *path;
	unsigned int flags;
	if (size < 3 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	flags = (unsigned)(data[1] | (data[2] << 8)) & 0x3FFF;
	path = soil2_fuzz_tmpfile(data + 3, size - 3, ".hdr");
	if (!path) return 0;
	soil2_fuzz_release(SOIL_load_OGL_HDR_texture(path, (data[0] & 0x7F) % 3, data[0] >> 7, 0, flags));
	unlink(path);
	free(path);
	return 0;
}
