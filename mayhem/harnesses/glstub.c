/* No-op OpenGL stand-in so SOIL2's texture loaders run in a fuzzer without a GL context.
 * Linked INSTEAD of libGL (only GL headers are used). Capability answers are constant, so
 * SOIL2's cached capability statics are the same for every input. glCompressedTexImage2D and
 * glCompressedTexSubImage2D read every byte they are told to, so ASan sees a size/pointer
 * mismatch computed by the loaders. */
#include <GL/gl.h>
#include <string.h>
#include <stddef.h>

static volatile unsigned char sink;
static void touch(const void *p, long n) {
	const unsigned char *b = p; unsigned char s = 0; long i;
	if (!b || n <= 0) return;
	for (i = 0; i < n; i++) s ^= b[i];
	sink = s;
}

/* Last upload, inspected by the self-test (mayhem/soil2_selftest.c). */
int glstub_last_w, glstub_last_h, glstub_uploads;
long glstub_last_compressed_size;

const GLubyte *glGetString(GLenum n) {
	if (n == GL_VERSION) return (const GLubyte *)"2.1 stub";
	if (n == GL_EXTENSIONS)
		return (const GLubyte *)"GL_ARB_texture_non_power_of_two GL_ARB_texture_rectangle "
			"GL_ARB_texture_cube_map GL_EXT_texture_compression_s3tc GL_ARB_texture_compression_rgtc "
			"GL_EXT_texture_compression_rgtc GL_ARB_texture_compression_bptc GL_ARB_texture_float "
			"GL_EXT_texture_sRGB GL_IMG_texture_compression_pvrtc GL_EXT_texture_format_BGRA8888 "
			"GL_OES_compressed_ETC1_RGB8_texture GL_ARB_ES3_compatibility "
			"GL_KHR_texture_compression_astc_ldr GL_ARB_framebuffer_object GL_EXT_framebuffer_object "
			"GL_EXT_texture_array GL_EXT_texture_compression_latc GL_ATI_texture_compression_3dc "
			"GL_ARB_half_float_pixel GL_ARB_texture_rg";
	return (const GLubyte *)"stub";
}
void glGetIntegerv(GLenum p, GLint *v) {
	if (!v) return;
	switch (p) {
	case GL_MAX_TEXTURE_SIZE: case 0x851C /* cube map */: case 0x84F8 /* rectangle */:
		*v = 4096; break;
	case 0x88FF /* GL_MAX_ARRAY_TEXTURE_LAYERS */: *v = 256; break;
	case GL_UNPACK_ALIGNMENT: *v = 4; break;
	default: *v = 0;
	}
}
GLenum glGetError(void) { return 0; }
void glTexParameteri(GLenum a, GLenum b, GLint c) { (void)a; (void)b; (void)c; }
void glTexParameterf(GLenum a, GLenum b, GLfloat c) { (void)a; (void)b; (void)c; }
void glPixelStorei(GLenum a, GLint b) { (void)a; (void)b; }
void glBindTexture(GLenum a, GLuint b) { (void)a; (void)b; }
void glGenTextures(GLsizei n, GLuint *t) { GLsizei i; for (i = 0; i < n; i++) t[i] = (GLuint)(i + 1); }
void glDeleteTextures(GLsizei n, const GLuint *t) { (void)n; (void)t; }
void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const GLvoid *p) {
	(void)t; (void)i; (void)b; (void)f; (void)ty; (void)p;
	if (l == 0) { glstub_last_w = w; glstub_last_h = h; }
	glstub_uploads++;
}
void glTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum ty, const GLvoid *p) {
	(void)t; (void)l; (void)x; (void)y; (void)w; (void)h; (void)f; (void)ty; (void)p;
}
void glCompressedTexImage2D(GLenum t, GLint l, GLenum i, GLsizei w, GLsizei h, GLint b, GLsizei n, const GLvoid *p) {
	(void)t; (void)i; (void)b;
	touch(p, n);
	if (l == 0) { glstub_last_w = w; glstub_last_h = h; glstub_last_compressed_size = n; }
	glstub_uploads++;
}
void glCompressedTexSubImage2D(GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLsizei n, const GLvoid *p) {
	(void)t; (void)l; (void)x; (void)y; (void)w; (void)h; (void)f;
	touch(p, n);
}
void glGenerateMipmap(GLenum t) { (void)t; }
void glTexImage3D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLsizei d, GLint b, GLenum f, GLenum ty, const GLvoid *p) {
	(void)t; (void)i; (void)d; (void)b; (void)f; (void)ty; (void)p;
	if (l == 0) { glstub_last_w = w; glstub_last_h = h; }
	glstub_uploads++;
}
void glTexSubImage3D(GLenum t, GLint l, GLint x, GLint y, GLint z, GLsizei w, GLsizei h, GLsizei d, GLenum f, GLenum ty, const GLvoid *p) {
	(void)t; (void)l; (void)x; (void)y; (void)z; (void)w; (void)h; (void)d; (void)f; (void)ty; (void)p;
	glstub_uploads++;
}
void glTexStorage3D(GLenum t, GLsizei l, GLenum i, GLsizei w, GLsizei h, GLsizei d) {
	(void)t; (void)l; (void)i; (void)w; (void)h; (void)d;
}
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, GLvoid *p) {
	(void)x; (void)y; (void)w; (void)h; (void)f; (void)t; (void)p;
}
const GLubyte *glGetStringi(GLenum n, GLuint i) { (void)n; (void)i; return (const GLubyte *)""; }

typedef void (*glstub_fn)(void);
static const struct { const char *name; glstub_fn fn; } procs[] = {
	{"glCompressedTexImage2D", (glstub_fn)glCompressedTexImage2D},
	{"glCompressedTexImage2DARB", (glstub_fn)glCompressedTexImage2D},
	{"glCompressedTexSubImage2D", (glstub_fn)glCompressedTexSubImage2D},
	{"glGenerateMipmap", (glstub_fn)glGenerateMipmap},
	{"glGenerateMipmapEXT", (glstub_fn)glGenerateMipmap},
	{"glTexImage3D", (glstub_fn)glTexImage3D},
	{"glTexImage3DEXT", (glstub_fn)glTexImage3D},
	{"glTexSubImage3D", (glstub_fn)glTexSubImage3D},
	{"glTexSubImage3DEXT", (glstub_fn)glTexSubImage3D},
	{"glTexStorage3D", (glstub_fn)glTexStorage3D},
	{"glGetStringi", (glstub_fn)glGetStringi},
};
glstub_fn glXGetProcAddress(const GLubyte *n) {
	size_t i;
	for (i = 0; i < sizeof(procs) / sizeof(procs[0]); i++)
		if (!strcmp((const char *)n, procs[i].name)) return procs[i].fn;
	return NULL;
}
glstub_fn glXGetProcAddressARB(const GLubyte *n) { return glXGetProcAddress(n); }
