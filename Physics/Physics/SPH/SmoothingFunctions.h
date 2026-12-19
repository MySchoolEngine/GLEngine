#pragma once

#include <Physics/SpatialTypes.h>

#include <glm/ext/scalar_constants.hpp>

#include <cmath>

// if you add new smoothing kernel here, add it to SmoothingFunctionsTest.cpp as well please

namespace GLEngine::Physics::SPH2D {

struct SmoothingKernel {
	[[nodiscard]] static float Value(const Scalars::distance smoothingLength, Scalars::distance distance)
	{
		// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
		// W_poly6, eq. 20 (2D normalization)
		const auto	volume = (glm::pi<float>() * std::pow(smoothingLength.get(), 8.f)) / 4.f;
		const float val	   = std::max(0.f, smoothingLength.get() * smoothingLength.get() - distance.get() * distance.get());
		return val * val * val / volume;
	}

	[[nodiscard]] static float Derivative(const Scalars::distance smoothingLength, const Scalars::distance distance)
	{
		// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
		// derivative of W_poly6, eq. 20
		if (distance >= smoothingLength)
			return 0;
		const float val	  = std::max(0.f, smoothingLength.get() * smoothingLength.get() - distance.get() * distance.get());
		const float scale = -24.f / (glm::pi<float>() * pow(smoothingLength.get(), 8.f));
		return scale * distance.get() * val * val; // minus to keep derivation positive
	}
};

struct SharpSmoothingKernel {
	[[nodiscard]] static float Value(const Scalars::distance smoothingLength, const Scalars::distance distance)
	{
		// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
		// W_spiky, eq. 21 but 2D with (h-r)^2 instead of the paper's (h-r)^3
		const float volume = (glm::pi<float>() * std::pow(smoothingLength.get(), 4.f)) / 6.f;
		const float value  = std::max(0.f, smoothingLength.get() - std::abs(distance.get()));
		return value * value / volume;
	}

	[[nodiscard]] static float Derivative(const Scalars::distance smoothingLength, const Scalars::distance distance)
	{
		// see Particle-Based Fluid Simulation for Interactive Applications by Muller 2003
		// derivative of W_spiky, eq. 21 (see Value)
		if (distance >= smoothingLength)
			return 0;

		const float scale = 12.f / (std::pow(smoothingLength.get(), 4.f) * glm::pi<float>());
		return (distance - smoothingLength).get() * scale;
	}
};

struct CubicSplineKernel {
	[[nodiscard]] static float Value(const Scalars::distance smoothingLength, const Scalars::distance distance)
	{
		// see Smoothed Particle Hydrodynamics Techniques for the Physics Based Simulation of Fluids and Solids 2019
		// eq. 4
		if (distance >= smoothingLength)
			return 0;
		const float q		= NormalizedDistance(smoothingLength, distance); // always positive
		const float sigma_2 = GetSigma_2(smoothingLength);
		if (q <= 0.5f)
		{
			return sigma_2 * (6.f * (std::pow(q, 3.f) - q * q) + 1);
		}
		else
		{
			return sigma_2 * (2 * std::pow((1 - q), 3.f));
		}
	}
	[[nodiscard]] static float Derivative(const Scalars::distance smoothingLength, const Scalars::distance distance)
	{
		if (distance >= smoothingLength)
			return 0;
		const float q		= NormalizedDistance(smoothingLength, distance); // always positive
		const float sigma_2 = GetSigma_2(smoothingLength);
		if (q <= 0.5f)
		{
			return sigma_2 * 6.f * (3.f * q * q - 2.f * q) / smoothingLength.get();
		}
		else
		{
			const float nominator = 1.f - q;
			return sigma_2 * -6.f * (nominator * nominator) / smoothingLength.get();
		}
	}

private:
	[[nodiscard]] static float NormalizedDistance(const Scalars::distance smoothingLength, const Scalars::distance distance)
	{
		return 1 / smoothingLength.get() * std::abs(distance.get());
	}
	[[nodiscard]] static float GetSigma_2(const Scalars::distance smoothingLength) { return 40.f / (7 * glm::pi<float>() * smoothingLength.get() * smoothingLength.get()); }
};

} // namespace GLEngine::Physics::SPH2D
