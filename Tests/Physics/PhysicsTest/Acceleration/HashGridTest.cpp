#include <PhysicsTestStdafx.h>

#include <Physics/Acceleration/HashGrid.h>

#include <glm/glm.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace GLEngine::Physics::Acceleration {

namespace {
struct Particle {
	glm::vec2 Position;
};

using Grid = HashGrid2D<&Particle::Position>;

std::vector<std::uint32_t> CollectInRadius(const Grid& grid, const std::vector<Particle>& particles, const glm::vec2& point, float radius)
{
	std::vector<std::uint32_t> visited;
	grid.ForEachInRadius(point, radius, particles,
						 [&visited, &particles](const Particle& object, float distance) { visited.push_back(static_cast<std::uint32_t>(&object - particles.data())); });
	std::sort(visited.begin(), visited.end());
	return visited;
}

// Reference implementation used to cross-check the grid's answer: exactly the
// particles whose distance to `point` is within `radius`, inclusive.
std::vector<std::uint32_t> BruteForceInRadius(const std::vector<Particle>& particles, const glm::vec2& point, float radius)
{
	std::vector<std::uint32_t> expected;
	for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(particles.size()); ++i)
	{
		if (glm::distance(particles[i].Position, point) <= radius)
			expected.push_back(i);
	}
	return expected;
}
} // namespace

// =============================================================================
// Empty grid
// =============================================================================
#pragma region--HashGrid_Empty
TEST(HashGrid_Empty, ForEachInRadius_NoParticles_VisitsNothing)
{
	Grid				  grid;
	std::vector<Particle> particles;
	grid.Update(particles, 1.f);

	EXPECT_TRUE(CollectInRadius(grid, particles, {0.f, 0.f}, 100.f).empty());
}
#pragma endregion-- HashGrid_Empty

// =============================================================================
// Single particle
// =============================================================================
#pragma region--HashGrid_SingleParticle
TEST(HashGrid_SingleParticle, QueryAtParticle_VisitsIt)
{
	Grid						grid;
	const std::vector<Particle> particles = {Particle{{0.f, 0.f}}};
	grid.Update(particles, 1.f);

	const auto visited = CollectInRadius(grid, particles, {0.f, 0.f}, 0.5f);
	EXPECT_EQ(visited, std::vector<std::uint32_t>{0});
}

TEST(HashGrid_SingleParticle, QueryFarAway_VisitsNothing)
{
	Grid						grid;
	const std::vector<Particle> particles = {Particle{{0.f, 0.f}}};
	grid.Update(particles, 1.f);

	EXPECT_TRUE(CollectInRadius(grid, particles, {50.f, 50.f}, 1.f).empty());
}
#pragma endregion-- HashGrid_SingleParticle

// =============================================================================
// Multiple particles — radius selects the correct subset
// =============================================================================
#pragma region--HashGrid_MultipleParticles
TEST(HashGrid_MultipleParticles, QueryReturnsOnlyParticlesInsideRadius)
{
	Grid						grid;
	const std::vector<Particle> particles = {
		Particle{{0.f, 0.f}},	// 0 - inside
		Particle{{0.5f, 0.f}},	// 1 - inside
		Particle{{10.f, 10.f}}, // 2 - far away
	};
	grid.Update(particles, 1.f);

	const auto visited	= CollectInRadius(grid, particles, {0.f, 0.f}, 1.f);
	const auto expected = BruteForceInRadius(particles, {0.f, 0.f}, 1.f);
	EXPECT_EQ(visited, expected);
	EXPECT_EQ(visited, (std::vector<std::uint32_t>{0, 1}));
}

TEST(HashGrid_MultipleParticles, ParticlesSharingACell_AreAllVisited)
{
	Grid grid;
	// All four particles are expected to land in the same grid cell for a
	// cell radius of 10.
	const std::vector<Particle> particles = {
		Particle{{0.f, 0.f}},
		Particle{{1.f, 0.f}},
		Particle{{0.f, 1.f}},
		Particle{{1.f, 1.f}},
	};
	grid.Update(particles, 10.f);

	const auto visited = CollectInRadius(grid, particles, {0.5f, 0.5f}, 2.f);
	EXPECT_EQ(visited, (std::vector<std::uint32_t>{0, 1, 2, 3}));
}

TEST(HashGrid_MultipleParticles, QueryNearCellBoundary_StillFindsNeighbourInAdjacentCell)
{
	Grid grid;
	// With a cell radius of 1, these two particles straddle a cell boundary.
	const std::vector<Particle> particles = {
		Particle{{-0.1f, 0.f}}, // just inside one cell
		Particle{{0.1f, 0.f}},	// just inside the neighbouring cell
	};
	grid.Update(particles, 1.f);

	// A small query radius must still cross the cell boundary to find particle 1.
	const auto visited = CollectInRadius(grid, particles, {-0.1f, 0.f}, 0.3f);
	EXPECT_EQ(visited, (std::vector<std::uint32_t>{0, 1}));
}
#pragma endregion-- HashGrid_MultipleParticles

// =============================================================================
// Negative coordinates — cell hashing must not break for negative cells
// =============================================================================
#pragma region--HashGrid_NegativeCoordinates
TEST(HashGrid_NegativeCoordinates, QueryAroundNegativePosition_FindsParticle)
{
	Grid						grid;
	const std::vector<Particle> particles = {Particle{{-5.f, -5.f}}};
	grid.Update(particles, 1.f);

	const auto visited = CollectInRadius(grid, particles, {-5.f, -5.f}, 0.5f);
	EXPECT_EQ(visited, std::vector<std::uint32_t>{0});
}
#pragma endregion-- HashGrid_NegativeCoordinates

// =============================================================================
// Update rebuilds the grid from scratch
// =============================================================================
#pragma region--HashGrid_Rebuild
TEST(HashGrid_Rebuild, SecondUpdateWithFewerParticles_DropsStaleEntries)
{
	Grid						grid;
	const std::vector<Particle> first = {
		Particle{{0.f, 0.f}},
		Particle{{0.1f, 0.f}},
	};
	grid.Update(first, 1.f);

	const std::vector<Particle> second = {Particle{{0.f, 0.f}}};
	grid.Update(second, 1.f);

	const auto visited = CollectInRadius(grid, second, {0.f, 0.f}, 1.f);
	EXPECT_EQ(visited, std::vector<std::uint32_t>{0});
}
#pragma endregion-- HashGrid_Rebuild

} // namespace GLEngine::Physics::Acceleration
