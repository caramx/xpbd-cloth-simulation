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

Hash::Hash(float spacing, size_t initialCapacity):
    m_spacing(spacing), m_dataSize(0)
{
    // Initialize with reasonable defaults that can be resized later
    m_tableSize = 5 * initialCapacity;
    m_cellStart.resize(m_tableSize + 1, 0);
    m_cellEntries.resize(initialCapacity);
    m_queryIds.resize(initialCapacity);
    m_firstAdjId.resize(initialCapacity + 1);
    m_adjIds.resize(10 * initialCapacity);
}

ngl::Vec3 Hash::makeHash(ngl::Vec3 coordsVec)
{
    coordsVec.m_x = std::floor(coordsVec.m_x / m_spacing);
    coordsVec.m_y = std::floor(coordsVec.m_y / m_spacing);
    coordsVec.m_z = std::floor(coordsVec.m_z / m_spacing);
    return coordsVec;
}

int Hash::hashCoords(ngl::Vec3 coordsVec)
{
    auto hashed =
        static_cast<int>(coordsVec.m_x)* 92837111 ^
        static_cast<int>(coordsVec.m_y) * 689287499 ^
        static_cast<int>(coordsVec.m_z) * 283923481;
    return std::abs(hashed) % m_tableSize;
}

void Hash::buildHash(const std::vector<ngl::Vec3>& positions)
{
    // Update data size based on input vector
    m_dataSize = positions.size();

    // Resize internal buffers if needed
    if (m_cellEntries.size() < m_dataSize) {
        m_cellEntries.resize(m_dataSize);
        m_queryIds.resize(m_dataSize);
        m_firstAdjId.resize(m_dataSize + 1);
    }

    // Reset cell start counters
    std::fill(m_cellStart.begin(), m_cellStart.end(), 0);

    // Count entries per cell
    for (size_t id = 0; id < m_dataSize; ++id)
    {
        ngl::Vec3 hashVec = positions[id];
        auto h = makeHash(hashVec);
        auto hashed = hashCoords(h);
        m_cellStart[hashed]++;
    }

    // Convert counts to offsets
    auto start = 0;
    for (auto i = 0; i < m_tableSize; i++)
    {
        start += m_cellStart[i];
        m_cellStart[i] = start;
    }
    m_cellStart[m_tableSize] = start;

    // Fill cell entries
    for (size_t id = 0; id < m_dataSize; ++id)
    {
        ngl::Vec3 coordsVec = positions[id];
        auto h = makeHash(coordsVec);
        auto hashed = hashCoords(h);
        m_cellStart[hashed]--;
        m_cellEntries[m_cellStart[hashed]] = id;
    }
}

void Hash::query(float maxDist, int _id, const std::vector<ngl::Vec3>& positions)
{
     //work out where this coming from
    ngl::Vec3 posVec= positions[_id];
    ngl::Vec3 queryVec= makeHash(posVec);

    auto x0= queryVec.m_x - maxDist;
    auto y0= queryVec.m_y - maxDist;
    auto z0= queryVec.m_z - maxDist;

    auto x1= queryVec.m_x + maxDist;
    auto y1= queryVec.m_y + maxDist;
    auto z1= queryVec.m_z + maxDist;

    m_querySize=0;
    for(auto xi = x0; xi<= x1; xi++)
    {
        for (auto yi = y0; yi <= y1; yi++)
        {
            for (auto zi = z0; zi <= z1; zi++)
            {
                ngl::Vec3 h(xi, yi, zi);
                auto hashed= hashCoords(h);

                auto start= m_cellStart[hashed];
                auto end= m_cellStart[hashed+1];

                for(auto i= start; i< end; i++)
                {
                    if (m_querySize >= m_queryIds.size())
                    {
                        // Dynamically resize if needed
                        m_queryIds.resize(m_queryIds.size() * 2);
                    }

                    m_queryIds[m_querySize]= m_cellEntries[i];
                    m_querySize++;
                }
            }
        }
    }
}

std::pair<std::vector<int>, std::vector<int>> Hash::queryAll(float maxDist, const std::vector<ngl::Vec3>& positions)
{

    m_dataSize = positions.size();

    // Resize firstAdjId if needed
    if (m_firstAdjId.size() < m_dataSize + 1) {
        m_firstAdjId.resize(m_dataSize + 1);
    }

    auto adjCount= 0;
    float maxDist2 = maxDist * maxDist;
    for (size_t id = 0; id < m_dataSize; ++id)
    {
        auto id0 = id;
        m_firstAdjId[id0] = adjCount;
        query(maxDist, id0, positions);
        for(auto i=0; i < m_querySize; i++)
        {
            auto id1 = m_queryIds[i];
            if (id1 >= id0) //make sure no duplicate pairs AB, BA
                continue;
           float dist2 = (positions[id0] - positions[id1]).lengthSquared();
            if (dist2 > maxDist2)
                continue;
            if (adjCount >= m_adjIds.size())
            {
                m_adjIds.resize(adjCount*2);
            }
            m_adjIds[adjCount++] = id1;

        }
    }
    m_firstAdjId[m_dataSize] = adjCount;
    return {m_firstAdjId, m_adjIds};
}





