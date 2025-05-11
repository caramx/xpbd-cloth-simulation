//
// Created by s5625592 on 10/05/25.
//

#ifndef HASH_H
#define HASH_H

#endif //HASH_H
#include <vector>
class Hash
{
public:
    Hash(float spacing, size_t num_Particles, const std::vector<ngl::Vec3>& m_currPos);
    ngl::Vec3 makeHash(ngl::Vec3 coordsVec);
    void buildHash();
    int hashCoords(ngl::Vec3 coordsVec);
    void query(int _id);
    void queryAll();
    void findRestLength();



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
    float maxDist;



};