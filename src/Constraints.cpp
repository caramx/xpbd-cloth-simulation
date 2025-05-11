#include "Constraints.h"//
#include <ngl/Vec3.h>
#include <cmath>


Constraints::Constraints(size_t num_Particles, size_t _numX, size_t _numY)
: num_Particles(num_Particles), _numX(_numX), _numY(_numY)
{
    constrIds.resize(num_Particles * _numConstraints*2);
    complianceArr.resize(num_Particles * _numConstraints);
    offsets={0,0,0,1,0,0,1,0,0,0,1,1,0,1,1,0,0,0, 0,2,0,0,2,0};
}


void Constraints::makeConstraintPairs()
{
    auto num=0;
    auto bendC=1.0;
    auto stretchC=0.0;
    auto shearC=0.0001;

    complianceArr={stretchC,stretchC, shearC, shearC, bendC, bendC};
    for(auto c=0; c< _numConstraints; c++)
    {
        for(auto i=0; i<_numX; i++)
        {
            for(auto j=0; j<_numY; j++)
            {
                auto offsetI= 4* c;
                auto i0 = i + offsets[offsetI];
                auto j0 = j + offsets[offsetI+1];
                auto i1 = i + offsets[offsetI+2];
                auto j1 = j + offsets[offsetI+3];
                if (i0<_numX && j0<_numY&&i1 <_numX &&j1<_numY)
                {
                    constrIds[num++]= i0 * _numY + j0;
                    constrIds[num++]= i1 * _numY + j1;
                    complianceArr[num/2-1]= complianceArr[c];
                }
            }
        }
    }
}

void Constraints::solveConstraints(float _dt, std::vector<float> m_invMass, std::vector<ngl::Vec3> m_currPos)
{
    std::vector<ngl::Vec3> m_tempVec;
    for(auto i=0; i<_numConstraints; i++)
    {
        auto _id0 = constrIds[i*2];
        auto _id1 = constrIds[i*2+1];
        auto _w0 = m_invMass[_id0];
        auto _w1 = m_invMass[_id1];
        auto _w = _w0 + _w1;
        if (_w=!0.0f)
        {
            m_tempVec[0]= m_currPos[_id0]- m_currPos[_id1];
            
        }
    }


}
