#ifndef NEEINTEGRATOR_H
#define NEEINTEGRATOR_H

#include "shader.h"

class Intersection;

class NEEIntegrator : public Shader
{
public:
    explicit NEEIntegrator(Vector3D bgColor_);

    Vector3D computeColor(const Ray& r,
                         const std::vector<Shape*>& objList,
                         const std::vector<LightSource*>& lsList) const override;

private:
    Vector3D reflectedRadiance(const Intersection& hit, const Ray& ray,
                               const std::vector<Shape*>& objects,
                               const std::vector<LightSource*>& lights) const;

    Vector3D directRadiance(const Intersection& hit, const Vector3D& outgoingDirection,
                            const std::vector<Shape*>& objects,
                            const std::vector<LightSource*>& lights) const;

    Vector3D indirectRadiance(const Intersection& hit, const Ray& ray,
                              const std::vector<Shape*>& objects,
                              const std::vector<LightSource*>& lights) const;
};

#endif // NEEINTEGRATOR_H
