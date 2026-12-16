/* SOIL_load_image_from_memory: the GL-free generic decoder (stb_image JPEG/PNG/BMP/GIF/PSD/PIC/PNM/
 * HDR/TGA plus SOIL2's DDS/PVR/PKM/QOI readers), including the force_channels conversion that
 * CVE-2021-45340 (stbi__convert_format) sits in. Byte 0 picks force_channels (0-4). */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	unsigned char *buf;
	int w = 0, h = 0, c = 0;
	unsigned char *img;
	if (size < 1 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	buf = soil2_fuzz_copy(data + 1, size - 1);
	if (!buf) return 0;
	img = SOIL_load_image_from_memory(buf, (int)(size - 1), &w, &h, &c, data[0] % 5);
	if (img) SOIL_free_image_data(img);
	free(buf);
	return 0;
}
