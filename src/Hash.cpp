#include "Cloth.h"
#include <iostream>
#include <ngl/Random.h>
#include <algorithm>
#include <fstream>
#include <ngl/VAOPrimitives.h>
#include <ngl/Mat4.h>
#include <ngl/ShaderLib.h>
#include <ngl/Transformation.h>
#include <ngl/Util.h>
#include <ngl/MultiBufferVAO.h>
#include <ngl/VAOFactory.h>
#include <algorithm>
#include <Hash.h>

Hash::Hash(float spacing, size_t num_Particles, const std::vector<ngl::Vec3>& m_currPos):
h_spacing(spacing), h_numParticles(num_Particles), h_currPos(m_currPos)
{
    tableSize= 5 * h_numParticles;
    cellStart.resize(tableSize+1);
    cellEntries.resize(h_numParticles);
    queryIds.resize(h_numParticles);
    firstAdjId.resize(h_numParticles + 1);
    adjIds.resize(10 * h_numParticles);
}

ngl::Vec3 Hash::makeHash(ngl::Vec3 coordsVec)
{
    coordsVec.m_x = std::floor(coordsVec.m_x/ h_spacing);
    coordsVec.m_y = std::floor(coordsVec.m_y/ h_spacing);
    coordsVec.m_z = std::floor(coordsVec.m_z/ h_spacing);
    return (coordsVec);
}

int Hash::hashCoords(ngl::Vec3 coordsVec)
{
    auto hashed =
        static_cast<int>(coordsVec.m_x)* 92837111 ^
            static_cast<int>(coordsVec.m_y) * 689287499 ^
                static_cast<int>(coordsVec.m_z) * 283923481;
    return std::abs(hashed) % tableSize;
}

void Hash::buildHash()
{
    std::fill(cellStart.begin(), cellStart.end(), 0);
    std::fill(cellEntries.begin(), cellEntries.end(), 0);

    for (size_t _id = 0; _id < h_numParticles; ++_id)
    {
        ngl::Vec3 hashVec = h_currPos[_id];
        auto h = makeHash(hashVec); //fl coord to discrete gid index -floored and divided by spaci g
        auto hashed= hashCoords(h); // grid coords mapped to index
        cellStart[hashed]++;
    }

    auto start=0;
    for ( auto i =0; i< tableSize; i++)
    {
        start+=cellStart[i];
        cellStart[i] = start;
    }
    cellStart[tableSize] = start;

    for (size_t _id = 0; _id < h_numParticles; ++_id)
    {
        ngl::Vec3 coordsVec = h_currPos[_id];
        auto h = makeHash(coordsVec);
        auto hashed= hashCoords(h);
        cellStart[hashed]--;
        cellEntries[cellStart[hashed]]= _id;
    }
}

void Hash::query(int _id)
{
     //work out where this coming from
    ngl::Vec3 posVec= h_currPos[_id];
    ngl::Vec3 queryVec= makeHash(posVec);

    auto x0= queryVec.m_x - maxDist;
    auto y0= queryVec.m_y - maxDist;
    auto z0= queryVec.m_z - maxDist;

    auto x1= queryVec.m_x + maxDist;
    auto y1= queryVec.m_y + maxDist;
    auto z1= queryVec.m_z + maxDist;

    querySize=0;
    for(auto xi = x0; xi<= x1; xi++)
    {
        for (auto yi = y0; yi <= y1; yi++)
        {
            for (auto zi = z0; zi <= z1; zi++)
            {
                ngl::Vec3 h(xi, yi, zi);
                auto hashed= hashCoords(h);

                auto start= cellStart[hashed];
                auto end= cellStart[hashed+1];

                for(auto i= start; i< end; i++)
                {
                    queryIds[querySize]= cellEntries[i];
                    querySize++;
                }
            }
        }
    }
}

void Hash::queryAll()
{

    auto _num= 0;
    float maxDist2 = maxDist * maxDist;
    for (size_t _id = 0; _id < h_numParticles; ++_id)
    {
        auto _id0 = _id;
        firstAdjId[_id0] = _num;
        query(_id0);
        for(auto i=0; i < querySize; i++)
        {
            auto _id1 = queryIds[i];
            if (_id1 >= _id0)
                continue;
            float dist2 = (h_currPos[_id0] - h_currPos[_id1]).lengthSquared();
            if (dist2 > maxDist2)
                continue;
            if (_num >= adjIds.size())
            {
                adjIds.resize(_num*2);
            }
            adjIds[_num++] = _id1;

        }
    }
    firstAdjId[h_numParticles] = _num;
}





