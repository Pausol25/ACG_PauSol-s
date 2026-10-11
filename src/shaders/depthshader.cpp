#include "depthshader.h"

#include <algorithm>

DepthShader::DepthShader() :
    color(Vector3D(1, 0, 0))
{ }

DepthShader::DepthShader(Vector3D hitColor_, double maxDist_, Vector3D bgColor_) :
    Shader(bgColor_), maxDist(maxDist_), color(hitColor_)
{ }

Vector3D DepthShader::computeColor(const Ray &r, const std::vector<Shape*> &objList, const std::vector<LightSource*> &) const
{
    Intersection intersection;
    bool hasIntersection = false;

    for (const Shape* shape : objList)
    {
        if (shape->rayIntersect(r, intersection))
            hasIntersection = true;
    }

    if (!hasIntersection)
        return bgColor;

    const double hitDistance = (intersection.itsPoint - r.o).length();
    const double intensity = std::max(1.0 - hitDistance / maxDist, 0.0);
    return color * intensity;
}
