#include "ray.h"

Ray::Ray() : minT(0.001), maxT(INFINITY), depth(0), specularBounce(false)
{}

Ray::Ray(const Vector3D &ori, const Vector3D &dir, size_t dep, double start,
         double end, bool specularBounce_)
         : o(ori), d(dir), minT(start), maxT(end), depth(dep),
           specularBounce(specularBounce_)
{}

std::string Ray::toString() const
{
    std::ostringstream out;
    out << "origin: " << o << std::endl;
    out << "direction: " << d << std::endl;
    out << "minT = " << minT << ", maxT = " << maxT << std::endl;
    return out.str();
}

std::ostream &operator<<(std::ostream &out, const Ray &r)
{
    out << r.toString();
    return out;
}

