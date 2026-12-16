/* SOIL_write_image_to_memory_quality: the PNG/JPG/TGA/BMP (stb_image_write), QOI and DDS/DXT
 * encoders, then the result is decoded back with SOIL_load_image_from_memory. Header: byte 0 image
 * type (0-5), byte 1 width-1, byte 2 height-1, byte 3 channels (1-4), byte 4 quality (0-100); the
 * rest are pixels and must hold width*height*channels bytes (the API's documented data contract). */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	int type, w, h, ch, q, out_len = 0, rw, rh, rc;
	unsigned char *out, *back;
	if (size < 5 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	type = data[0] % 6;
	w = data[1] + 1;
	h = data[2] + 1;
	ch = (data[3] % 4) + 1;
	q = data[4] % 101;
	if (size - 5 < (size_t)w * h * ch) return -1;
	out = SOIL_write_image_to_memory_quality(type, w, h, ch, data + 5, q, &out_len);
	if (out) {
		back = SOIL_load_image_from_memory(out, out_len, &rw, &rh, &rc, 0);
		if (back) SOIL_free_image_data(back);
		SOIL_free_image_data(out);
	}
	return 0;
}
