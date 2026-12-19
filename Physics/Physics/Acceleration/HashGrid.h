#pragma once

#include <Physics/SpatialTypes.h>

#include <Utils/Hashing.h>
#include <Utils/IntrospectionTraits.h>

#include <glm/glm.hpp>
#include <glm/gtx/norm.hpp>

#include <DULib/StrongType.h>
#include <algorithm>
#include <array>
#include <functional>
#include <span>
#include <vector>

using cellKey = DULib::StrongType<unsigned int, struct cellKey_tag>;
auto order(cellKey, cellKey) -> std::weak_ordering;
auto equals(cellKey, cellKey) -> bool;


namespace GLEngine::Physics::Acceleration {
template <class F>
concept CellKeyFunction = requires(const F& f, const glm::ivec2& pos) {
	{ std::invoke(f, pos) } -> std::convertible_to<unsigned int>;
};


/**
 * @brief Non-owning acceleration structure for point based data spatial queries.
 * @tparam PositionMember either pointer to member or pointer to getter
 * @tparam HashFn Hash function f(const glm::ivec2& p) -> unsigned int
 *
 * @see Utils/Hashing.h
 */
template <auto PositionMember, CellKeyFunction HashFn = decltype(::Utils::PrimeXOR_Hash)>
	requires(std::is_member_object_pointer_v<decltype(PositionMember)> || std::is_member_function_pointer_v<decltype(PositionMember)>)
class HashGrid2D {
	using Traits = ::Utils::member_value_traits<decltype(PositionMember)>;

	struct Entry;

public:
	using ObjectType   = typename Traits::class_type;
	using PositionType = typename Traits::member_type;

	/**
	 * @brief Full recalculation of the acceleration structure. Can change both number of objects and radius.
	 * @param objects 
	 * @param radius sets the grid cell size
	 */
	void Update(std::span<const ObjectType> objects, float radius)
	{
		m_GridRadius		  = radius;
		const auto numObjects = static_cast<unsigned int>(objects.size());
		m_SpatialLookup.resize(numObjects);
		m_StartIndices.resize(numObjects);

		if (objects.empty())
			return;

		std::fill(m_StartIndices.begin(), m_StartIndices.end(), std::numeric_limits<int>::max());
		for (std::size_t i = 0; i < objects.size(); ++i)
		{
			const glm::ivec2 pos = PositionToCellCoord(Traits::get(objects[i], PositionMember), radius);
			const cellKey	 key{GetHash(pos) % numObjects};

			m_SpatialLookup[i] = Entry{key, static_cast<std::uint32_t>(i)};
		}

		std::sort(m_SpatialLookup.begin(), m_SpatialLookup.end());

		m_StartIndices[m_SpatialLookup[0].CellKey.get()] = 0;
		for (std::size_t i = 1; i < objects.size(); ++i)
		{
			const auto key	   = m_SpatialLookup[i].CellKey;
			const auto prevKey = m_SpatialLookup[i - 1].CellKey;
			if (key != prevKey)
			{
				m_StartIndices[key.get()] = static_cast<int>(i);
			}
		}
	}

	/**
	 * @brief Runs fnc for each object within radius specified in Update(). Read-only: objects are not mutated.
	 * @tparam deduplicate If you do not care about duplicate visits (e.g. multiple grid cells in 3x3 radius can hash to same cellKey) you can save some performance
	 * @param pos Center of the query
	 * @param objects This class is not owning so this should be the same array as passed to Update()
	 * @param fnc Function to be executed for each object within radius
	 */
	template <bool deduplicate = true>
	void ForEachInRadius(const glm::vec2& pos, std::span<const ObjectType> objects, const std::function<void(const ObjectType&, float)>& fnc) const
	{
		ForEachInRadiusImpl<deduplicate>(pos, objects, fnc);
	}

	/**
	 * @brief Mutating overload of ForEachInRadius(). Non-const: if fnc moves an object, the grid is stale until the next Update().
	 * @tparam deduplicate If you do not care about duplicate visits (e.g. multiple grid cells in 3x3 radius can hash to same cellKey) you can save some performance
	 * @param pos Center of the query
	 * @param objects This class is not owning so this should be the same array as passed to Update()
	 * @param fnc Function to be executed for each object within radius
	 */
	template <bool deduplicate = true>
	void ForEachInRadius(const glm::vec2& pos, std::span<ObjectType> objects, const std::function<void(ObjectType&, float)>& fnc)
	{
		ForEachInRadiusImpl<deduplicate>(pos, objects, fnc);
	}

private:
	template <bool deduplicate, class SpanT, class Func>
	void ForEachInRadiusImpl(const glm::vec2& pos, SpanT objects, const Func& fnc) const
	{
		if (m_SpatialLookup.size() == 0)
			return;
		const auto coord		 = PositionToCellCoord(pos, m_GridRadius);
		float	   radiusSquared = m_GridRadius * m_GridRadius;

		std::array<unsigned int, 9> processedKeys;
		int							numProcessedKeys = 0;

		for (int x = -1; x <= 1; ++x)
		{
			for (int y = -1; y <= 1; ++y)
			{
				const cellKey key{GetHash(coord + glm::ivec2{x, y}) % static_cast<unsigned int>(m_SpatialLookup.size())};

				if constexpr (deduplicate)
				{
					const auto processedEnd = processedKeys.begin() + numProcessedKeys;
					if (std::find(processedKeys.begin(), processedEnd, key.get()) != processedEnd)
						continue;
					processedKeys[numProcessedKeys++] = key.get();
				}

				const auto startIndex = m_StartIndices[key.get()];

				for (unsigned int i = startIndex; i < m_SpatialLookup.size(); ++i)
				{
					if (m_SpatialLookup[i].CellKey != key)
						break;

					const auto particleIndex = m_SpatialLookup[i].Index;
					float	   sqrDst;
					if constexpr (DULib::is_strong_type<PositionType>)
					{
						sqrDst = glm::distance2(Traits::get(objects[particleIndex], PositionMember).get(), pos);
					}
					else
					{
						sqrDst = glm::distance2(Traits::get(objects[particleIndex], PositionMember), pos);
					}

					if (radiusSquared > sqrDst)
					{
						fnc(objects[particleIndex], std::sqrt(sqrDst));
					}
				}
			}
		}
	}

private:
	struct Entry {
		cellKey		  CellKey;
		std::uint32_t Index;

		auto operator<=>(const Entry& other) const { return CellKey <=> other.CellKey; }
	};
	[[nodiscard]] static glm::ivec2 PositionToCellCoord(const glm::vec2& pos, float radius)
	{
		const auto coord = pos / radius;
		return {coord.x, coord.y};
	}
	[[nodiscard]] static glm::ivec2 PositionToCellCoord(const Physics::Phys2D::position& pos, float radius)
	{
		const auto coord = pos.get() / radius;
		return {coord.x, coord.y};
	}
	[[nodiscard]] unsigned int GetHash(const glm::ivec2& gridPos) const { return m_HashFn(gridPos); }

	[[no_unique_address]] HashFn m_HashFn = {};
	std::vector<Entry>			 m_SpatialLookup;
	std::vector<int>			 m_StartIndices;
	float						 m_GridRadius = 10.f; // reasonable default, if no Update run it does not matter
};
} // namespace GLEngine::Physics::Acceleration