// UPF - Advanced Computer Graphics
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>

#include "core/film.h"
#include "core/matrix4x4.h"
#include "core/ray.h"
#include "core/scene.h"
#include "core/utils.h"

#include "cameras/perspective.h"

#include "materials/emissive.h"
#include "materials/mirror.h"
#include "materials/phong.h"
#include "materials/transmissive.h"

#include "shapes/infiniteplan.h"
#include "shapes/sphere.h"
#include "shapes/square.h"

#include "shaders/areadirectintegrator.h"
#include "shaders/hemisphericaldirectintegrator.h"
#include "shaders/neeintegrator.h"
#include "shaders/pathtracingintegrator.h"

void encodeFilmForBmp(Film& film)
{
    for (size_t row = 0; row < film.getHeight(); ++row)
    {
        for (size_t col = 0; col < film.getWidth(); ++col)
        {
            Vector3D color = film.getPixelValue(col, row);
            color.x = static_cast<float>(std::clamp(
                static_cast<double>(color.x), 0.0, 1.0));
            color.y = static_cast<float>(std::clamp(
                static_cast<double>(color.y), 0.0, 1.0));
            color.z = static_cast<float>(std::clamp(
                static_cast<double>(color.z), 0.0, 1.0));
            film.setPixelValue(col, row, color);
        }
    }
}

void buildSceneCornellBox(Camera*& camera, Film& film, Scene& scene,
                          bool useMirrorAndTransmission)
{
    // Camera.
    const Matrix4x4 cameraToWorld = Matrix4x4::translate(Vector3D(0, 0, -3));
    const double fov = Utils::degreesToRadians(60.0);
    camera = new PerspectiveCamera(cameraToWorld, fov, film);

    // Materials.
    Material* redDiffuse = new Phong(Vector3D(0.7, 0.2, 0.3), Vector3D(0.0), 100);
    Material* greenDiffuse = new Phong(Vector3D(0.2, 0.7, 0.3), Vector3D(0.0), 100);
    Material* greyDiffuse = new Phong(Vector3D(0.8), Vector3D(0.0), 100);
    Material* blueGlossy = new Phong(
        Vector3D(0.2, 0.3, 0.5), Vector3D(0.8, 0.7, 0.5), 20);
    Material* cyanDiffuse = new Phong(Vector3D(0.2, 0.8, 0.8), Vector3D(0.0), 100);
    Material* emissive = new Emissive(Vector3D(25.0), Vector3D(0.5));
    Material* mirror = new Mirror();
    Material* transmissive = new Transmissive(0.7);

    // Cornell Box walls and ceiling light.
    const double offset = 3.0;
    scene.AddObject(new InfinitePlan(
        Vector3D(-offset - 1, 0, 0), Vector3D(1, 0, 0), redDiffuse));
    scene.AddObject(new InfinitePlan(
        Vector3D(offset + 1, 0, 0), Vector3D(-1, 0, 0), greenDiffuse));
    scene.AddObject(new InfinitePlan(
        Vector3D(0, offset, 0), Vector3D(0, -1, 0), greyDiffuse));
    scene.AddObject(new InfinitePlan(
        Vector3D(0, -offset, 0), Vector3D(0, 1, 0), greyDiffuse));
    scene.AddObject(new InfinitePlan(
        Vector3D(0, 0, 3 * offset), Vector3D(0, 0, -1), greyDiffuse));
    scene.AddObject(new Square(
        Vector3D(-1, 3, 3), Vector3D(2, 0, 0), Vector3D(0, 0, 2),
        Vector3D(0, -1, 0), emissive));

    // Tasks 4.2 and 4.3.1/4.3.3 use the new Cornell Box materials.
    // Task 4.3.2 uses only Phong materials, as specified in the guide.
    const double radius = 1.0;
    Matrix4x4 rightSphereTransform = Matrix4x4::translate(
        Vector3D(1.5, -offset + radius, 6));
    scene.AddObject(new Sphere(radius, rightSphereTransform, blueGlossy));

    Matrix4x4 leftSphereTransform = Matrix4x4::translate(
        Vector3D(-1.5, -offset + 3 * radius, 4));
    Material* leftSphereMaterial = useMirrorAndTransmission
        ? transmissive : blueGlossy;
    scene.AddObject(new Sphere(radius, leftSphereTransform, leftSphereMaterial));

    Material* panelMaterial = useMirrorAndTransmission ? mirror : cyanDiffuse;
    scene.AddObject(new Square(
        Vector3D(offset + 0.999, -offset - 0.2, 3),
        Vector3D(0, 4, 0), Vector3D(0, 0, 2), Vector3D(-1, 0, 0),
        panelMaterial));
}

void raytrace(Camera* camera, Shader* shader, Film& film,
              const Scene& scene, size_t samplesPerPixel)
{
    const size_t width = film.getWidth();
    const size_t height = film.getHeight();

    // Annex Algorithm 3: average spp camera paths for every pixel.
    for (size_t row = 0; row < height; ++row)
    {
        Utils::printProgress(static_cast<double>(row) / height);

        for (size_t col = 0; col < width; ++col)
        {
            Vector3D pixelColor(0.0);
            const double u = (col + 0.5) / width;
            const double v = (row + 0.5) / height;

            for (size_t sample = 0; sample < samplesPerPixel; ++sample)
            {
                const Ray cameraRay = camera->generateRay(u, v);
                pixelColor += shader->computeColor(
                    cameraRay, *scene.objectsList, *scene.LightSourceList);
            }

            pixelColor /= static_cast<double>(samplesPerPixel);
            film.setPixelValue(col, row, pixelColor);
        }
    }
}

int main(int argc, char* argv[])
{
    Film film(720, 512);
    Scene scene;
    Camera* camera = nullptr;
    const Vector3D background(0.0);

    // Select the lab task and spp from the command line:
    // ACG.exe 433 256 renders Task 4.3.3 with 256 samples per pixel.
    const int task = argc > 1 ? std::stoi(argv[1]) : 433;
    const size_t samplesPerPixel = argc > 2
        ? static_cast<size_t>(std::stoul(argv[2]))
        : 256;

    // Task 4.3.2 is the only Phong-only scene in the guide.
    const bool useMirrorAndTransmission = task != 432;
    buildSceneCornellBox(camera, film, scene, useMirrorAndTransmission);

    Shader* shader = nullptr;
    switch (task)
    {
    case 421:
        shader = new HemisphericalDirectIntegrator(background);
        break;
    case 422:
        shader = new AreaDirectIntegrator(background);
        break;
    case 431:
        shader = new PathTracingIntegrator(background);
        break;
    case 432:
    case 433:
        shader = new NEEIntegrator(background);
        break;
    default:
        std::cerr << "Choose task 421, 422, 431, 432, or 433.\n";
        return 1;
    }

    const auto start = std::chrono::steady_clock::now();
    raytrace(camera, shader, film, scene, samplesPerPixel);
    const auto stop = std::chrono::steady_clock::now();

    film.saveEXR();
    encodeFilmForBmp(film);
    film.save();

    const double renderTime = std::chrono::duration<double>(stop - start).count();
    std::cout << "Render time: " << renderTime << " seconds\n";
    return 0;
}
