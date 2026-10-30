#include "hemisphericaldirectintegrator.h"

#include "../core/hemisphericalsampler.h"
#include "../core/specular.h"

#include <algorithm>

namespace
{
    constexpr size_t maxDepth = 5;
    constexpr double pi = 3.14159265358979323846;
    constexpr double ambientIntensity = 0.2;
}

HemisphericalDirectIntegrator::HemisphericalDirectIntegrator(Vector3D bgColor_) :
    Shader(bgColor_)
{ }

Vector3D HemisphericalDirectIntegrator::computeColor(
    const Ray& ray, const std::vector<Shape*>& objects,
    const std::vector<LightSource*>& lights) const
{
    // IntersectScene(ray): find the closest object hit by this ray.
    Intersection hit;
    Ray closestRay = ray;
    bool foundHit = false;

    for (const Shape* object : objects)
    {
        if (object->rayIntersect(closestRay, hit))
            foundHit = true;
    }

    if (!foundHit)
        return bgColor;

    const Material& material = hit.shape->getMaterial();
    if (material.isEmissive())
        return material.getEmissiveRadiance();

    const Vector3D normal = hit.normal.normalized();

    // Follow mirror and refractive rays in the new Cornell Box scene.
    Vector3D specularDirection;
    if (getSpecularDirection(material, ray, normal, specularDirection))
    {
        if (ray.depth >= maxDepth)
            return Vector3D(0.0);

        const Ray nextRay = makeSpecularRay(
            hit.itsPoint, normal, specularDirection, ray.depth + 1);
        return computeColor(nextRay, objects, lights);
    }

    const Vector3D outgoingDirection = -ray.d;
    Vector3D radiance = ambientIntensity * material.getDiffuseReflectance();

    // Sample one direction on the hemisphere. The outer raytrace loop repeats
    // this spp times and averages the results for the pixel.
    HemisphericalSampler sampler;
    const Vector3D incomingDirection = sampler.getSample(normal);
    const double cosine = std::max(0.0, dot(normal, incomingDirection));
    if (cosine == 0.0)
        return radiance;

    const double pdf = 1.0 / (2.0 * pi);
    const Ray lightRay(hit.itsPoint + normal * Epsilon, incomingDirection);
    Intersection lightHit;
    Ray closestLightRay = lightRay;
    bool foundLight = false;

    for (const Shape* object : objects)
    {
        if (object->rayIntersect(closestLightRay, lightHit))
            foundLight = true;
    }

    if (foundLight && lightHit.shape->getMaterial().isEmissive())
    {
        const Vector3D brdf = material.getReflectance(
            normal, outgoingDirection, incomingDirection);
        radiance += lightHit.shape->getMaterial().getEmissiveRadiance() *
            brdf * (cosine / pdf);
    }

    return radiance;
}
