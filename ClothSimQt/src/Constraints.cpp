#include "Constraints.h"
#include <ngl/Vec3.h>
#include <cmath>

/// @brief Constructor for Constraints class.
/// @param _numParticles Total number of particles in the cloth.
/// @param _numX Number of particles along the X-axis (width).
/// @param _numY Number of particles along the Y-axis (height).
Constraints::Constraints(size_t _numParticles, size_t _numX, size_t _numY)
    : m_numParticles(_numParticles), m_numX(_numX + 1), m_numY(_numY + 1)
{
    m_constraintIds.resize(m_numParticles * m_constraintTypes * 2);
    m_complianceArr.resize(m_numParticles * m_constraintTypes);

    // Offsets define how different constraint types are formed between particle pairs
    offsets = { 0,0,0,1,  0,0,1,0,  0,0,1,1,  0,1,1,0,  0,0,0,2,  0,0,2,0 };
}

/// @brief Generates constraint pairs between particles for stretch, shear, and bending.
void Constraints::makeConstraintPairs()
{
    int num = 0;
    float bendC = 1.0f;
    float stretchC = 0.0f;
    double shearC = 0.0001;

    std::vector<double> typeCompliances = { stretchC, stretchC, shearC, shearC, bendC, bendC };

    for (auto c = 0; c < m_constraintTypes; ++c)
    {
        for (auto i = 0; i < m_numX; ++i)
        {
            for (auto j = 0; j < m_numY; ++j)
            {
                size_t offsetI = 4 * c;
                int i0 = i + offsets[offsetI];
                int j0 = j + offsets[offsetI + 1];
                int i1 = i + offsets[offsetI + 2];
                int j1 = j + offsets[offsetI + 3];

                if (i0 < m_numX && j0 < m_numY && i1 < m_numX && j1 < m_numY)
                {
                    m_constraintIds[num++] = i0 * m_numY + j0;
                    m_constraintIds[num++] = i1 * m_numY + j1;
                    m_complianceArr[num / 2 - 1] = typeCompliances[c];
                }
            }
        }
    }

    m_constraintsCount = num / 2;
}

/// @brief Computes and stores the rest lengths for all constraints.
/// @param _currPos The current position of each particle.
void Constraints::calRestLengths(std::vector<ngl::Vec3>& _currPos)
{
    m_restLengths.resize(m_constraintsCount);

    for (size_t c = 0; c < m_constraintsCount; ++c)
    {
        auto id0 = m_constraintIds[2 * c];
        auto id1 = m_constraintIds[2 * c + 1];
        m_restLengths[c] = (_currPos[id0] - _currPos[id1]).length();
    }
}

/// @brief Solves position-based constraints using extended PBD with compliance.
/// @param _subDT Substep timestep value.
/// @param _invMass Inverse mass per particle (0 = fixed).
/// @param _currPos The current particle positions.
/// @return Updated positions after constraint corrections.
std::vector<ngl::Vec3> Constraints::solveConstraints(float _subDT, std::vector<float>& _invMass, std::vector<ngl::Vec3>& _currPos)
{
    float subDT2 = _subDT * _subDT;

    for (size_t i = 0; i < m_constraintsCount; ++i)
    {
        size_t id0 = m_constraintIds[2 * i];
        size_t id1 = m_constraintIds[2 * i + 1];
        float w0 = _invMass[id0];
        float w1 = _invMass[id1];
        float w = w0 + w1;

        if (w != 0.0f)
        {
            ngl::Vec3 posDiff = _currPos[id0] - _currPos[id1];
            float mag = posDiff.length();

            if (mag != 0.0f)
            {
                posDiff.normalize();
                float C = mag - m_restLengths[i];
                float alpha = m_complianceArr[i] / subDT2;
                float correctionS = -C / (alpha + w);

                _currPos[id0] += posDiff * (correctionS * w0);
                _currPos[id1] += posDiff * (-correctionS * w1);
            }
        }
    }

    return _currPos;
}
