#include "neeintegrator.h"

#include "../core/hemisphericalsampler.h"
#include "../lightsources/arealightsource.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr size_t maxDepth = 5;
    constexpr double pi = 3.14159265358979323846;

    bool isVisible(const Vector3D& point, const Vector3D& normal,
                   const Vector3D& lightPoint,
                   const std::vector<Shape*>& objects)
    {
        const Vector3D shadowOrigin = point + normal * Epsilon;
        const Vector3D toLight = lightPoint - shadowOrigin;
        const double shadowDistance = toLight.length();
        if (shadowDistance <= Epsilon)
            return false;

        const Ray shadowRay(shadowOrigin, toLight / shadowDistance,
                            0, Epsilon, shadowDistance - Epsilon);

        for (const Shape* object : objects)
        {
            if (object->rayIntersectP(shadowRay))
                return false;
        }
        return true;
    }

    Vector3D reflectedDirection(const Vector3D& direction, const Vector3D& normal)
    {
        return (direction - 2.0 * dot(direction, normal) * normal).normalized();
    }

    Ray makeSpecularRay(const Vector3D& point, const Vector3D& normal,
                        const Vector3D& direction, size_t depth)
    {
        const double side = dot(direction, normal) >= 0.0 ? 1.0 : -1.0;
        return Ray(point + normal * (side * Epsilon), direction,
                   depth, Epsilon, INFINITY, true);
    }
}

NEEIntegrator::NEEIntegrator(Vector3D bgColor_) :
    Shader(bgColor_)
{ }

Vector3D NEEIntegrator::computeColor(
    const Ray& ray, const std::vector<Shape*>& objects,
    const std::vector<LightSource*>& lights) const
{
    // Algorithm 2, lines 1-5: ComputeRadiance.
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
    Vector3D emittedRadiance(0.0);
    if (material.isEmissive())
    {
        // The area-light sample already counts emission after diffuse bounces.
        // Add it here for camera rays and after mirror/transmission events.
        if (ray.depth == 0 || ray.specularBounce)
            emittedRadiance = material.getEmissiveRadiance();
    }

    return emittedRadiance + reflectedRadiance(hit, ray, objects, lights);
}

Vector3D NEEIntegrator::reflectedRadiance(
    const Intersection& hit, const Ray& ray,
    const std::vector<Shape*>& objects,
    const std::vector<LightSource*>& lights) const
{
    // Task 4.3.3: mirror rays reflect and transmissive rays refract.
    const Material& material = hit.shape->getMaterial();
    const Vector3D normal = hit.normal.normalized();

    if (material.hasTransmission())
    {
        if (ray.depth >= maxDepth)
            return Vector3D(0.0);

        const bool entering = dot(ray.d, normal) < 0.0;
        const Vector3D interfaceNormal = entering ? normal : -normal;
        const double eta = entering
            ? material.getIndexOfRefraction()
            : 1.0 / material.getIndexOfRefraction();
        const double cosine = std::clamp(-dot(ray.d, interfaceNormal), 0.0, 1.0);
        const double discriminant = 1.0 - eta * eta * (1.0 - cosine * cosine);

        Vector3D direction;
        if (discriminant < 0.0)
        {
            // Total internal reflection.
            direction = reflectedDirection(ray.d, interfaceNormal);
        }
        else
        {
            direction = (eta * ray.d +
                (eta * cosine - std::sqrt(discriminant)) * interfaceNormal).normalized();
        }

        const Ray nextRay = makeSpecularRay(
            hit.itsPoint, normal, direction, ray.depth + 1);
        return computeColor(nextRay, objects, lights);
    }

    if (material.hasSpecular())
    {
        if (ray.depth >= maxDepth)
            return Vector3D(0.0);

        const Vector3D direction = reflectedDirection(ray.d, normal);
        const Ray nextRay = makeSpecularRay(
            hit.itsPoint, normal, direction, ray.depth + 1);
        return computeColor(nextRay, objects, lights);
    }

    if (!material.hasDiffuseOrGlossy())
        return Vector3D(0.0);

    const Vector3D outgoingDirection = -ray.d;
    return directRadiance(hit, outgoingDirection, objects, lights) +
        indirectRadiance(hit, ray, objects, lights);
}

Vector3D NEEIntegrator::directRadiance(
    const Intersection& hit, const Vector3D& outgoingDirection,
    const std::vector<Shape*>& objects,
    const std::vector<LightSource*>& lights) const
{
    // Algorithm 2, lines 12-17: sample the area light and test visibility.
    const Material& material = hit.shape->getMaterial();
    const Vector3D normal = hit.normal.normalized();
    Vector3D radiance(0.0);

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

Vector3D NEEIntegrator::indirectRadiance(
    const Intersection& hit, const Ray& ray,
    const std::vector<Shape*>& objects,
    const std::vector<LightSource*>& lights) const
{
    // Algorithm 2, lines 18-27: sample the hemisphere and trace one more ray.
    if (ray.depth >= maxDepth)
        return Vector3D(0.0);

    const Material& material = hit.shape->getMaterial();
    const Vector3D normal = hit.normal.normalized();
    HemisphericalSampler sampler;
    const Vector3D incomingDirection = sampler.getSample(normal);
    const double cosine = std::max(0.0, dot(normal, incomingDirection));
    if (cosine == 0.0)
        return Vector3D(0.0);

    const double pdf = 1.0 / (2.0 * pi);
    const Ray nextRay(hit.itsPoint + normal * Epsilon,
                      incomingDirection, ray.depth + 1);
    const Vector3D incomingRadiance = computeColor(nextRay, objects, lights);
    const Vector3D brdf = material.getReflectance(
        normal, -ray.d, incomingDirection);

    return incomingRadiance * brdf * (cosine / pdf);
}
