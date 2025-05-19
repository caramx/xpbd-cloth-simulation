//
// Created by s5625592 on 13/05/25.

#ifndef TORUS_H
#define TORUS_H

#include <ngl/Vec3.h>
#include <ngl/Types.h>

#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <cmath>
#include <iostream>
#include <ngl/Transformation.h>

namespace ngl
{

class Torus

{
public:
    Torus();
    std::vector<std::array<Vec3, 3>> createTorus(std::string_view _name, ngl::Real _minorRadius, ngl::Real _majorRadius, unsigned int _nSides, unsigned int _nRings, bool _flipTX) noexcept;
    static void createVAO(std::string_view _name, const std::vector< vertData > &_data, const GLenum _mode) noexcept;

private:

   // static std::unordered_map< std::string, std::unique_ptr< AbstractVAO > > m_createdVAOs;

};



#endif
}
