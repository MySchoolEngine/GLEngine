#pragma once

#include <cstddef>
#include <immintrin.h>

namespace Utils {
template<class T>
std::size_t HashCombine(std::size_t previous, const T& obj)
{
	return previous ^ std::hash<T>{}(obj) + 0x9e3779b9 + (previous << 6) + (previous >> 2);
}

template<class T>
std::size_t HashVector(std::size_t previous, const std::vector<T>& vec)
{
	auto seed = vec.size();
	for (const T& obj : vec) {
		seed = HashCombine(seed, obj);
	}
	return HashCombine(previous, seed);
}

// 2D vector hashing
// used mainly for Hash grids


namespace {
// Spreads the low 16 bits of x into the even bit positions (for Morton)
constexpr std::uint32_t Part1By1(std::uint32_t x)
{
	x &= 0x0000ffff;
	x = (x | (x << 8)) & 0x00ff00ff;
	x = (x | (x << 4)) & 0x0f0f0f0f;
	x = (x | (x << 2)) & 0x33333333;
	x = (x | (x << 1)) & 0x55555555;
	return x;
}
// MurmurHash3 finalizer: every input bit affects every output bit
constexpr std::uint32_t Fmix32(std::uint32_t h)
{
	h ^= h >> 16;
	h *= 0x85ebca6bu;
	h ^= h >> 13;
	h *= 0xc2b2ae35u;
	h ^= h >> 16;
	return h;
}
// Chris Wellons' "lowbias32"
constexpr std::uint32_t LowBias32(std::uint32_t h)
{
	h ^= h >> 16;
	h *= 0x7feb352du;
	h ^= h >> 15;
	h *= 0x846ca68bu;
	h ^= h >> 16;
	return h;
}
constexpr std::uint32_t U(int v)
{
	return static_cast<std::uint32_t>(v);
}
} // namespace

// todo move somewhere else
const static auto PrimeXOR_Hash	  = [](const glm::ivec2& p) -> unsigned int { return U(p.x) * 73856093u ^ U(p.y) * 19349663u; };
const static auto Morton_Hash	  = [](const glm::ivec2& p) -> unsigned int { return Part1By1(U(p.x + 0x8000)) | (Part1By1(U(p.y + 0x8000)) << 1); };
const static auto MortonBMI2_Hash = [](const glm::ivec2& p) -> unsigned int { return _pdep_u32(U(p.x + 0x8000), 0x55555555u) | _pdep_u32(U(p.y + 0x8000), 0xAAAAAAAAu); };
const static auto Szudzik_Hash	  = [](const glm::ivec2& p) -> unsigned int {
	const std::uint32_t a = (U(p.x) << 1) ^ U(p.x >> 31);
	const std::uint32_t b = (U(p.y) << 1) ^ U(p.y >> 31);
	return a >= b ? a * a + a + b : a + b * b;
};
const static auto PackedMurmur_Hash	 = [](const glm::ivec2& p) -> unsigned int { return Fmix32((U(p.x) << 16) | (U(p.y) & 0xffffu)); };
const static auto PackedLowBias_Hash = [](const glm::ivec2& p) -> unsigned int { return LowBias32((U(p.x) << 16) | (U(p.y) & 0xffffu)); };
const static auto PCG2D_Hash		 = [](const glm::ivec2& p) -> unsigned int {
	std::uint32_t x = U(p.x) * 1664525u + 1013904223u;
	std::uint32_t y = U(p.y) * 1664525u + 1013904223u;
	x += y * 1664525u;
	y += x * 1664525u;
	x ^= x >> 16;
	y ^= y >> 16;
	x += y * 1664525u;
	y += x * 1664525u;
	y ^= y >> 16;
	return x ^ y;
};

}

