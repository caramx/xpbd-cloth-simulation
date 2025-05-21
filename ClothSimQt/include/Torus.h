#ifndef TORUS_H
#define TORUS_H

/// @file Torus.h
/// @brief Defines the Torus class for generating torus geometry and VAOs

#include <ngl/Vec3.h>
#include <ngl/Types.h>
#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <ngl/Transformation.h>
#include <array>
#include <vector>
#include <string_view>

namespace ngl
{

/// @brief Class for creating torus geometry and uploading it to a VAO
class Torus
{
public:
    /// @brief Constructor
    Torus();

    /// @brief Generates a torus mesh and creates a VAO
    /// @param _name VAO name
    /// @param _minorRadius Inner radius (tube)
    /// @param _majorRadius Outer radius (ring)
    /// @param _nSides Number of sides (tube resolution)
    /// @param _nRings Number of rings (main circle resolution)
    /// @param _flipTX Flip texture coords
    /// @return Triangle data as Vec3 triplets
    std::vector<std::array<Vec3, 3>> createTorus(
        std::string_view _name,
        ngl::Real _minorRadius,
        ngl::Real _majorRadius,
        unsigned int _nSides,
        unsigned int _nRings,
        bool _flipTX) noexcept;

    /// @brief Creates a VAO and uploads the data
    /// @param _name VAO name
    /// @param _data Vertex data
    /// @param _mode OpenGL draw mode
    static void createVAO(
        std::string_view _name,
        const std::vector<vertData> &_data,
        const GLenum _mode) noexcept;
};

} // namespace ngl

#endif // TORUS_H
