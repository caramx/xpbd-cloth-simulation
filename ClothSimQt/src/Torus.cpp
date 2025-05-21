#include "Torus.h"
#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <cmath>
#include <iostream>
#include <ngl/SimpleVAO.h>

namespace ngl
{

//----------------------------------------------------------------------------------------------------------------------
/// @brief Default constructor for the Torus class
//----------------------------------------------------------------------------------------------------------------------
Torus::Torus()
{
}

//----------------------------------------------------------------------------------------------------------------------
/// @brief Creates a VAO and uploads vertex data to the GPU
/// @param[in] _name The name to register the VAO under with the VAOPrimitives class
/// @param[in] _data The vector of vertex data to upload
/// @param[in] _mode The OpenGL primitive draw mode (e.g., GL_TRIANGLES)
/// @note This function uses ngl::SimpleVAO to store the geometry on the GPU
//----------------------------------------------------------------------------------------------------------------------
void Torus::createVAO(std::string_view _name, const std::vector<vertData> &_data, const GLenum _mode) noexcept
{
    auto vao = VAOFactory::createVAO("simpleVAO", _mode);
    vao->bind();

    vao->setData(SimpleVAO::VertexData(_data.size() * sizeof(vertData), _data[0].x));

    vao->setVertexAttributePointer(0, 3, GL_FLOAT, sizeof(vertData), 0);   // Position
    vao->setVertexAttributePointer(1, 3, GL_FLOAT, sizeof(vertData), 3);   // Normal
    vao->setVertexAttributePointer(2, 2, GL_FLOAT, sizeof(vertData), 6);   // UV

    vao->setNumIndices(_data.size());
    vao->unbind();

    VAOPrimitives::addToPrimitives(_name, std::move(vao));
}

//----------------------------------------------------------------------------------------------------------------------
/// @brief Generates torus geometry and stores it in a VAO
/// @param[in] _name Name to register geometry in VAOPrimitives
/// @param[in] _minorRadius Inner ring radius
/// @param[in] _majorRadius Outer torus radius
/// @param[in] _nSides Number of sides per ring segment
/// @param[in] _nRings Number of rings
/// @param[in] _flipTX Whether to flip texture coordinates
/// @returns A vector of triangle vertex arrays (Vec3 triplets)
/// @note Also uploads the geometry to the GPU using a VAO
//----------------------------------------------------------------------------------------------------------------------
std::vector<std::array<Vec3, 3>> Torus::createTorus(std::string_view _name, Real _minorRadius, Real _majorRadius, unsigned int _nSides, unsigned int _nRings, bool _flipTX) noexcept
{
    Real iradius = _minorRadius;
    Real oradius = _majorRadius;
    Real phi, psi, dpsi, dphi;
    Real spsi, cpsi, sphi, cphi;

    // Enforce minimum sides/rings
    if (_nSides < 1)
        _nSides = 1;
    if (_nRings < 1)
        _nRings = 1;

    // Increment to allow closure
    _nSides++;
    _nRings++;

    // Allocate buffers
    std::unique_ptr<Real[]> vertex(new Real[3 * _nSides * _nRings]);
    std::unique_ptr<Real[]> normal(new Real[3 * _nSides * _nRings]);
    std::unique_ptr<Real[]> uv(new Real[2 * _nSides * _nRings * 2]);

    dpsi = 2.0f * static_cast<Real>(M_PI) / (_nRings - 1);
    dphi = -2.0f * static_cast<Real>(M_PI) / (_nSides - 1);

    Real uStep = 1.0f / _nRings;
    Real vStep = 1.0f / _nSides;
    Real tu = 0.0f;
    Real tv = 0.0f;

    // Precompute vertex positions, normals, and UVs
    for (unsigned int j = 0; j < _nRings; ++j)
    {
        cpsi = cosf(psi);
        spsi = sinf(psi);
        phi = 0.0f;

        for (unsigned int i = 0; i < _nSides; ++i)
        {
            unsigned int offset = 3 * (j * _nSides + i);
            cphi = cosf(phi);
            sphi = sinf(phi);

            // Position
            vertex[offset] = cpsi * (oradius + cphi * iradius);
            vertex[offset + 1] = spsi * (oradius + cphi * iradius);
            vertex[offset + 2] = sphi * iradius;

            // Normal
            normal[offset] = cpsi * cphi;
            normal[offset + 1] = spsi * cphi;
            normal[offset + 2] = sphi;

            // UV coordinates
            if (_flipTX)
            {
                uv[offset] = tv;
                uv[offset + 1] = tu;
            }
            else
            {
                uv[offset] = tu;
                uv[offset + 1] = tv;
            }

            tu += uStep;
            phi += dphi;
        }
        tu = 0.0f;
        tv += vStep;
        psi += dpsi;
    }

    // Build triangle vertex data
    std::vector<vertData> data;
    vertData d;

    for (unsigned int i = 0; i < _nSides - 1; ++i)
    {
        for (unsigned int j = 0; j < _nRings - 1; ++j)
        {
            unsigned int offset = 3 * (j * _nSides + i);

            // Triangle 1
            d.u = uv[offset];
            d.v = uv[offset + 1];
            d.nx = normal[offset];
            d.ny = normal[offset + 1];
            d.nz = normal[offset + 2];
            d.x = vertex[offset];
            d.y = vertex[offset + 1];
            d.z = vertex[offset + 2];
            data.push_back(d);

            d.u = uv[offset + 3];
            d.v = uv[offset + 4];
            d.nx = normal[offset + 3];
            d.ny = normal[offset + 4];
            d.nz = normal[offset + 5];
            d.x = vertex[offset + 3];
            d.y = vertex[offset + 4];
            d.z = vertex[offset + 5];
            data.push_back(d);

            d.u = uv[offset + 3 * _nSides + 3];
            d.v = uv[offset + 3 * _nSides + 4];
            d.nx = normal[offset + 3 * _nSides + 3];
            d.ny = normal[offset + 3 * _nSides + 4];
            d.nz = normal[offset + 3 * _nSides + 5];
            d.x = vertex[offset + 3 * _nSides + 3];
            d.y = vertex[offset + 3 * _nSides + 4];
            d.z = vertex[offset + 3 * _nSides + 5];
            data.push_back(d);

            // Triangle 2
            d.u = uv[offset];
            d.v = uv[offset + 1];
            d.nx = normal[offset];
            d.ny = normal[offset + 1];
            d.nz = normal[offset + 2];
            d.x = vertex[offset];
            d.y = vertex[offset + 1];
            d.z = vertex[offset + 2];
            data.push_back(d);

            d.u = uv[offset + 3 * _nSides + 3];
            d.v = uv[offset + 3 * _nSides + 4];
            d.nx = normal[offset + 3 * _nSides + 3];
            d.ny = normal[offset + 3 * _nSides + 4];
            d.nz = normal[offset + 3 * _nSides + 5];
            d.x = vertex[offset + 3 * _nSides + 3];
            d.y = vertex[offset + 3 * _nSides + 4];
            d.z = vertex[offset + 3 * _nSides + 5];
            data.push_back(d);

            d.u = uv[offset + 3 * _nSides];
            d.v = uv[offset + 3 * _nSides + 1];
            d.nx = normal[offset + 3 * _nSides];
            d.ny = normal[offset + 3 * _nSides + 1];
            d.nz = normal[offset + 3 * _nSides + 2];
            d.x = vertex[offset + 3 * _nSides];
            d.y = vertex[offset + 3 * _nSides + 1];
            d.z = vertex[offset + 3 * _nSides + 2];
            data.push_back(d);
        }
    }

    // Generate triangle list for CPU-side use
    std::vector<std::array<Vec3, 3>> m_torusTriangles;
    ngl::Transformation m_torusTriTransform;
    m_torusTriTransform.setRotation(0.0f, 0.0f, 0.0f);
    m_torusTriTransform.setPosition(0.0f, 0.0f, 0.0f);

    ngl::Mat4 transformMatrix = m_torusTriTransform.getMatrix();

    for (size_t i = 0; i < data.size(); i += 3)
    {
        Vec3 v0(data[i].x, data[i].y, data[i].z);
        Vec3 v1(data[i + 1].x, data[i + 1].y, data[i + 1].z);
        Vec3 v2(data[i + 2].x, data[i + 2].y, data[i + 2].z);

        v0 = transformMatrix * v0;
        v1 = transformMatrix * v1;
        v2 = transformMatrix * v2;

        m_torusTriangles.push_back({v0, v2, v1});
    }

    // Upload to GPU
    createVAO(_name, data, GL_TRIANGLES);
    return m_torusTriangles;
}

} // namespace ngl
