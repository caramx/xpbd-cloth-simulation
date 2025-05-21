#ifndef CONSTRAINTS_H
#define CONSTRAINTS_H

#include <vector>
#include <ngl/Vec3.h>

/// @brief Constraint system for cloth simulation.
class Constraints
{
public:
    /// @brief Constructor.
    Constraints(size_t _numParticles, size_t _numX, size_t _numY);

    /// @brief Generate constraint pairs.
    void makeConstraintPairs();

    /// @brief Calculate rest lengths of all constraints.
    /// @param _currPos Current particle positions.
    void calRestLengths(std::vector<ngl::Vec3>& _currPos);

    /// @brief Solve constraints and return updated positions.
    /// @param _subDT Substep delta time.
    /// @param m_invMass Inverse masses of particles.
    /// @param m_currPos Current particle positions.
    /// @return New positions after constraint solving.
    std::vector<ngl::Vec3> solveConstraints(float _subDT, std::vector<float>& m_invMass, std::vector<ngl::Vec3>& m_currPos);

    /// @brief Offsets for constraint types.
    std::vector<int> offsets;

private:
    /// @brief Flattened list of particle indices forming constraints.
    std::vector<int> m_constraintIds;
    /// @brief Compliance for each constraint.
    std::vector<float> m_complianceArr;
    int m_constraintTypes = 6;
    int m_constraintsCount = 0;
    std::vector<float> m_restLengths;

    /// @brief Cloth dimensions
    size_t m_numX;
    size_t m_numY;
    size_t m_numParticles;
};

#endif // CONSTRAINTS_H
