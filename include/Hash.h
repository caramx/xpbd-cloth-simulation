//
// Created by s5625592 on 10/05/25.
//

#ifndef HASH_H
#define HASH_H


#include <vector>
#include <ngl/Vec3.h>

class Hash
{
public:
    Hash(float spacing, size_t num_Particles);
    ngl::Vec3 makeHash(ngl::Vec3 coordsVec);
    void buildHash(const std::vector<ngl::Vec3>& m_currPos);
    int hashCoords(ngl::Vec3 coordsVec);
    void query(float maxDist, int _id, const std::vector<ngl::Vec3>& m_currPos);
    std::pair<std::vector<int>, std::vector<int>> queryAll(float maxDist, const std::vector<ngl::Vec3>& m_currPos);




private:
    float h_spacing;
    size_t h_numParticles;
    std::vector<ngl::Vec3> h_currPos;
    std::vector<int> cellStart;
    std::vector<int> cellEntries;
    std::vector<int> queryIds;
    int querySize = 0;
    std::vector<int> firstAdjId;
    std::vector<int> adjIds;
    size_t tableSize;





};

#endif //HASH_H