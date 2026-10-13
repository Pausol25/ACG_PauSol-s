#include "mirror.h"

Vector3D Mirror::getReflectance(const Vector3D&, const Vector3D&,
                                const Vector3D&) const
{
    return Vector3D(0.0);
}

Vector3D Mirror::getDiffuseReflectance() const
{
    return Vector3D(0.0);
}
