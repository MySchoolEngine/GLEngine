#include <PhysicsTestStdafx.h>

#include <Physics/SPH/SmoothingFunctions.h>

#include <numbers>
#include <type_traits>

namespace GLEngine::Physics::SPH {

using Scalars::distanceLiterals::operator""_m;

constexpr auto s_SmoothingLength = 10.0_m;

template <typename Tag> class SmoothingKernelTest : public ::testing::Test {};

using Kernels = ::testing::Types<SPH2D::SmoothingKernel, SPH2D::SharpSmoothingKernel, SPH2D::CubicSplineKernel, SPH2D::CubicSplineKernel>;

struct KernelNames {
	template <typename Tag> static std::string GetName(int)
	{
		if constexpr (std::is_same_v<Tag, SPH2D::SmoothingKernel>)
			return "SmoothingKernel";
		if constexpr (std::is_same_v<Tag, SPH2D::SharpSmoothingKernel>)
			return "SharpSmoothingKernel";
		if constexpr (std::is_same_v<Tag, SPH2D::CubicSplineKernel>)
			return "CubicSplineKernel";
		return "Unknown";
	}
};
TYPED_TEST_SUITE(SmoothingKernelTest, Kernels, KernelNames);

TYPED_TEST(SmoothingKernelTest, ContinuousProperties_Noramlization)
{
	// Radially symmetric 2D kernel: integral over the support disk is ∫ W(r) * 2*pi*r dr, r in [0, h],
	// evaluated with Simpson's rule since W is smooth and the radial reduction removes the need for Monte Carlo.
	constexpr int kSteps = 10'000; // must be even for Simpson's rule
	const double  h		 = s_SmoothingLength.get();
	const double  dr	 = h / kSteps;

	const auto integrand = [h](double r) {
		const float w = TypeParam::Value(s_SmoothingLength, Scalars::distance{static_cast<float>(r)});
		return static_cast<double>(w) * 2.0 * std::numbers::pi * r;
	};

	double integral = integrand(0.0) + integrand(h);
	for (int i = 1; i < kSteps; ++i)
	{
		const double r		= i * dr;
		const double weight = (i % 2 == 0) ? 2.0 : 4.0;
		integral += weight * integrand(r);
	}
	integral *= dr / 3.0;

	EXPECT_NEAR(integral, 1.0, 1e-3);
}

TYPED_TEST(SmoothingKernelTest, ContinuousProperties_Symetry)
{
	for (int i = 0; i < 10; ++i)
	{
		EXPECT_FLOAT_EQ(TypeParam::Value(s_SmoothingLength, s_SmoothingLength / 10 * i), TypeParam::Value(s_SmoothingLength, (s_SmoothingLength / 10 * -i))) << "For i = " << i;
	}
}


TYPED_TEST(SmoothingKernelTest, ContinuousProperties_CompactSupport)
{
	EXPECT_FLOAT_EQ(TypeParam::Value(s_SmoothingLength, s_SmoothingLength), 0.f);
	EXPECT_FLOAT_EQ(TypeParam::Value(s_SmoothingLength, s_SmoothingLength * 2), 0.f);
}

TYPED_TEST(SmoothingKernelTest, MaximalAtZeroDistance)
{
	const float atCenter = TypeParam::Value(1.0_m, 0.0_m);
	const float atOffset = TypeParam::Value(1.0_m, 0.5_m);
	EXPECT_GT(atCenter, atOffset);
}

TYPED_TEST(SmoothingKernelTest, IntegralOverSupport_IsApproximatelyZero)
{
	// grad W(r) = W'(r) * r_hat for a radially symmetric kernel, so integrating it over the
	// (azimuthally symmetric) support disk cancels to zero regardless of W's radial profile -
	// this checks the gradient's direction is isotropic, not its magnitude.
	constexpr int kRadialSteps	= 2'000;
	constexpr int kAngularSteps = 720;
	const double  h				= s_SmoothingLength.get();
	const double  dr			= h / kRadialSteps;
	const double  dTheta		= 2.0 * std::numbers::pi / kAngularSteps;

	double sumX = 0.0;
	double sumY = 0.0;
	for (int i = 0; i < kRadialSteps; ++i)
	{
		const double r		  = (i + 0.5) * dr; // midpoint rule avoids evaluating exactly at r = 0
		const float	 dWdr	  = TypeParam::Derivative(s_SmoothingLength, Scalars::distance{static_cast<float>(r)});
		const double areaTerm = static_cast<double>(dWdr) * r * dr;

		for (int j = 0; j < kAngularSteps; ++j)
		{
			const double theta = (j + 0.5) * dTheta;
			sumX += areaTerm * std::cos(theta) * dTheta;
			sumY += areaTerm * std::sin(theta) * dTheta;
		}
	}

	EXPECT_NEAR(sumX, 0.0, 1e-6);
	EXPECT_NEAR(sumY, 0.0, 1e-6);
}

TYPED_TEST(SmoothingKernelTest, MatchesCentralFiniteDifferenceOfKernel)
{
	// Cross-checks TypeParam::Derivative against a central finite difference of TypeParam::Value
	// itself - catches magnitude/sign bugs the symmetry-based integral above cannot.
	const Scalars::distance h{1.0f};
	constexpr float			eps = 1e-3f;

	for (float r = 0.1f; r < 1.0f; r += 0.1f)
	{
		const double finiteDifference
			= (static_cast<double>(TypeParam::Value(h, Scalars::distance{r + eps})) - static_cast<double>(TypeParam::Value(h, Scalars::distance{r - eps}))) / (2.0 * eps);
		const double analytic = static_cast<double>(TypeParam::Derivative(h, Scalars::distance{r}));

		EXPECT_NEAR(analytic, finiteDifference, 1e-3) << "For r = " << r;
	}
}

} // namespace GLEngine::Physics::SPH
