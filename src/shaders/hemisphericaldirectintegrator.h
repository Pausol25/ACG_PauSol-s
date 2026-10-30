#ifndef HEMISPHERICALDIRECTINTEGRATOR_H
#define HEMISPHERICALDIRECTINTEGRATOR_H

#include "shader.h"

class HemisphericalDirectIntegrator : public Shader
{
public:
    explicit HemisphericalDirectIntegrator(Vector3D bgColor_);

    Vector3D computeColor(const Ray& r,
                         const std::vector<Shape*>& objList,
                         const std::vector<LightSource*>& lsList) const override;

};

#endif // HEMISPHERICALDIRECTINTEGRATOR_H
