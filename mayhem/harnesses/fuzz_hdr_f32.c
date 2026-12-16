/* SOIL_load_OGL_HDR_texture_f32_from_memory and SOIL_load_OGL_HDR_cubemap_f32_from_memory: Radiance
 * .hdr float decode, option validation, f32 resize/mipmap/invert and level upload. Byte 0 bit 0:
 * texture format, bit 1: also load as a cubemap (same buffer for every face); bytes 1-2: flags;
 * rest: the .hdr file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	unsigned int flags;
	int fmt, len;
	unsigned char *b;
	if (size < 3 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	fmt = data[0] & 1;
	flags = (unsigned)(data[1] | (data[2] << 8)) & 0x3FFF;
	b = soil2_fuzz_copy(data + 3, size - 3);
	if (!b) return 0;
	len = (int)(size - 3);
	if (data[0] & 2)
		soil2_fuzz_release(SOIL_load_OGL_HDR_cubemap_f32_from_memory(b, len, b, len, b, len, b, len, b, len, b, len, fmt, 0, flags));
	else
		soil2_fuzz_release(SOIL_load_OGL_HDR_texture_f32_from_memory(b, len, fmt, 0, flags));
	free(b);
	return 0;
}
