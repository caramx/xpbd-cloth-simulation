//
#ifndef CONSTRAINTS_H
#define CONSTRAINTS_H
// Created by s5625592 on 11/05/25.
#include <vector>
#include <ngl/Vec3.h>



class Constraints

{
public:
    Constraints(size_t _numParticles, size_t _numX, size_t _numY);
    void makeConstraintPairs();
    void calRestLengths( std::vector<ngl::Vec3> & _currPos );
    std::vector<ngl::Vec3> solveConstraints( float _subDT, std::vector<float> &m_invMass, std::vector<ngl::Vec3> &m_currPos);
    std::vector<int>offsets;

private:
    std::vector<int>m_constraintIds;
    std::vector<float>m_complianceArr;
    int m_constraintTypes=6;
    int m_constraintsCount=0;
    std::vector<float>m_restLengths;
    size_t m_numX;
    size_t m_numY;
    size_t m_numParticles;
};

#endif //CONSTRAINTS_Hstd::vector<float>
