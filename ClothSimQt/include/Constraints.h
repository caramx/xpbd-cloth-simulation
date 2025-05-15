//
#ifndef CONSTRAINTS_H
#define CONSTRAINTS_H
// Created by s5625592 on 11/05/25.
#include <vector>
#include <ngl/Vec3.h>



class Constraints

{
public:
    Constraints(size_t num_Particles, size_t _numX, size_t _numY);
    void makeConstraintPairs();
    std::vector<float> calRestLengths( std::vector<ngl::Vec3> &m_currPos );
    void solveConstraints( std::vector<float>restLengths, float subDT, std::vector<float> &m_invMass, std::vector<ngl::Vec3> &m_currPos);
    std::vector<int>offsets;

private:
    std::vector<int>constrIds;
    std::vector<float>complianceArr;
    int _constraintTypes=6;
    int _constraintsCount=0;
    std::vector<float>restLengths;
    size_t _numX;
    size_t _numY;
    size_t num_Particles;
    //std::vector<ngl::Vec3> m_tempVec;
};

#endif //CONSTRAINTS_Hstd::vector<float>