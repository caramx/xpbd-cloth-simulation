#include "Cloth.h"
#include <iostream>
#include <ngl/Random.h>
#include <algorithm>
#include <fstream>
#include <ngl/VAOPrimitives.h>
#include <ngl/Mat4.h>
#include <ngl/ShaderLib.h>
#include <ngl/Transformation.h>
#include <ngl/Util.h>
#include <ngl/MultiBufferVAO.h>
#include <ngl/VAOFactory.h>
#include <algorithm>
#include <Hash.h>
#include <Torus.h>
#include <Constraints.h>
#include <cstdlib>
#include <ctime>

/// @brief Constructor for the Cloth class.
/// @details Initializes the simulation state, allocates buffers, sets up rendering infrastructure,
///          generates the mesh, initializes constraints, and prepares OpenGL VAOs for drawing.
Cloth::Cloth() :
    m_numParticles((m_numX + 1) * (m_numY + 1)),         ///< Total number of particles in the cloth grid
    m_hash(m_spacing),                                   ///< Spatial hash grid used for neighbor queries (e.g., collision detection)
    m_constraints(m_numParticles, m_numX, m_numY)        ///< Constraint system manages spring connections and structural behavior
{
    // Allocate memory for simulation state
    m_currPos.resize(m_numParticles);       ///< Current position of each particle
    m_prevPos.resize(m_numParticles);       ///< Previous position for integration
    m_restPos.resize(m_numParticles);       ///< Initial/rest position of particles
    m_vel.resize(m_numParticles);           ///< Velocity vector of each particle
    m_invMass.resize(m_numParticles);       ///< Inverse mass (0 for fixed/pinned particles)
    m_normals.resize(m_numParticles);       ///< Per-vertex normals for shading and wind force
    m_faceNormals.resize(m_numX * m_numY * 2); ///< Per-face normals (2 triangles per quad)
    m_pWindForce.resize(m_numParticles);    ///< Accumulated wind force per particle

    // Build the mesh and simulation topology
    generateMesh();                         ///< Initialize particle positions and velocities
    addRandomness();                        ///< Apply small positional offsets to break symmetry
    m_prevPos = m_currPos;                  ///< Set previous positions equal to current
    m_restPos = m_currPos;                  ///< Set rest positions equal to initial positions

    // Make Constraint Pairs
    m_constraints.makeConstraintPairs();
    // Calculate initial rest lengths for constraints
    m_constraints.calRestLengths(m_currPos);
    // Generate triangle indices for rendering the cloth
    getTriIndices();

    // Initialize and bind Vertex Array Object (VAO) for OpenGL rendering
    m_clothVAO = ngl::vaoFactoryCast<ngl::MultiBufferVAO>(
        ngl::VAOFactory::createVAO(ngl::multiBufferVAO, GL_TRIANGLES));

    if (!m_clothVAO)
    {
        std::cerr << "ClothVAO is null in Cloth constructor\n";
        return;
    }

    m_clothVAO->bind();

    // Allocate and upload vertex position data to GPU
    m_clothVAO->setData(
        ngl::MultiBufferVAO::VertexData(
            m_currPos.size() * sizeof(ngl::Vec3),
            m_currPos[0].m_x  ///< Use the memory address of the first Vec3 (x component)
            )
        );

    // Generate and upload index buffer for triangles (Element Buffer Object)
    glGenBuffers(1, &m_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 m_triIds.size() * sizeof(GLuint),
                 m_triIds.data(),
                 GL_STATIC_DRAW);

    // Generate and allocate buffer for normals (updated every frame)
    glGenBuffers(1, &m_normalVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_normalVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 m_normals.size() * sizeof(ngl::Vec3),
                 nullptr,              ///< Initially empty; will be filled per frame
                 GL_DYNAMIC_DRAW);

    // Clean up OpenGL state
    m_clothVAO->unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0);       ///< Unbind VBO to leave state clean
}

