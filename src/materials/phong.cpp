#include "phong.h"

#include <algorithm>
#include <cmath>
#include <iostream>

Phong::Phong()
{ }

Phong::Phong(Vector3D Kd_, Vector3D Ks_, float alpha_):
rho_d(Kd_), Ks(Ks_), alpha(alpha_){}


Vector3D Phong::getReflectance(const Vector3D& n, const Vector3D& wo,
    const Vector3D& wi) const
{
    constexpr double pi = 3.1416;

    // Ideal reflected direction of the incoming light.
    const Vector3D reflectionDirection = 2.0 * dot(n, wi) * n - wi;
    const double specularAlignment = std::max(0.0, dot(wo, reflectionDirection));
    const double specularFactor = std::pow(specularAlignment, alpha);

    // Normalized Phong specular term from Task 4.1.
    const double specularNormalization = (alpha + 2.0) / (2.0 * pi);

    return rho_d / pi + Ks * (specularNormalization * specularFactor);
}

double Phong::getIndexOfRefraction() const
{
    std::cout << "Warning! Calling \"Material::getIndexOfRefraction()\" for a non-transmissive material"
              << std::endl;

    return -1;
}


Vector3D Phong::getEmissiveRadiance() const
{
    return Vector3D(0.0);
}


Vector3D Phong::getDiffuseReflectance() const
{
    return rho_d;
}
