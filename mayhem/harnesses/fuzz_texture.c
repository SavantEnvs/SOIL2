/* SOIL_load_OGL_texture_from_memory: decode + SOIL_internal_create_OGL_texture (POT resize,
 * mipmaps, reduce-to-max, premultiply, NTSC, YCoCg, DXT compression) and, by flag, the direct
 * DDS/PVR/ETC1 paths. Bytes 0-1: SOIL_FLAG_* bits; byte 2: force_channels; rest: the image file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	unsigned char *buf;
	unsigned int flags;
	if (size < 3 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	buf = soil2_fuzz_copy(data + 3, size - 3);
	if (!buf) return 0;
	flags = (unsigned)(data[0] | (data[1] << 8)) & 0x3FFF;
	soil2_fuzz_release(SOIL_load_OGL_texture_from_memory(buf, (int)(size - 3), data[2] % 5, 0, flags));
	free(buf);
	return 0;
}
