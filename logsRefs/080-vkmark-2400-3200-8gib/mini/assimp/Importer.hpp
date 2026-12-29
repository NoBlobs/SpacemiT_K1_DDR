// Stands in for assimp in vkmark: reads the four models that come with vkmark (.3ds, ASCII .ply), with one normal per face.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
struct aiVector3D { float x = 0, y = 0, z = 0; }; struct aiColor4D { float r = 1, g = 1, b = 1, a = 1; };
struct aiFace { unsigned mNumIndices = 3; unsigned mIndices[3]; };
struct aiMesh { unsigned mNumFaces = 0; aiFace* mFaces = nullptr; aiVector3D* mVertices = nullptr; aiVector3D* mNormals = nullptr; aiColor4D* mColors[1] = {}; aiVector3D* mTextureCoords[1] = {};
	std::vector<aiVector3D> v, n, t; std::vector<aiColor4D> c; std::vector<aiFace> f; };
struct aiScene { unsigned mNumMeshes = 0; aiMesh** mMeshes = nullptr; };
enum { aiProcess_Triangulate = 1, aiProcess_SortByPType = 2, aiProcess_GenNormals = 4, aiProcess_JoinIdenticalVertices = 8, aiPrimitiveType_POINT = 1, aiPrimitiveType_LINE = 2 };
#define AI_CONFIG_PP_SBP_REMOVE "remove"
namespace Assimp {
class Importer {
	aiScene s; aiMesh m, *list[1] = {&m}; std::vector<aiVector3D> v, t; std::vector<aiColor4D> c; std::vector<unsigned> ix;
	void chunk(const std::string& d, size_t a, size_t e)
	{
		while (a + 6 <= e) {
			uint16_t id, k; uint32_t n; std::memcpy(&id, &d[a], 2); std::memcpy(&n, &d[a + 2], 4); size_t p = a + 6, q = a + n; if (n < 6 || q > e) return;
			if (id == 0x4000) p = d.find('\0', p) + 1;
			if (id == 0x4D4D || id == 0x3D3D || id == 0x4000 || id == 0x4100) chunk(d, p, q);
			if (id == 0x4110 || id == 0x4120 || id == 0x4140) std::memcpy(&k, &d[p], 2), p += 2;
			if (id == 0x4110) { v.resize(k); std::memcpy(v.data(), &d[p], 12u * k); }
			if (id == 0x4120) for (unsigned i = 0; i < k; i++) for (unsigned j = 0; j < 3; j++) { uint16_t x; std::memcpy(&x, &d[p + 8 * i + 2 * j], 2); ix.push_back(x); }
			if (id == 0x4140) { t.resize(k); for (unsigned i = 0; i < k; i++) std::memcpy(&t[i], &d[p + 8 * i], 8); }
			a = q;
		}
	}
	void ply(const std::string& d)
	{
		std::istringstream i(d); std::string w; unsigned nv = 0, nf = 0;
		while (i >> w && w != "end_header") if (w == "element") { i >> w; i >> (w == "vertex" ? nv : nf); }
		v.resize(nv); c.resize(nv);
		for (unsigned k = 0; k < nv; k++) { std::string a[6]; for (auto& x : a) i >> x; v[k] = {std::stof(a[0]), std::stof(a[1]), std::stof(a[2])}; c[k] = {std::stof(a[3]), std::stof(a[4]), std::stof(a[5]), 1}; }
		for (unsigned k = 0; k < nf; k++) { unsigned n; i >> n; std::vector<unsigned> a(n); for (auto& x : a) i >> x; for (unsigned j = 2; j < n; j++) ix.insert(ix.end(), {a[0], a[j - 1], a[j]}); }
	}
public:
	Importer() = default; Importer(const Importer&) = delete;
	void SetPropertyInteger(const char*, int) {}
	const aiScene* ReadFileFromMemory(const void* p, size_t n, unsigned, const char* = "")
	{
		std::string d((const char*)p, n); if (d.compare(0, 3, "ply") == 0) ply(d); else chunk(d, 0, d.size());
		if (ix.empty()) return nullptr;
		for (size_t i = 0; i < ix.size(); i += 3) {
			aiVector3D a = v.at(ix[i]), b = v.at(ix[i + 1]), e = v.at(ix[i + 2]), p1{b.x - a.x, b.y - a.y, b.z - a.z}, p2{e.x - a.x, e.y - a.y, e.z - a.z}, o{p1.y * p2.z - p1.z * p2.y, p1.z * p2.x - p1.x * p2.z, p1.x * p2.y - p1.y * p2.x};
			float l = std::sqrt(o.x * o.x + o.y * o.y + o.z * o.z); if (l > 0) o = {o.x / l, o.y / l, o.z / l};
			aiFace f; for (unsigned j = 0; j < 3; j++) { f.mIndices[j] = m.v.size(); m.v.push_back(v[ix[i + j]]); m.n.push_back(o); if (!t.empty()) m.t.push_back(t.at(ix[i + j])); if (!c.empty()) m.c.push_back(c[ix[i + j]]); } m.f.push_back(f);
		}
		m.mNumFaces = m.f.size(); m.mFaces = m.f.data(); m.mVertices = m.v.data(); m.mNormals = m.n.data(); if (!m.t.empty()) m.mTextureCoords[0] = m.t.data(); if (!m.c.empty()) m.mColors[0] = m.c.data();
		s.mNumMeshes = 1; s.mMeshes = list; return &s;
	}
	const aiScene* ReadFile(const char* f, unsigned x) { std::ifstream i(f, std::ios::binary); std::string d((std::istreambuf_iterator<char>(i)), {}); return ReadFileFromMemory(d.data(), d.size(), x); }
	const aiScene* GetScene() const { return s.mNumMeshes ? &s : nullptr; }
};
}
