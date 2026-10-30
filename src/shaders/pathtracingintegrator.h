#ifndef PATHTRACINGINTEGRATOR_H
#define PATHTRACINGINTEGRATOR_H

#include "shader.h"

class PathTracingIntegrator : public Shader
{
public:
    explicit PathTracingIntegrator(Vector3D bgColor_);

    Vector3D computeColor(const Ray& r,
                         const std::vector<Shape*>& objList,
                         const std::vector<LightSource*>& lsList) const override;
};

#endif // PATHTRACINGINTEGRATOR_H
