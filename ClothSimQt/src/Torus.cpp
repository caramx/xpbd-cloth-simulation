//
// Created by s5625592 on 13/05/25.
//

#include "Torus.h"
#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <cmath>
#include <iostream>
#include <ngl/SimpleVAO.h>

namespace ngl
{

//std::unordered_map< std::string, std::unique_ptr< AbstractVAO > > VAOPrimitives::m_createdVAOs;

Torus::Torus()
{
}

void Torus::createVAO(std::string_view _name, const std::vector< vertData > &_data, const GLenum _mode) noexcept
{

    auto vao = VAOFactory::createVAO("simpleVAO", _mode);
    // next we bind it so it's active for setting data
    vao->bind();


    vao->setData(SimpleVAO::VertexData(_data.size() * sizeof(vertData), _data[0].x));


    vao->setVertexAttributePointer(0, 3, GL_FLOAT, sizeof(vertData), 0);
    vao->setVertexAttributePointer(1, 3, GL_FLOAT, sizeof(vertData), 3);
    vao->setVertexAttributePointer(2, 2, GL_FLOAT, sizeof(vertData), 6);
    vao->setNumIndices(_data.size());
    // finally we have finished for now so time to unbind the VAO
    vao->unbind();

    VAOPrimitives::addToPrimitives(_name, std::move(vao));

}

std::vector<std::array<Vec3, 3>> Torus::createTorus(std::string_view _name, Real _minorRadius, Real _majorRadius, unsigned int _nSides, unsigned int _nRings, bool _flipTX) noexcept
{


    Real iradius = _minorRadius, oradius = _majorRadius, phi, psi, dpsi, dphi;

    Real spsi, cpsi, sphi, cphi;

    if(_nSides < 1)
    {
        _nSides = 1;
    }
    if(_nRings < 1)
    {
        _nRings = 1;
    }

    // Increment the number of sides and rings to allow for one more point than surface
    _nSides++;
    _nRings++;
    // should use vec3 / 2 for these at some stage
    std::unique_ptr< Real[] > vertex(new Real[3 * _nSides * _nRings]);
    std::unique_ptr< Real[] > normal(new Real[3 * _nSides * _nRings]);
    std::unique_ptr< Real[] > uv(new Real[2 * _nSides * _nRings * 2]);

    dpsi = 2.0f * static_cast< Real >(M_PI) / (_nRings - 1);
    dphi = 2.0f * static_cast< Real >(M_PI) / (_nSides - 1);
    psi = 0.0f;
    Real uStep = 1.0f / _nRings;
    Real vStep = 1.0f / _nSides;
    Real tu = 0.0f;
    Real tv = 0.0f;
    // pre compute the values for the torus
    for(unsigned int j = 0; j < _nRings; ++j)
    {
        cpsi = cosf(psi);
        spsi = sinf(psi);
        phi = 0.0;
        for(unsigned int i = 0; i < _nSides; ++i)
        {
            unsigned int offset = 3 * (j * _nSides + i);
            cphi = cosf(phi);
            sphi = sinf(phi);
            vertex[offset] = cpsi * (oradius + cphi * iradius);
            vertex[offset + 1] = spsi * (oradius + cphi * iradius);
            vertex[offset + 2] = sphi * iradius;
            normal[offset] = cpsi * cphi;
            normal[offset + 1] = spsi * cphi;
            normal[offset + 2] = sphi;
            if(_flipTX)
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
        } // end of _nSides loop
        tu = 0.0f;
        tv += vStep;
        psi += dpsi;
    } // end of _nRings loop

    // a std::vector to store our verts, remember vector packs contiguously so we can use it
    std::vector< vertData > data;
    vertData d;
    for(unsigned int i = 0; i < _nSides - 1; ++i)
    {
        for(unsigned int j = 0; j < _nRings - 1; ++j)
        {
            unsigned int offset = 3 * (j * _nSides + i);
            d.u = uv[offset];
            d.v = uv[offset + 1];
            d.nx = normal[offset];
            d.ny = normal[offset + 1];
            d.nz = normal[offset + 2];
            d.x = vertex[offset];
            d.y = vertex[offset + 1];
            d.z = vertex[offset + 2];
            // V1
            data.push_back(d);
            // vert
            d.u = uv[offset + 3];
            d.v = uv[offset + 4];
            d.nx = normal[offset + 3];
            d.ny = normal[offset + 4];
            d.nz = normal[offset + 5];
            d.x = vertex[offset + 3];
            d.y = vertex[offset + 4];
            d.z = vertex[offset + 5];
            // V2
            data.push_back(d);
            //  next vert
            d.u = uv[(offset + 3 * _nSides + 3)];
            d.v = uv[(offset + 3 * _nSides + 3) + 1];
            d.nx = normal[(offset + 3 * _nSides + 3)];
            d.ny = normal[(offset + 3 * _nSides + 3) + 1];
            d.nz = normal[(offset + 3 * _nSides + 3) + 2];
            d.x = vertex[(offset + 3 * _nSides + 3)];
            d.y = vertex[(offset + 3 * _nSides + 3) + 1];
            d.z = vertex[(offset + 3 * _nSides + 3) + 2];
            // V3
            data.push_back(d);
            d.u = uv[offset];
            d.v = uv[offset + 1];
            d.nx = normal[offset];
            d.ny = normal[offset + 1];
            d.nz = normal[offset + 2];
            d.x = vertex[offset];
            d.y = vertex[offset + 1];
            d.z = vertex[offset + 2];
            // V1
            data.push_back(d);
            //  next vert
            d.u = uv[(offset + 3 * _nSides + 3)];
            d.v = uv[(offset + 3 * _nSides + 3) + 1];
            d.nx = normal[(offset + 3 * _nSides + 3)];
            d.ny = normal[(offset + 3 * _nSides + 3) + 1];
            d.nz = normal[(offset + 3 * _nSides + 3) + 2];
            d.x = vertex[(offset + 3 * _nSides + 3)];
            d.y = vertex[(offset + 3 * _nSides + 3) + 1];
            d.z = vertex[(offset + 3 * _nSides + 3) + 2];
            // V3
            data.push_back(d);
            // next vert
            d.u = uv[(offset + 3 * _nSides)];
            d.v = uv[(offset + 3 * _nSides) + 1];
            d.nx = normal[(offset + 3 * _nSides)];
            d.ny = normal[(offset + 3 * _nSides) + 1];
            d.nz = normal[(offset + 3 * _nSides) + 2];
            d.x = vertex[(offset + 3 * _nSides)];
            d.y = vertex[(offset + 3 * _nSides) + 1];
            d.z = vertex[(offset + 3 * _nSides) + 2];
            data.push_back(d);

        } // end _nRings
    }   // end _nSides

    // create the VBO




    std::vector<std::array<Vec3, 3>> m_torusTriangles;
    ngl::Transformation m_torusTriTransform;

    m_torusTriTransform.setRotation(90.0f, 0.0f, 0.0f);
    m_torusTriTransform.setPosition(0.0f, 10.0f,0.0f);

    ngl::Mat4 transformMatrix = m_torusTriTransform.getMatrix();


    for (size_t i = 0; i < data.size(); i += 6)
    {
        Vec3 v0(data[i].x, data[i].y, data[i].z);
        Vec3 v1(data[i + 1].x, data[i + 1].y, data[i + 1].z);
        Vec3 v2(data[i + 2].x, data[i + 2].y, data[i + 2].z);
        Vec3 v3(data[i + 3].x, data[i + 3].y, data[i + 3].z);
        Vec3 v4(data[i + 4].x, data[i + 4].y, data[i + 4].z);
        Vec3 v5(data[i + 5].x, data[i + 5].y, data[i + 5].z);

        v0 = transformMatrix * v0;
        v1 = transformMatrix * v1;
        v2 = transformMatrix * v2;
        v3 = transformMatrix * v3;
        v4 = transformMatrix * v4;
        v5 = transformMatrix * v5;

        m_torusTriangles.push_back({v0, v1, v2});
        m_torusTriangles.push_back({v3, v4, v5});
    }


    createVAO(_name, data, GL_TRIANGLES);
    return m_torusTriangles;

}

}
