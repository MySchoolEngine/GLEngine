#include <UtilsTestStdafx.h>

#include <Utils/ResourcePool.h>

namespace Utils {

namespace {
struct CopyCounter {
	static inline int copies = 0;
	static inline int moves	 = 0;

	CopyCounter() = default;
	CopyCounter(const CopyCounter&) { ++copies; }
	CopyCounter(CopyCounter&&) noexcept { ++moves; }
	CopyCounter& operator=(const CopyCounter&)
	{
		++copies;
		return *this;
	}
	CopyCounter& operator=(CopyCounter&&) noexcept
	{
		++moves;
		return *this;
	}

	static void reset() { copies = moves = 0; }
};

class TestResource {
public:
	explicit TestResource(CopyCounter&& counter)
		: m_Counter(std::move(counter))
	{
	}
	explicit TestResource(const CopyCounter& counter)
		: m_Counter(counter)
	{
	}

	// The pool must construct it in place, otherwise this doesn't compile
	TestResource(const TestResource&)			 = delete;
	TestResource(TestResource&&)				 = delete;
	TestResource& operator=(const TestResource&) = delete;
	TestResource& operator=(TestResource&&)		 = delete;

private:
	CopyCounter m_Counter;
};

struct TestBadge;
using TestPool = ResourcePool<TestBadge, TestResource>;

} // namespace

TEST(ResourcePool, Create_RvalueIsMovedNotCopied)
{
	TestPool	pool;
	CopyCounter counter;
	CopyCounter::reset();

	const auto handle = pool.CreateNew(std::move(counter));

	EXPECT_NE(pool.GetResource(handle), nullptr);
	EXPECT_EQ(CopyCounter::copies, 0);
	EXPECT_EQ(CopyCounter::moves, 1); // only into m_Counter
}

TEST(ResourcePool, CreateNew_LvalueIsCopiedOnlyByResource)
{
	TestPool	pool;
	CopyCounter counter;
	CopyCounter::reset();

	pool.CreateNew(counter);

	EXPECT_EQ(CopyCounter::copies, 1); // only into m_Counter
	EXPECT_EQ(CopyCounter::moves, 0);
}
} // namespace Utils