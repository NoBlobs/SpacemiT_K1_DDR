// The few functions of GLM that vkmark uses, written from their definitions (column-major, right-handed, depth -1..1 unless asked).
#pragma once
#include <cmath>
#include <cstddef>
namespace glm {
struct vec2 { float x = 0, y = 0; vec2() = default; template<class A, class B> vec2(A a, B b) : x(float(a)), y(float(b)) {}
	float& operator[](size_t i) { return (&x)[i]; } const float& operator[](size_t i) const { return (&x)[i]; } };
struct vec3 { float x = 0, y = 0, z = 0; vec3() = default; template<class A, class B, class C> vec3(A a, B b, C c) : x(float(a)), y(float(b)), z(float(c)) {} explicit vec3(float s) : x(s), y(s), z(s) {}
	float& operator[](size_t i) { return (&x)[i]; } const float& operator[](size_t i) const { return (&x)[i]; } };
struct vec4 { float x = 0, y = 0, z = 0, w = 0; vec4() = default; template<class A, class B, class C, class D> vec4(A a, B b, C c, D d) : x(float(a)), y(float(b)), z(float(c)), w(float(d)) {}
	float& operator[](size_t i) { return (&x)[i]; } const float& operator[](size_t i) const { return (&x)[i]; } };
inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; } inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; } inline vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; } inline vec2 operator*(float s, vec2 a) { return a * s; } inline vec2 operator/(vec2 a, float s) { return {a.x / s, a.y / s}; } inline vec2& operator+=(vec2& a, vec2 b) { return a = a + b; }
inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; } inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; } inline vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; } inline vec3 operator*(float s, vec3 a) { return a * s; } inline vec3 operator/(vec3 a, float s) { return {a.x / s, a.y / s, a.z / s}; } inline vec3& operator+=(vec3& a, vec3 b) { return a = a + b; }
inline vec4 operator+(vec4 a, vec4 b) { return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; } inline vec4 operator*(vec4 a, float s) { return {a.x * s, a.y * s, a.z * s, a.w * s}; }
struct mat4 { vec4 c[4]; mat4() = default; explicit mat4(float s) { for (int i = 0; i < 4; i++) c[i][i] = s; } explicit mat4(double s) : mat4(float(s)) {}
	vec4& operator[](size_t i) { return c[i]; } const vec4& operator[](size_t i) const { return c[i]; } };
inline vec4 operator*(const mat4& m, vec4 v) { return m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3] * v.w; }
inline mat4 operator*(const mat4& a, const mat4& b) { mat4 r; for (int i = 0; i < 4; i++) r[i] = a * b[i]; return r; }
inline float length(vec3 v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float radians(float d) { return d * 0.01745329251994329577f; }
static_assert(sizeof(mat4) == 64 && sizeof(vec3) == 12);
}
