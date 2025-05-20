#include "Constraints.h"//
#include <ngl/Vec3.h>
#include <cmath>


Constraints::Constraints(size_t _numParticles, size_t _numX, size_t _numY)
: m_numParticles(_numParticles), m_numX(_numX+1), m_numY(_numY+1)
{
    m_constraintIds.resize(m_numParticles * m_constraintTypes*2);
    m_complianceArr.resize(m_numParticles * m_constraintTypes);
    offsets={0,0,0,1,  0,0,1,0,  0,0,1,1,  0,1,1,0,  0,0,0,2,  0,0,2,0};
    // or {0,0,0,1,0,0,1,0,0,0,1,1,0,1,1,0,0,0, 0,2,0,0,2,0};


}


void Constraints::makeConstraintPairs()
{
    int    num      = 0;
    float  bendC    = 1.0f;
    float  stretchC = 0.0f;
    double shearC   = 0.0001;

    std::vector<double> typeCompliances={stretchC,stretchC, shearC, shearC, bendC, bendC};
    for(auto c=0; c< m_constraintTypes; c++)
    {
        for(auto i=0; i<(m_numX); i++)
        {
            for(auto j=0; j<(m_numY); j++)
            {
                auto offsetI= 4* c;
                auto i0 = i + offsets[offsetI];
                auto j0 = j + offsets[offsetI+1];
                auto i1 = i + offsets[offsetI+2];
                auto j1 = j + offsets[offsetI+3];
                if (i0<m_numX && j0<m_numY&&i1 <m_numX &&j1<m_numY)
                {
                    m_constraintIds[num++]= i0 * m_numY + j0;
                    m_constraintIds[num++]= i1 * m_numY + j1;

                    m_complianceArr[num/2-1]= typeCompliances[c];
                }
            }
        }
    }
    m_constraintsCount = num/2;

}

void Constraints::calRestLengths(std::vector<ngl::Vec3> &_currPos)
{

    m_restLengths.resize(m_constraintsCount);
    for(auto c=0; c<m_constraintsCount; c++)
    {
        auto id0 = m_constraintIds[2*c];
        auto id1 = m_constraintIds[2*c+1];
        m_restLengths[c]=( _currPos[id0]- _currPos[id1]).length();
    }

}


 std::vector<ngl::Vec3> Constraints::solveConstraints(float _subDT, std::vector<float> &_invMass, std::vector<ngl::Vec3> &_currPos)
{
    auto subDT2 =  _subDT *  _subDT;

    for(auto i=0; i<m_constraintsCount; i++)
    {
        auto id0 = m_constraintIds[i*2];
        auto id1 = m_constraintIds[i*2+1];
        auto w0 = _invMass[id0];
        auto w1 = _invMass[id1];
        auto w = w0 + w1;
        if (w!=0.0f)
        {
            auto posDiff = _currPos[id0]- _currPos[id1];
            auto mag = posDiff.length();

            if(mag!=0.0f) //skip particles in same pos
            {
                posDiff.normalize();
                auto C = mag - m_restLengths[i];
                auto alpha = m_complianceArr[i] / subDT2;
                auto correctionS = -C/(alpha + w);
                _currPos[id0]+= posDiff * (correctionS * w0);
                _currPos[id1]+= posDiff * (-correctionS * w1);
            }

        }
    }
    return _currPos;
}