/// @brief Generates particle positions for the cloth grid.
/// @details Initializes each particle in a regular grid layout in the XZ plane,
///          centered at the origin. Each particle is given an initial position,
///          velocity, and inverse mass.
/// @note Called during construction before constraints and rendering are set up.
void Cloth::generateMesh()
{
    for (auto x = 0; x <= m_numX; ++x)
    {
        for (auto y = 0; y <= m_numY; ++y)
        {
            // Compute the 1D index in the particle array
            size_t particleIndex = x * (m_numY + 1) + y;

            // Compute position in the XZ plane, centered around origin
            m_currPos[particleIndex].set(
                (-static_cast<float>(m_numX) * 0.5f + x) * m_spacing,  ///< X position
                static_cast<float>(m_yOffset),                          ///< Y position (height)
                (-static_cast<float>(m_numY) * 0.5f + y) * m_spacing    ///< Z position
                );

            m_vel[particleIndex].set(0.0f, 0.0f, 0.0f); ///< Initialize velocity to zero
            m_invMass[particleIndex] = 1.0f;            ///< Assign default inverse mass
        }
    }
}

/// @brief Builds triangle indices for rendering the cloth mesh.
void Cloth::getTriIndices()
{
    int row = m_numY + 1; ///< Number of particles per column

    for (int i = 0; i < m_numX; ++i)
    {
        for (int j = 0; j < m_numY; ++j)
        {
            unsigned int topLeft     = i     * row + j;
            unsigned int topRight    = (i+1) * row + j;
            unsigned int bottomLeft  = i     * row + (j+1);
            unsigned int bottomRight = (i+1) * row + (j+1);

            // Triangle 1 (top-left to bottom-left to top-right)
            m_triIds.push_back(topLeft);
            m_triIds.push_back(bottomLeft);
            m_triIds.push_back(topRight);

            // Triangle 2 (top-right to bottom-left to bottom-right)
            m_triIds.push_back(topRight);
            m_triIds.push_back(bottomLeft);
            m_triIds.push_back(bottomRight);
        }
    }
}


/// @brief Applies a small random displacement (jitter) to all particle positions.
void Cloth::addRandomness()
{
    const float jitter = 0.001f * m_spacing; ///< Small jitter factor based on cloth spacing

    for (auto &position : m_currPos) ///< Iterate over all current particle positions
    {
        // Generate a random vector in the unit cube [0,1)^3
        const float randX = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
        const float randY = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
        const float randZ = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);

        // Scale the random vector by the jitter factor
        const ngl::Vec3 jitterOffset = jitter * ngl::Vec3(randX, randY, randZ);

        // Apply the offset to the current position
        position += jitterOffset;
    }
}

