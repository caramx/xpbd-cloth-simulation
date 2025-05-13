//
// Created by s5625592 on 13/05/25.

#ifndef PROCOBJ_H
#define PROCOBJ_H

#include <ngl/Vec3.h>


class ProcObj
{
public:
    ProcObj();
    ~ProcObj();
    void makeObj();

private:

    std::vector<ngl::Vec3> triangleCoords;
    std::vector<ngl::Vec3> triangleIDs;
    std::vector<ngl::Vec3> triangleNormals;

};









#endif //PROCOBJ_H
