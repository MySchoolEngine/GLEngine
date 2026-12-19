#version 430
#extension GL_ARB_bindless_texture : require

#define PI 3.14159265359

out vec4 FragColor;
in vec2	 TexCoords;

// 10px = 1 cm

#include "Particle.glsl"

uniform int numParticles;
uniform float DensityRadius; // [mm]
uniform uvec2 Dimensions;
uniform float PressureMultiplier;
uniform float ParticleMass;
uniform float TargetDensity;

layout(std140, binding = 5) buffer particlesUBO
{
	Particle particles[1000];
};

bool isInEps(float x)
{
	return abs(x) < 0.1 * TargetDensity;
}

#include "ParticleCalculations.glsl"

void main()
{
	const vec2 pos = vec2(TexCoords.x, 1.f-TexCoords.y) * vec2(Dimensions);
	const float density = GetLocalDensity(pos);
	const float delta = density - TargetDensity;

	if (isInEps(delta))
	{
		FragColor = vec4(1, 1, 1, 0.5);
	}
	else if (delta > 0.0)
	{
		const float t = clamp(delta / TargetDensity, 0.0, 1.0);
		FragColor = vec4(t, 0, 0, 0.5);
	}
	else
	{
		const float t = clamp(-delta / TargetDensity, 0.0, 1.0);
		FragColor = vec4(0, 0, t, 0.5);
	}

	
	/*const float pressure = ConvertDensityToPressure(density);
	if(isInEps(pressure - TargetDensity))
	{
		FragColor = vec4(1,1,1,0.5);
	}
	else if(pressure>0)
	{
		FragColor = vec4(pressure,0,0,0.5);
	}
	else if(pressure == 0.f)
	{
		FragColor = vec4(0,0,0,0); 
	}
	else
	{
		FragColor = vec4(0,0,-pressure,0.5);
	}*/

	/*FragColor = vec4(0,0,0,0);
	{
		vec2 center = vec2(300, 100);// vec2(400, 300);
		const float dst = distance(center, pos);
		if(dst <= DensityRadius)
		{
			float derivative = SmoothingKernelDerivative(DensityRadius, dst) * 100000;
			FragColor = vec4(-derivative, derivative, 0, 0.5);
		}
	}
	{
		vec2 pointForSmoothing = vec2(100, 100);
		const float dst = distance(pointForSmoothing, pos);
		if(dst <= DensityRadius)
		{
			float smoothing = SmoothingKernel(DensityRadius, dst) * 10000;
			FragColor = vec4(-smoothing, smoothing, 0, 0.5);
		}
	}
	*/

}