/// @brief Performs cloth simulation over a given time step.
/// @details Applies external forces (gravity, wind), integrates positions using explicit Verlet integration,
///          solves constraints (including collision with ground and optional object), and updates velocities.
/// @param[in] _dt Delta time for the simulation step (in seconds).
/// @param[in] _numSubsteps Number of substeps to divide _dt into (for stability).
/// @param[in] _objPos Position of the collision object (sphere or capsule).
/// @param[in] _radius Radius of the collision object.
/// @param[in] m_noObj Flag indicating whether to disable object collisions.
/// @param[in] _obj Type of collision object
/// @note Uses Verlet-style integration and positional-based dynamics. Velocity is updated post-integration.
void Cloth::simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & _objPos, float & _radius, bool m_noObj, std::string _obj)
{
    std::cout << "Cloth thickness: " << m_clothThickness << "\n";

    const ngl::Vec3 gravity(0.0f, -9.81f, 0.0f); ///< Constant gravity force
    const float subDT = _dt / static_cast<float>(_numSubsteps); ///< Substep time delta
    const float maxVelocity = 0.2f * m_clothThickness / subDT; ///< Velocity cap based on cloth thickness

    // Build spatial hash for neighbor search
    m_hash.buildHash(m_currPos);
    const float maxDist = maxVelocity * _dt;
    std::tie(m_pFirstAdjId, m_pAdjIds) = m_hash.queryAll(maxDist, m_currPos);

    // Simulation substeps
    for (size_t step = 0; step < _numSubsteps; ++step)
    {
        // Wind force computation
        if (m_windTrue)
        {
            calWindForce();
        }

        // Particle integration
        for (size_t p = 0; p < m_numParticles; ++p)
        {
            if (m_invMass[p] > 0.0f) // Only update dynamic (non-fixed) particles
            {
                m_vel[p] += gravity * subDT;

                if (m_windTrue)
                {
                    m_vel[p] += (m_pWindForce[p] * m_invMass[p]) * subDT;
                }

                // Clamp velocity to avoid instability
                const float currentVel = m_vel[p].length();
                const float maxVel = 0.2f * m_clothThickness / subDT;
                if (currentVel > maxVel)
                {
                    m_vel[p] *= maxVel / currentVel;
                }
            }

            // Verlet integration
            m_prevPos[p] = m_currPos[p];
            m_currPos[p] += m_vel[p] * subDT;

            // Handle ground collisions
            groundCollisions(p);
        }

        // Solve cloth constraints (distance, bending, etc.)
        m_currPos = m_constraints.solveConstraints(subDT, m_invMass, m_currPos);

        // Inter-particle collision resolution
        solveCollisions();

        // Optional object collisions (e.g., sphere or capsule)
        if (!m_noObj)
        {
            objectCollisions(_objPos, _radius, _obj, maxDist);
        }

        // Update velocity based on new positions (post-integration)
        for (size_t p = 0; p < m_numParticles; ++p)
        {
            if (m_invMass[p] == 0.0f) continue; // Skip fixed particles
            m_vel[p] = (m_currPos[p] - m_prevPos[p]) / subDT;
        }
    }
}


/// @brief Resolves ground collision for a cloth particle.
/// @param _p Index of the particle.

void Cloth::groundCollisions(int _p)
{
    auto p_y = m_currPos[_p].m_y;
    auto ground_level = 0.5f * m_clothThickness;

    // Only update if the particle is movable
    if (m_invMass[_p] > 0.0f)
    {
        // Check if below ground
        if (p_y < ground_level)
        {
            const float damping = 0.5f;
            auto posDiff = m_currPos[_p] - m_prevPos[_p];

            // Apply damped bounce and clamp to ground
            m_currPos[_p] = m_prevPos[_p] + (posDiff * -damping);
            m_currPos[_p].m_y = ground_level;
        }
    }
}


///@brief Resolves self-collisions between adjacent cloth particles.

void Cloth::solveCollisions()
{
    auto thickness2 = m_clothThickness * m_clothThickness;

    for (auto p0 = 0; p0 < m_numParticles; ++p0)
    {
        if (m_invMass[p0] == 0.0f) continue; // Skip fixed particles

        auto first = m_pFirstAdjId[p0];
        auto last = m_pFirstAdjId[p0 + 1];

        for (auto i = first; i < last; ++i)
        {
            auto p1 = m_pAdjIds[i];
            if (m_invMass[p1] == 0.0f) continue;

            auto posDiff = m_currPos[p1] - m_currPos[p0];
            auto dist = posDiff.length();
            auto dist2 = dist * dist;

            if (dist2 > thickness2 || dist2 == 0.0f) continue;

            // Use rest distance if smaller than cloth thickness
            auto restDiff = m_restPos[p0] - m_restPos[p1];
            auto restDist2 = restDiff.lengthSquared();
            auto minDist = m_clothThickness;

            if (dist2 > restDist2) continue;
            if (restDist2 < thickness2)
                minDist = std::sqrt(restDist2);

            // Position correction
            auto scaleF = (minDist - dist) / dist;
            m_currPos[p0] -= posDiff * scaleF * 0.5f;
            m_currPos[p1] += posDiff * scaleF * 0.5f;

            // Velocity correction
            auto velDiff0 = m_currPos[p0] - m_prevPos[p0];
            auto velDiff1 = m_currPos[p1] - m_prevPos[p1];
            auto velAvg = (velDiff0 + velDiff1) * 0.5f;

            auto corr0 = velAvg - velDiff0;
            auto corr1 = velAvg - velDiff1;

            const float friction = 0.2f;
            m_currPos[p0] += corr0 * friction;
            m_currPos[p1] += corr1 * friction;
        }
    }
}


