#include "areadirectintegrator.h"

#include "../core/specular.h"
#include "../lightsources/arealightsource.h"

#include <algorithm>

namespace
{
    constexpr size_t maxDepth = 5;
    constexpr double ambientIntensity = 0.2;

    bool isVisible(const Vector3D& point, const Vector3D& normal,
                   const Vector3D& lightPoint,
                   const std::vector<Shape*>& objects)
    {
        const Vector3D shadowOrigin = point + normal * Epsilon;
        const Vector3D toLight = lightPoint - shadowOrigin;
        const double shadowDistance = toLight.length();
        if (shadowDistance <= Epsilon)
            return false;

        // Measure maxT from the offset origin. The light and the infinite
        // ceiling share a plane, so this excludes the endpoint from occlusion.
        const Ray shadowRay(shadowOrigin, toLight / shadowDistance,
                            0, Epsilon, shadowDistance - Epsilon);

        for (const Shape* object : objects)
        {
            if (object->rayIntersectP(shadowRay))
                return false;
        }
        return true;
    }
}

AreaDirectIntegrator::AreaDirectIntegrator(Vector3D bgColor_) :
    Shader(bgColor_)
{ }

Vector3D AreaDirectIntegrator::computeColor(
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

    // Sample one point on each area light and add its visible contribution.
    for (const LightSource* light : lights)
    {
        const auto* areaLight = dynamic_cast<const AreaLightSource*>(light);
        if (areaLight == nullptr)
            continue;

        const double area = areaLight->getArea();
        if (area <= Epsilon)
            continue;

        const Vector3D lightPoint = areaLight->sampleLightPosition();
        const Vector3D toLight = lightPoint - hit.itsPoint;
        const double distance = toLight.length();
        if (distance <= 2.0 * Epsilon)
            continue;
        const Vector3D incomingDirection = toLight / distance;

        const double surfaceCosine = std::max(0.0, dot(normal, incomingDirection));
        const double lightCosine = std::max(
            0.0, -dot(incomingDirection, areaLight->getNormal().normalized()));

        if (surfaceCosine == 0.0 || lightCosine == 0.0)
            continue;
        if (!isVisible(hit.itsPoint, normal, lightPoint, objects))
            continue;

        const double geometry = surfaceCosine * lightCosine / (distance * distance);
        const double pdf = 1.0 / area;
        const Vector3D brdf = material.getReflectance(
            normal, outgoingDirection, incomingDirection);

        radiance += areaLight->getIntensity() * brdf * (geometry / pdf);
    }

    return radiance;
}
