#ifndef SPECULAR_H
#define SPECULAR_H

#include <algorithm>
#include <cmath>

#include "ray.h"
#include "../materials/material.h"

inline bool getSpecularDirection(const Material& material, const Ray& ray,
                                const Vector3D& normal,
                                Vector3D& direction)
{
    if (material.hasTransmission())
    {
        const bool entering = dot(ray.d, normal) < 0.0;
        const Vector3D interfaceNormal = entering ? normal : -normal;
        const double eta = entering
            ? material.getIndexOfRefraction()
            : 1.0 / material.getIndexOfRefraction();
        const double cosine = std::clamp(-dot(ray.d, interfaceNormal), 0.0, 1.0);
        const double discriminant = 1.0 - eta * eta * (1.0 - cosine * cosine);

        if (discriminant < 0.0)
        {
            direction = (ray.d - 2.0 * dot(ray.d, interfaceNormal) *
                         interfaceNormal).normalized();
        }
        else
        {
            direction = (eta * ray.d +
                (eta * cosine - std::sqrt(discriminant)) * interfaceNormal).normalized();
        }
        return true;
    }

    if (material.hasSpecular())
    {
        direction = (ray.d - 2.0 * dot(ray.d, normal) * normal).normalized();
        return true;
    }

    return false;
}

inline Ray makeSpecularRay(const Vector3D& point, const Vector3D& normal,
                           const Vector3D& direction, size_t depth)
{
    const double side = dot(direction, normal) >= 0.0 ? 1.0 : -1.0;
    return Ray(point + normal * (side * Epsilon), direction,
               depth, Epsilon, INFINITY, true);
}

#endif // SPECULAR_H
