/* SOIL_direct_load_DDS_from_memory: DDS header, DX10 extension, DXGI mapping, BC1-7, uncompressed
 * and float formats, cubemaps, mip chain sizing. Bytes 0-1: flags (bit 15 = loading_as_cubemap);
 * rest: the .dds file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	unsigned char *buf;
	int flags;
	if (size < 2 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	buf = soil2_fuzz_copy(data + 2, size - 2);
	if (!buf) return 0;
	flags = (data[0] | (data[1] << 8)) & 0x3FFF;
	soil2_fuzz_release(SOIL_direct_load_DDS_from_memory(buf, (int)(size - 2), 0, flags, data[1] >> 7));
	free(buf);
	return 0;
}
