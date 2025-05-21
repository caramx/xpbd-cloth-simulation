#ifndef CLOTH_H_
#define CLOTH_H_

#include <vector>
#include <string_view>
#include <memory>
#include <QObject>
#include <ngl/Vec3.h>
#include <ngl/Vec4.h>
#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <ngl/MultiBufferVAO.h>
#include <Hash.h>
#include <Constraints.h>

/// @brief Cloth simulation class using particle-based physics.
class Cloth : public QObject
{
    Q_OBJECT

public:
    /// @brief Constructor.
    Cloth();

    /// @brief Render the cloth mesh.
    void render();

    /// @brief Generate the initial cloth mesh.
    void generateMesh();

    /// @brief Handle collisions with ground.
    void groundCollisions(int _p);

    /// @brief Handle collisions with an object.
    void objectCollisions(ngl::Vec3& _objPos, float& _radius, std::string _obj, float _maxDist);

    /// @brief Solve collisions.
    void solveCollisions();

    /// @brief Run the simulation.
    void simulate(float _dt, size_t _numSubsteps, ngl::Vec3& _objPos, float& _radius, bool m_noObj, std::string _obj);

    /// @brief Reset the cloth to its original state.
    void resetCloth();

    /// @brief Apply small positional offsets to break symmetry
    void addRandomness();

    /// @brief Set hanging mode on or off.
    void setHanging(bool ticked);

    /// @brief Calculate vertex normals.
    void calculateNormals();

    /// @brief Set cloth particle thickness.
    void setThickness(float value);

    /// @brief Apply wind force to cloth.
    void calWindForce();

    /// @brief Get triangle indices.
    void getTriIndices();

    /// @brief Find closest point on triangle to a given point.
    ngl::Vec3 closestPointOnTriangle(const ngl::Vec3& _P, const ngl::Vec3& _A, const ngl::Vec3& _B, const ngl::Vec3& _C);

    /// @brief Enable or disable wind.
    void setWind(bool ticked);

    /// @brief Set wind direction.
    void setWindDir(ngl::Vec3 value);

    /// @brief Set wind strength.
    void setWindStrength(int value);

    /// @brief Get triangles from torus mesh.
    void getTriangles(std::vector<std::array<ngl::Vec3, 3>>& _torusTriangles);

private:
    /// @brief Current, previous, and rest positions of cloth particles.
    std::vector<ngl::Vec3> m_currPos;
    std::vector<ngl::Vec3> m_prevPos;
    std::vector<ngl::Vec3> m_restPos;

    /// @brief Particle attributes.
    std::vector<float> m_invMass;
    std::vector<ngl::Vec3> m_vel;
    std::vector<ngl::Vec3> m_normals;
    std::vector<ngl::Vec3> m_faceNormals;
    std::vector<ngl::Vec3> m_pWindForce;

    /// @brief Adjacency information for each particle (for constraints/collisions).
    std::vector<int> m_pFirstAdjId;
    std::vector<int> m_pAdjIds;
    std::vector<float> m_restLengths;

    /// @brief Cloth mesh layout and simulation domain.
    size_t m_numX = 60;
    size_t m_numY = 60;
    float m_yOffset = 35.0f;
    float m_spacing = 0.8f;
    size_t m_numParticles;

    /// @brief Triangle and geometry data.
    std::vector<GLuint> m_triIds;
    std::vector<std::array<ngl::Vec3, 3>> m_torusTriangles;

    /// @brief Simulation settings and state.
    float m_clothThickness = 1.2f;
    bool m_hanging = false;
    bool m_windTrue = false;
    int m_windStrength = 1;
    ngl::Vec3 m_windDir;

    /// @brief Constraint solver and spatial hash for neighbor search.
    Constraints m_constraints;
    Hash m_hash;

    /// @brief OpenGL objects for rendering.
    std::unique_ptr<ngl::MultiBufferVAO> m_clothVAO;
    GLuint m_ebo;
    GLuint m_normalVBO;

};

#endif // CLOTH_H_
