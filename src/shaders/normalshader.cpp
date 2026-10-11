#include "normalshader.h"

NormalShader::NormalShader() :
    Shader(Vector3D(0.0))
{ }

NormalShader::NormalShader(Vector3D bgColor_) :
    Shader(bgColor_)
{ }

Vector3D NormalShader::computeColor(const Ray &r, const std::vector<Shape*> &objList,
                                    const std::vector<LightSource*> &) const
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

    return (intersection.normal + Vector3D(1.0)) / 2.0;
}
