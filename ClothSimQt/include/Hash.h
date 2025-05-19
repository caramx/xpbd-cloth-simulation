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
    Hash(float _spacing, size_t initialCapacity = 1000);
    ngl::Vec3 makeHash(ngl::Vec3 _coordsVec);
    void buildHash(const std::vector<ngl::Vec3>& positions);
    int hashCoords(ngl::Vec3 _coordsVec);
    void query(float _maxDist, int _id,const std::vector<ngl::Vec3>& positions);
    std::pair<std::vector<int>, std::vector<int>> queryAll(float _maxDist, const std::vector<ngl::Vec3>& positions);




private:
    float m_spacing;
    size_t m_numParticles;
    std::vector<ngl::Vec3> m_currPos;
    std::vector<int> m_cellStart;
    std::vector<int> m_cellEntries;
    std::vector<int> m_queryIds;
    int m_querySize = 0;
    std::vector<int> m_firstAdjId;
    std::vector<ngl::Vec3> m_hashedPoints;
    std::vector<int> m_adjIds;
    size_t m_domainSize = 0;
    size_t m_tableSize;
    size_t m_dataSize;





};

#endif //HASH_H
