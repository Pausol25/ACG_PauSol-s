#include "whittedintegrator.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr size_t maxRayDepth = 5;

    Vector3D reflectDirection(const Vector3D& direction, const Vector3D& normal)
    {
        return (direction - 2.0 * dot(direction, normal) * normal).normalized();
    }

    double fresnelSchlick(double cosine, double refractionRatio)
    {
        const double ratio = (1.0 - refractionRatio) / (1.0 + refractionRatio);
        const double reflectanceAtNormalIncidence = ratio * ratio;
        return reflectanceAtNormalIncidence +
            (1.0 - reflectanceAtNormalIncidence) * std::pow(1.0 - cosine, 5.0);
    }

    Ray spawnSpecularRay(const Vector3D& point, const Vector3D& normal,
                         const Vector3D& direction, size_t depth)
    {
        const double normalSide = dot(direction, normal) >= 0.0 ? 1.0 : -1.0;
        return Ray(point + normal * (normalSide * Epsilon), direction, depth);
    }
}

WhittedIntegrator::WhittedIntegrator(Vector3D bgColor_) :
    Shader(bgColor_)
{ }

Vector3D WhittedIntegrator::computeColor(const Ray &r, const std::vector<Shape*> &objList,
                                         const std::vector<LightSource*> &lsList) const
{
    Intersection intersection;
    bool hasIntersection = false;
    Ray closestRay = r;

    for (const Shape* shape : objList)
    {
        if (shape->rayIntersect(closestRay, intersection))
            hasIntersection = true;
    }

    if (!hasIntersection)
        return bgColor;

    const Vector3D normal = intersection.normal.normalized();
    const Vector3D wo = -r.d;
    const Material& material = intersection.shape->getMaterial();
    Vector3D outgoingRadiance(0.0);

    if (material.hasTransmission() && r.depth < maxRayDepth)
    {
        const bool entering = dot(r.d, normal) < 0.0;
        const Vector3D interfaceNormal = entering ? normal : -normal;
        const double materialRatio = material.getIndexOfRefraction();
        const double refractionRatio = entering ? materialRatio : 1.0 / materialRatio;
        const double cosine = std::clamp(-dot(r.d, interfaceNormal), 0.0, 1.0);
        const double sinSquaredTransmitted =
            refractionRatio * refractionRatio * (1.0 - cosine * cosine);

        const Vector3D reflectionDirection = reflectDirection(r.d, interfaceNormal);
        const Ray reflectionRay = spawnSpecularRay(
            intersection.itsPoint, normal, reflectionDirection, r.depth + 1);
        const Vector3D reflectedRadiance =
            computeColor(reflectionRay, objList, lsList);

        if (sinSquaredTransmitted >= 1.0)
        {
            outgoingRadiance += reflectedRadiance;
        }
        else
        {
            const double transmittedCosine = std::sqrt(1.0 - sinSquaredTransmitted);
            const Vector3D transmissionDirection =
                (refractionRatio * r.d +
                 (refractionRatio * cosine - transmittedCosine) * interfaceNormal)
                    .normalized();
            const Ray transmissionRay = spawnSpecularRay(
                intersection.itsPoint, normal, transmissionDirection, r.depth + 1);
            const Vector3D transmittedRadiance =
                computeColor(transmissionRay, objList, lsList);

            const double reflectance = fresnelSchlick(cosine, refractionRatio);
            outgoingRadiance += reflectance * reflectedRadiance +
                (1.0 - reflectance) * transmittedRadiance;
        }
    }
    else if (material.hasSpecular() && r.depth < maxRayDepth)
    {
        const Vector3D reflectionDirection = reflectDirection(r.d, normal);
        const Ray reflectionRay = spawnSpecularRay(
            intersection.itsPoint, normal, reflectionDirection, r.depth + 1);
        outgoingRadiance += computeColor(reflectionRay, objList, lsList);
    }

    if (!material.hasDiffuseOrGlossy())
        return outgoingRadiance;

    constexpr double ambientIntensity = 0.1;
    outgoingRadiance += ambientIntensity * material.getDiffuseReflectance();

    for (const LightSource* light : lsList)
    {
        const auto* pointLight = dynamic_cast<const PointLightSource*>(light);
        if (pointLight == nullptr)
            continue;

        const Vector3D lightPosition = pointLight->sampleLightPosition();
        const Vector3D shadowOrigin = intersection.itsPoint + normal * Epsilon;
        const Vector3D toLight = lightPosition - shadowOrigin;
        const double distanceToLight = toLight.length();

        if (distanceToLight <= 2.0 * Epsilon)
            continue;

        const Vector3D wi = toLight / distanceToLight;
        const double cosine = std::max(0.0, dot(normal, wi));
        if (cosine == 0.0)
            continue;

        Ray shadowRay(shadowOrigin, wi, 0, Epsilon, distanceToLight - Epsilon);
        bool visible = true;
        for (const Shape* shape : objList)
        {
            if (shape->rayIntersectP(shadowRay))
            {
                visible = false;
                break;
            }
        }

        if (!visible)
            continue;

        const Vector3D incidentRadiance = pointLight->getIntensity() /
            (distanceToLight * distanceToLight);
        outgoingRadiance += material.getReflectance(normal, wo, wi) *
            incidentRadiance * cosine;
    }

    return outgoingRadiance;
}
