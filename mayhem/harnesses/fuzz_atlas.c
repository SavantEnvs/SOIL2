/* SOIL_load_OGL_texture_array_from_atlas_grid: atlas decode, grid extraction into an image array,
 * POT/reduce/invert/premultiply on the array, and the glTexImage3D upload. The API takes a filename,
 * so the input is written to a temp file. Byte 0: cols (1-16); byte 1: rows (1-16); byte 2:
 * force_channels; bytes 3-4: flags; rest: the image file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	char *path;
	unsigned int flags;
	if (size < 5 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	flags = (unsigned)(data[3] | (data[4] << 8)) & 0x3FFF;
	path = soil2_fuzz_tmpfile(data + 5, size - 5, ".img");
	if (!path) return 0;
	soil2_fuzz_release(SOIL_load_OGL_texture_array_from_atlas_grid(path, (data[0] % 16) + 1, (data[1] % 16) + 1, data[2] % 5, 0, flags));
	unlink(path);
	free(path);
	return 0;
}