/// @brief Finds the closest point on triangle ABC to point P.
/// @param _P The point to test.
/// @param _A First triangle vertex.
/// @param _B Second triangle vertex.
/// @param _C Third triangle vertex.
/// @return Closest point on triangle to _P.
ngl::Vec3 Cloth::closestPointOnTriangle(const ngl::Vec3& _P, const ngl::Vec3& _A, const ngl::Vec3& _B, const ngl::Vec3& _C)
{
    auto AB = _B - _A;
    auto AC = _C - _A;
    auto AP = _P - _A;

    float d1 = AB.dot(AP);
    float d2 = AC.dot(AP);

    // Region A
    if (d1 <= 0.0f && d2 <= 0.0f)
        return _A;

    auto BP = _P - _B;
    float d3 = AB.dot(BP);
    float d4 = AC.dot(BP);

    // Region B
    if (d3 >= 0.0f && d4 <= d3)
        return _B;

    // Edge AB
    float vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
    {
        float v = d1 / (d1 - d3);
        return _A + v * AB;
    }

    auto CP = _P - _C;
    float d5 = AB.dot(CP);
    float d6 = AC.dot(CP);

    // Region C
    if (d6 >= 0.0f && d5 <= d6)
        return _C;

    // Edge AC
    float vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
    {
        float w = d2 / (d2 - d6);
        return _A + w * AC;
    }

    // Edge BC
    float va = d3 * d6 - d5 * d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
    {
        float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return _B + w * (_C - _B);
    }

    // Inside face region
    float denom = 1.0f / (va + vb + vc);
    float v = vb * denom;
    float w = vc * denom;

    return _A + AB * v + AC * w;
}


/// @brief Handles collision between cloth particles and an object (sphere or torus).
/// @param _objPos Position of the object.
/// @param _radius Radius of the object (for sphere).
/// @param _obj Type of object: "SPHERE" or "TORUS".
/// @param _maxDist Maximum query distance (used for torus triangle hashing).
void Cloth::objectCollisions(ngl::Vec3& _objPos, float& _radius, std::string _obj, float _maxDist)
{
    const float offset = 0.3f;

    // Sphere collision
    if (_obj == "SPHERE")
    {
        for (size_t i = 0; i < m_numParticles; ++i)
        {
            if (m_invMass[i] > 0.0f)
            {
                auto dir = m_currPos[i] - _objPos;
                float dist = dir.length();

                if (dist < _radius + m_clothThickness + offset)
                {
                    dir.normalize();
                    float penetration = _radius + m_clothThickness + offset - dist;
                    m_currPos[i] += dir * penetration;

                    // Dampen velocity
                    auto vel = m_currPos[i] - m_prevPos[i];
                    m_prevPos[i] = m_currPos[i] - vel * 0.5f;
                }
            }
        }
    }

    // Torus collision - causes crash currently so ommited.
    if (_obj == "TORUS")
    {
        std::cout << "Torus collision functionality not currently working, try sphere object" << std::endl;
    //     // Precompute triangle centers
    //     std::vector<ngl::Vec3> triangleCenters;
    //     triangleCenters.reserve(m_torusTriangles.size());

    //     for (const auto& tri : m_torusTriangles)
    //     {
    //         ngl::Vec3 center = (tri[0] + tri[1] + tri[2]) / 3.0f;
    //         triangleCenters.push_back(center);
    //     }

    //     // Build hash for fast triangle lookup
    //     Hash triangleHash(m_clothThickness * 5.0f);
    //     triangleHash.buildHash(triangleCenters);

    //     _maxDist += 1.2f;

    //     // Query particle-triangle proximity
    //     std::vector<int> triFirstAdjId;
    //     std::vector<int> triAdjIds;
    //     std::tie(triFirstAdjId, triAdjIds) = triangleHash.queryAll(_maxDist, m_currPos);

    //     for (size_t i = 0; i < m_numParticles; ++i)
    //     {
    //         if (m_invMass[i] <= 0.0f) continue;

    //         int queryStart = triFirstAdjId[i];
    //         int queryEnd = triFirstAdjId[i + 1];

    //         for (int q = queryStart; q < queryEnd; ++q)
    //         {
    //             int triIdx = triAdjIds[q];
    //             if (triIdx < 0 || triIdx >= static_cast<int>(m_torusTriangles.size())) continue;

    //             const auto& tri = m_torusTriangles[triIdx];

    //             // Compute closest point on triangle
    //             auto closestP = closestPointOnTriangle(m_currPos[i], tri[0], tri[1], tri[2]);
    //             auto dir = m_currPos[i] - closestP;
    //             float dist = dir.length();

    //             if (dist < m_clothThickness + offset)
    //             {
    //                 dir.normalize();
    //                 float penetration = m_clothThickness + offset - dist;
    //                 m_currPos[i] += dir * penetration;

    //                 // Dampen velocity
    //                 auto vel = m_currPos[i] - m_prevPos[i];
    //                 m_prevPos[i] = m_currPos[i] - vel * 0.5f;
    //             }
    //         }
    //     }
     }
}

