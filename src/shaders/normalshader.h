#ifndef NORMALSHADER_H
#define NORMALSHADER_H

#include "shader.h"

class NormalShader : public Shader
{
public:
    NormalShader();
    explicit NormalShader(Vector3D bgColor_);

    Vector3D computeColor(const Ray &r,
                         const std::vector<Shape*> &objList,
                         const std::vector<LightSource*> &lsList) const override;
};

#endif // NORMALSHADER_H
