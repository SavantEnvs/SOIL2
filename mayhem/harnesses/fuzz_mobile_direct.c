/* SOIL_direct_load_{PKM,ETC1,ASTC}_from_memory: PKM (ETC1/ETC2/EAC) and ASTC header parsing and the
 * shared compressed upload. Byte 0 selects the loader; bytes 1-2: flags; rest: the file. */
#include "fuzz_util.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	int flags, len;
	unsigned char *buf;
	unsigned int tex = 0;
	if (size < 3 || size > SOIL2_FUZZ_MAX_LEN) return -1;
	flags = (data[1] | (data[2] << 8)) & 0x3FFF;
	buf = soil2_fuzz_copy(data + 3, size - 3);
	if (!buf) return 0;
	len = (int)(size - 3);
	switch (data[0] % 3) {
	case 0: tex = SOIL_direct_load_PKM_from_memory(buf, len, 0, flags); break;
	case 1: tex = SOIL_direct_load_ETC1_from_memory(buf, len, 0, flags); break;
	default: tex = SOIL_direct_load_ASTC_from_memory(buf, len, 0, flags); break;
	}
	soil2_fuzz_release(tex);
	free(buf);
	return 0;
}
