#include "pathtracingintegrator.h"

#include "../core/hemisphericalsampler.h"
#include "../core/specular.h"

#include <algorithm>

namespace
{
    constexpr size_t maxDepth = 5;
    constexpr double pi = 3.14159265358979323846;
}

PathTracingIntegrator::PathTracingIntegrator(Vector3D bgColor_) :
    Shader(bgColor_)
{ }

Vector3D PathTracingIntegrator::computeColor(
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
    Vector3D radiance(0.0);
    if (material.isEmissive())
        radiance = material.getEmissiveRadiance();

    // Delta materials follow their single reflected or refracted direction.
    Vector3D specularDirection;
    if (getSpecularDirection(material, ray, hit.normal.normalized(),
                             specularDirection))
    {
        if (ray.depth >= maxDepth)
            return radiance;

        const Ray nextRay = makeSpecularRay(
            hit.itsPoint, hit.normal.normalized(), specularDirection,
            ray.depth + 1);
        return radiance + computeColor(nextRay, objects, lights);
    }

    if (ray.depth >= maxDepth)
        return radiance;

    // Sample one hemisphere direction, then follow that path recursively.
    const Vector3D normal = hit.normal.normalized();
    HemisphericalSampler sampler;
    const Vector3D incomingDirection = sampler.getSample(normal);
    const double cosine = std::max(0.0, dot(normal, incomingDirection));
    if (cosine == 0.0)
        return radiance;

    const double pdf = 1.0 / (2.0 * pi);
    const Ray nextRay(hit.itsPoint + normal * Epsilon,
                      incomingDirection, ray.depth + 1);
    const Vector3D incomingRadiance = computeColor(nextRay, objects, lights);
    const Vector3D brdf = material.getReflectance(
        normal, -ray.d, incomingDirection);

    radiance += incomingRadiance * brdf * (cosine / pdf);
    return radiance;
}
