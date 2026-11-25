#include <BenchmarksStdafx.h>

#include <Physics/Acceleration/HashGrid.h>

#include <glm/glm.hpp>

#include <cmath>
#include <random>
#include <vector>

using namespace GLEngine::Physics::Acceleration;

namespace {
// Minimal point type the grid can be instantiated over.
struct Particle {
	glm::vec2 Position;
};

using Grid = HashGrid2D<&Particle::Position>;

// Cell radius used to build the grid; query radii below are expressed as
// multiples of this so neighbour counts stay comparable across particle counts.
constexpr float kCellRadius = 1.f;

// Scatter `count` particles uniformly over a square whose side keeps the
// average spacing between neighbours at roughly kCellRadius, so the grid's
// average occupancy per cell doesn't change as `count` grows.
std::vector<Particle> GenerateParticles(int count)
{
	const float side = std::sqrt(static_cast<float>(count)) * kCellRadius;

	std::mt19937						  rng(1337u + static_cast<unsigned int>(count));
	std::uniform_real_distribution<float> dist(0.f, side);

	std::vector<Particle> particles;
	particles.reserve(count);
	for (int i = 0; i < count; ++i)
		particles.push_back(Particle{glm::vec2(dist(rng), dist(rng))});
	return particles;
}

float DomainSide(int count)
{
	return std::sqrt(static_cast<float>(count)) * kCellRadius;
}

// 32 deterministic query points spread over the domain (golden-angle
// distribution, same idea as the BVH ray-spread benchmark) so a single
// benchmark exercises more than one grid cell neighbourhood.
std::vector<glm::vec2> GenerateQueryPoints(float side)
{
	constexpr int		   kPointCount = 32;
	std::vector<glm::vec2> points;
	points.reserve(kPointCount);
	for (int k = 0; k < kPointCount; ++k)
	{
		const float angle = static_cast<float>(k) * 2.399963f; // golden angle
		const float t	  = static_cast<float>(k) / (kPointCount - 1);
		points.emplace_back(side * (0.1f + 0.8f * t), side * (0.5f + 0.4f * std::sin(angle)));
	}
	return points;
}
} // namespace

// ---------------------------------------------------------------------------
// Update (rebuild the grid from scratch)
// ---------------------------------------------------------------------------

// Templated on the cell-hash function so candidates can be compared directly
// against each other — add one BENCHMARK_TEMPLATE line per candidate below.
template <class HashFn> static void BM_HashGrid_Update(benchmark::State& state)
{
	using GridT = HashGrid2D<&Particle::Position, HashFn>;

	const int  count	 = static_cast<int>(state.range(0));
	const auto particles = GenerateParticles(count);

	// The grid is long-lived in practice — created once and refreshed every
	// frame with roughly the same object count — so it's built once here too.
	// That lets its backing vectors reach steady-state capacity on the first
	// iteration instead of paying cold-allocation cost on every one.
	GridT grid;
	for (auto _ : state)
	{
		grid.Update(particles, kCellRadius);
		benchmark::DoNotOptimize(grid);
	}
	state.SetItemsProcessed(state.iterations() * count);
}
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::PrimeXOR_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::Morton_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::MortonBMI2_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::Szudzik_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::PackedMurmur_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::PackedLowBias_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_Update, decltype(Utils::PCG2D_Hash))->Arg(100)->Arg(1'000)->Arg(10'000)->Arg(100'000);

// ---------------------------------------------------------------------------
// ForEachInRadius — small query radius (handful of neighbouring cells)
// ---------------------------------------------------------------------------

template <class HashFn, bool deduplicate> static void BM_HashGrid_ForEachInRadius_Small(benchmark::State& state)
{
	using GridT = HashGrid2D<&Particle::Position, HashFn>;

	const int	count	  = static_cast<int>(state.range(0));
	const auto	particles = GenerateParticles(count);
	const float side	  = DomainSide(count);

	GridT grid;
	grid.Update(particles, kCellRadius);

	const auto	queryPoints = GenerateQueryPoints(side);
	const float queryRadius = kCellRadius;

	std::size_t visited = 0;
	for (auto _ : state)
	{
		for (const auto& point : queryPoints)
			grid.ForEachInRadius<deduplicate>(point, queryRadius, particles, [&visited](const Particle&, float) { ++visited; });
	}
	benchmark::DoNotOptimize(visited);
	state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(queryPoints.size()));
}
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::PrimeXOR_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::Morton_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::MortonBMI2_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::Szudzik_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::PackedMurmur_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::PackedLowBias_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Small, decltype(Utils::PCG2D_Hash), true)->Arg(1'000)->Arg(10'000)->Arg(100'000);

// ---------------------------------------------------------------------------
// ForEachInRadius — large query radius (many neighbouring cells)
// ---------------------------------------------------------------------------

template <class HashFn> static void BM_HashGrid_ForEachInRadius_Large(benchmark::State& state)
{
	using GridT = HashGrid2D<&Particle::Position, HashFn>;

	const int	count	  = static_cast<int>(state.range(0));
	const auto	particles = GenerateParticles(count);
	const float side	  = DomainSide(count);

	GridT grid;
	grid.Update(particles, kCellRadius);

	const auto	queryPoints = GenerateQueryPoints(side);
	const float queryRadius = kCellRadius * 10.f;

	std::size_t visited = 0;
	for (auto _ : state)
	{
		for (const auto& point : queryPoints)
			grid.ForEachInRadius(point, queryRadius, particles, [&visited](const Particle&, float) { ++visited; });
	}
	benchmark::DoNotOptimize(visited);
	state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(queryPoints.size()));
}
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::PrimeXOR_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::Morton_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::MortonBMI2_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::Szudzik_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::PackedMurmur_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::PackedLowBias_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
BENCHMARK_TEMPLATE(BM_HashGrid_ForEachInRadius_Large, decltype(Utils::PCG2D_Hash))->Arg(1'000)->Arg(10'000)->Arg(100'000);
