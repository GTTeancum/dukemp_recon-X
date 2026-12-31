// Original game GL1 client data adapter for the actual NV2A backend.
#ifndef DUKEMP_XBOX_PBGL_COMPAT_H
#define DUKEMP_XBOX_PBGL_COMPAT_H
#include <GL/gl.h>
void port_xbox_gl1_reset_clients();
void port_xbox_gl1_release_clients();
void port_xbox_gl1_vertex(GLint size, GLenum type, GLsizei stride, const GLvoid *p);
void port_xbox_gl1_normal(GLenum type, GLsizei stride, const GLvoid *p);
void port_xbox_gl1_color(GLint size, GLenum type, GLsizei stride, const GLvoid *p);
void port_xbox_gl1_texcoord(GLint size, GLenum type, GLsizei stride, const GLvoid *p);
void port_xbox_gl1_client_active(GLenum unit);
void port_xbox_gl1_enable_client(GLenum array);
void port_xbox_gl1_disable_client(GLenum array);
void port_xbox_gl1_arrays(GLenum mode, GLint first, GLsizei count);
void port_xbox_gl1_elements(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices);
void port_xbox_gl1_active(GLenum unit);
void port_xbox_gl1_bind(GLenum target, GLuint texture);
int port_xbox_gl1_complete_mip_limit();
void port_xbox_gl1_expect_mips(bool expected);
// Optional native texture compression policy from the original layer/owner.
void port_xbox_gl1_dxt_policy(bool eligible,unsigned levels);
void port_xbox_gl1_delete(GLsizei count, const GLuint *names);
void port_xbox_gl1_image(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h,
                        GLint border, GLenum fmt, GLenum type, const GLvoid *data);
void port_xbox_gl1_subimage(GLenum target, GLint level, GLint x, GLint y, GLsizei w,
                           GLsizei h, GLenum fmt, GLenum type, const GLvoid *data);
void port_xbox_gl1_read(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, GLvoid *data);
#endif
