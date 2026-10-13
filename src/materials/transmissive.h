#ifndef TRANSMISSIVEMATERIAL_H
#define TRANSMISSIVEMATERIAL_H

#include "material.h"

class Transmissive : public Material
{
public:
    explicit Transmissive(double refractionRatio);

    Vector3D getReflectance(const Vector3D& n, const Vector3D& wo,
                            const Vector3D& wi) const override;
    double getIndexOfRefraction() const override;
    Vector3D getDiffuseReflectance() const override;

    bool hasSpecular() const override { return true; }
    bool hasTransmission() const override { return true; }
    bool hasDiffuseOrGlossy() const override { return false; }
    bool isEmissive() const override { return false; }

private:
    double refractionRatio;
};

#endif // TRANSMISSIVEMATERIAL_H
