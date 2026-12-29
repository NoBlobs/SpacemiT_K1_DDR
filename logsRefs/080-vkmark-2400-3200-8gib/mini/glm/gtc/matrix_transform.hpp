#pragma once
#include <glm/glm.hpp>
namespace glm {
inline mat4 translate(const mat4& m, vec3 v) { mat4 r = m; r[3] = m * vec4(v.x, v.y, v.z, 1.0f); return r; }
inline mat4 scale(const mat4& m, vec3 v) { mat4 r = m; r[0] = m[0] * v.x; r[1] = m[1] * v.y; r[2] = m[2] * v.z; return r; }
inline mat4 rotate(const mat4& m, float a, vec3 v)
{
	vec3 n = v / length(v); float c = std::cos(a), s = std::sin(a), t = 1 - c; mat4 r(1.0f);
	r[0] = vec4(c + t * n.x * n.x, t * n.x * n.y + s * n.z, t * n.x * n.z - s * n.y, 0);
	r[1] = vec4(t * n.x * n.y - s * n.z, c + t * n.y * n.y, t * n.y * n.z + s * n.x, 0);
	r[2] = vec4(t * n.x * n.z + s * n.y, t * n.y * n.z - s * n.x, c + t * n.z * n.z, 0);
	return m * r;
}
inline mat4 frustum(float l, float r, float b, float t, float n, float f)
{
	mat4 m; m[0][0] = 2 * n / (r - l); m[1][1] = 2 * n / (t - b); m[2][0] = (r + l) / (r - l); m[2][1] = (t + b) / (t - b); m[2][3] = -1;
#ifdef GLM_FORCE_DEPTH_ZERO_TO_ONE
	m[2][2] = f / (n - f); m[3][2] = -(f * n) / (f - n);
#else
	m[2][2] = -(f + n) / (f - n); m[3][2] = -(2 * f * n) / (f - n);
#endif
	return m;
}
inline mat4 perspective(float fovy, float aspect, float n, float f) { float t = n * std::tan(fovy / 2); return frustum(-t * aspect, t * aspect, -t, t, n, f); }
}