/// @brief Calculates vertex and face normals for the cloth mesh.
void Cloth::calculateNormals()
{
    // Zero out all normal vectors
    std::fill(m_normals.begin(), m_normals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    std::fill(m_faceNormals.begin(), m_faceNormals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));

    // Iterate through all triangle faces
    for (size_t i = 0; i < m_triIds.size(); i += 3)
    {
        GLuint id0 = m_triIds[i];
        GLuint id1 = m_triIds[i + 1];
        GLuint id2 = m_triIds[i + 2];

        auto p0 = m_currPos[id0];
        auto p1 = m_currPos[id1];
        auto p2 = m_currPos[id2];

        ngl::Vec3 edge1 = p1 - p0;
        ngl::Vec3 edge2 = p2 - p0;
        ngl::Vec3 unNormFaceNormal = edge1.cross(edge2);

        m_faceNormals[i / 3] = unNormFaceNormal;
        m_normals[id0] += unNormFaceNormal;
        m_normals[id1] += unNormFaceNormal;
        m_normals[id2] += unNormFaceNormal;
    }

    // Normalize all vertex normals
    for (auto& n : m_normals)
    {
        n.normalize();
    }
}


/// @brief Calculates wind force on each cloth particle.
void Cloth::calWindForce()
{
    // Scale wind strength based on cloth thickness
    double scaledStrength = m_windStrength / (1.0 + m_clothThickness);
    ngl::Vec3 windVel = m_windDir * scaledStrength;
    std::fill(m_pWindForce.begin(), m_pWindForce.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    calculateNormals();

    // Loop through each triangle
    for (size_t tri = 0; tri < m_triIds.size(); tri += 3)
    {
        auto id0 = m_triIds[tri];
        auto id1 = m_triIds[tri + 1];
        auto id2 = m_triIds[tri + 2];

        ngl::Vec3 unnormalized_face_normal = m_faceNormals[tri / 3];

        float faceArea = unnormalized_face_normal.length() * 0.5f;

        ngl::Vec3 normalized_face_normal = unnormalized_face_normal;
        if (unnormalized_face_normal.lengthSquared() > std::numeric_limits<float>::epsilon())
        {
            normalized_face_normal.normalize();
        }
        else
        {
            // Degenerate triangle: skip force calculation
            normalized_face_normal.set(0.0f, 0.0f, 0.0f);
        }

        auto avgTriVel = (m_vel[id0] + m_vel[id1] + m_vel[id2]) / 3.0f;
        auto relativeWindVel = windVel - avgTriVel;

        // Compute wind force factor based on normal direction
        auto forceFactor = relativeWindVel.dot(normalized_face_normal);

        if (forceFactor > 0.0f)
        {
            // Calculate total wind force on triangle
            auto perTriForce = faceArea * normalized_face_normal * forceFactor;

            // Distribute force evenly among triangle's vertices
            auto perParticleForce = perTriForce / 3.0f;
            m_pWindForce[id0] += perParticleForce;
            m_pWindForce[id1] += perParticleForce;
            m_pWindForce[id2] += perParticleForce;
        }
    }
}

/// @brief Sets the wind direction vector.
/// @param value The new wind direction.
void Cloth::setWindDir(ngl::Vec3 value)
{
    m_windDir = value;
}

/// @brief Enables or disables wind interaction.
/// @param ticked True to enable wind, false to disable.
void Cloth::setWind(bool ticked)
{
    m_windTrue = ticked;
}

/// @brief Sets the wind strength affecting the cloth.
/// @param value Integer value representing wind strength.
void Cloth::setWindStrength(int value)
{
    m_windStrength = value;
}

/// @brief Sets the physical thickness of the cloth for collision and force calculations.
/// @param value Floating point cloth thickness.
void Cloth::setThickness(float value)
{
    m_clothThickness = value;
}

/// @brief Enables or disables a hanging cloth simulation.
/// If enabled, pins the far left and far right corners to create a hanging effect.
void Cloth::setHanging(bool ticked)
{
    if (ticked)
    {
        m_hanging = true;
        int row = m_numY + 1;
        int farLeftIndex = 0;
        int farRightIndex = (m_numX) * row;
        m_invMass[farLeftIndex] = 0.0f;
        m_invMass[farRightIndex] = 0.0f;
        m_vel[farLeftIndex].set(0.0f, 0.0f, 0.0f);
        m_vel[farRightIndex].set(0.0f, 0.0f, 0.0f);
    }
    else
    {
        m_hanging = false;
        std::fill(m_invMass.begin(), m_invMass.end(), 1.0f);
    }
}

/// @brief Sets triangle geometry from a torus for collision detection.
/// @param torusTriangles A vector of triangle vertices used for collision.
void Cloth::getTriangles(std::vector<std::array<ngl::Vec3, 3>>& _torusTriangles)
{
    m_torusTriangles = _torusTriangles;
}

/// @brief Resets the cloth to its initial rest state.
void Cloth::resetCloth()
{
    m_currPos = m_restPos;
    m_prevPos = m_restPos;
    std::fill(m_normals.begin(), m_normals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    std::fill(m_faceNormals.begin(), m_faceNormals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    std::fill(m_vel.begin(), m_vel.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
}

/// @brief Renders the cloth mesh using OpenGL.
/// Updates vertex and normal buffers and issues draw calls.
void Cloth::render()
{
    calculateNormals();

    if (!m_clothVAO)
    {
        std::cerr << "m_clothVAO is null in render()\n";
        return;
    }

    m_clothVAO->bind();

    // Upload current positions to buffer 0 (attribute 0)
    m_clothVAO->setData(0, ngl::MultiBufferVAO::VertexData(
                               m_currPos.size() * sizeof(ngl::Vec3),
                               m_currPos[0].m_x));
    m_clothVAO->setVertexAttributePointer(0, 3, GL_FLOAT, 0, 0);
    glEnableVertexAttribArray(0);

    // Upload current normals to attribute 1
    glBindBuffer(GL_ARRAY_BUFFER, m_normalVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, m_normals.size() * sizeof(ngl::Vec3), &m_normals[0].m_x);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(1);

    // Draw triangles using element buffer
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_triIds.size()), GL_UNSIGNED_INT, nullptr);

    // Cleanup
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    m_clothVAO->unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}
