#pragma once
#include <Core/CoreMacros.h>

GL_PUSH_WARNINGS()
#pragma warning(disable : 4996)
#ifdef __GNUC__
	#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#include <slot_map/slot_map.h>
GL_POP_WARNINGS()

namespace Utils {


template <class Badge> class Handle final {

	template <class Badge> using resource_index_t = dod::slot_map_key32<Badge>;

public:
	using index_t					= resource_index_t<Badge>;
	static inline index_t BAD_INDEX = resource_index_t<Badge>::invalid();
	Handle()
		: m_Index(BAD_INDEX)
	{
	}
	[[nodiscard]] bool IsValid() const { return m_Index != BAD_INDEX; }

	[[nodiscard]] bool operator==(const Handle& other) const { return m_Index == other.m_Index; }
	[[nodiscard]] bool operator!=(const Handle& other) const { return m_Index != other.m_Index; }

	explicit operator bool() const { return IsValid(); }

private:
	explicit Handle(index_t index)
		: m_Index(index)
	{
	}

	index_t m_Index = BAD_INDEX;

	template <typename T, typename U, std::size_t> friend class ResourcePool;
};


// This resource pool is not thread-safe
template <class Badge, class ConcreteResource, std::size_t PageSize = 256> class ResourcePool final {
public:
	ResourcePool()								 = default;
	ResourcePool(const ResourcePool&)			 = delete;
	ResourcePool& operator=(const ResourcePool&) = delete;

	~ResourcePool() = default;

	ConcreteResource*		GetResource(Handle<Badge> handle) { return m_Map.get(handle.m_Index); }
	const ConcreteResource* GetResource(Handle<Badge> handle) const { return m_Map.get(handle.m_Index); }

	template <class... Args> Handle<Badge> [[nodiscard]] CreateNew(Args&&... args)
	{
		const dod::slot_map_key32<Badge> index = m_Map.emplace(std::forward<Args>(args)...);
		return Handle<Badge>(index);
	}

	void RemoveHandle(Handle<Badge> handle) { m_Map.erase(handle.m_Index); }

	// Similar to calling RemoveHandle for each existing element
	void Clear() { m_Map.clear(); }
	bool Empty() const { return m_Map.empty(); }

private:
	dod::slot_map<ConcreteResource, dod::slot_map_key32<Badge>, PageSize> m_Map;
};
} // namespace Utils
