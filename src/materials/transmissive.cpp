#include "transmissive.h"

#include <cmath>
#include <stdexcept>

Transmissive::Transmissive(double refractionRatio_) :
    refractionRatio(refractionRatio_)
{
    if (!std::isfinite(refractionRatio) || refractionRatio <= 0.0)
        throw std::invalid_argument("The refraction ratio must be a finite positive value.");
}

Vector3D Transmissive::getReflectance(const Vector3D&, const Vector3D&,
                                     const Vector3D&) const
{
    return Vector3D(0.0);
}

double Transmissive::getIndexOfRefraction() const
{
    return refractionRatio;
}

Vector3D Transmissive::getDiffuseReflectance() const
{
    return Vector3D(0.0);
}
