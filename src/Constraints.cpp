#include "Constraints.h"//
#include <ngl/Vec3.h>
#include <cmath>


Constraints::Constraints(size_t num_Particles, size_t _numX, size_t _numY)
: num_Particles(num_Particles), _numX(_numX+1), _numY(_numY+1)
{
    constrIds.resize(num_Particles * _constraintTypes*2);
    complianceArr.resize(num_Particles * _constraintTypes);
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
    for(auto c=0; c< _constraintTypes; c++)
    {
        for(auto i=0; i<(_numX-1); i++)
        {
            for(auto j=0; j<(_numY-1); j++)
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
                    //chnage??
                    complianceArr[num/2-1]= typeCompliances[c];
                }
            }
        }
    }
    _constraintsCount = num/2; // return this?

}

std::vector<float> Constraints::calRestLengths(std::vector<ngl::Vec3> &m_currPos)
{
    restLengths.resize(_constraintsCount);
    for(auto c=0; c<_constraintsCount; c++)
    {
        auto id0 = constrIds[2*c];
        auto id1 = constrIds[2*c+1];
        restLengths[c]=( m_currPos[id0]- m_currPos[id1]).length();
    }
    return restLengths;
}
void Constraints::solveConstraints( std::vector<float>restLengths, float subDT, std::vector<float> &m_invMass, std::vector<ngl::Vec3> &m_currPos)
{
    auto subDT2 =  subDT *  subDT;

    //std::vector<ngl::Vec3> m_tempVec;
    for(auto i=0; i<_constraintsCount; i++)
    {
        auto _id0 = constrIds[i*2];
        auto _id1 = constrIds[i*2+1];
        auto _w0 = m_invMass[_id0];
        auto _w1 = m_invMass[_id1];
        auto _w = _w0 + _w1;
        if (_w!=0.0f)
        {
            auto posDiff = m_currPos[_id0]- m_currPos[_id1];
            auto mag = posDiff.length();

            if(mag!=0.0f) //skip particles in same pos
            {
                posDiff.normalize();
                auto C = mag - restLengths[i];
                auto alpha = complianceArr[i] / subDT2;
                auto correctionS = -C/(alpha + _w);
                m_currPos[_id0]+= posDiff * (correctionS * _w0);
                m_currPos[_id1]+= posDiff * (-correctionS * _w1);
            }

        }
    }

}
