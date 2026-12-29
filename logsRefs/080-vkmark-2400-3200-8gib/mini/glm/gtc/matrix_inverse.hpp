#pragma once
#include <glm/glm.hpp>
namespace glm {
inline mat4 inverseTranspose(const mat4& m)	// the matrix of cofactors over the determinant
{
	mat4 r; float det = 0;
	for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
		float a[9]; int k = 0; for (int p = 0; p < 4; p++) for (int q = 0; q < 4; q++) if (p != i && q != j) a[k++] = m[p][q];
		float d = a[0] * (a[4] * a[8] - a[5] * a[7]) - a[1] * (a[3] * a[8] - a[5] * a[6]) + a[2] * (a[3] * a[7] - a[4] * a[6]); r[i][j] = (i + j) & 1 ? -d : d;
	}
	for (int j = 0; j < 4; j++) det += m[0][j] * r[0][j];
	for (int i = 0; i < 4; i++) r[i] = r[i] * (1 / det);
	return r;
}
}
