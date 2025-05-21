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

/// @brief Constructor for Hash spatial grid structure.
/// @param spacing - The cell spacing (i.e., voxel size).
/// @param initialCapacity - The expected number of data entries.
Hash::Hash(float spacing, size_t _initialCapacity)
    : m_spacing(spacing), m_dataSize(0)
{
    // Initialize hash table size and internal buffers.
    m_tableSize = 5 * _initialCapacity;
    m_cellStart.resize(m_tableSize + 1, 0);
    m_cellEntries.resize(_initialCapacity);
    m_queryIds.resize(_initialCapacity);
    m_firstAdjId.resize(_initialCapacity + 1);
    m_adjIds.resize(10 * _initialCapacity);
}

/// @brief Converts a 3D position into integer grid coordinates using floor division.
/// @param coordsVec - World-space coordinate to convert.
/// @return Discrete coordinate vector hashed to grid cell.
ngl::Vec3 Hash::makeHash(ngl::Vec3 coordsVec)
{
    coordsVec.m_x = std::floor(coordsVec.m_x / m_spacing);
    coordsVec.m_y = std::floor(coordsVec.m_y / m_spacing);
    coordsVec.m_z = std::floor(coordsVec.m_z / m_spacing);
    return coordsVec;
}

/// @brief Hash function mapping grid coordinates to an integer hash key.
/// @param coordsVec - Integer grid cell coordinates.
/// @return Hash key (index into m_cellStart).
int Hash::hashCoords(ngl::Vec3 coordsVec)
{
    auto hashed =
        static_cast<int>(coordsVec.m_x) * 92837111 ^
        static_cast<int>(coordsVec.m_y) * 689287499 ^
        static_cast<int>(coordsVec.m_z) * 283923481;
    return std::abs(hashed) % m_tableSize;
}

/// @brief Builds the hash table for a set of input positions.
/// @param positions - World-space particle positions to insert into the grid.
void Hash::buildHash(const std::vector<ngl::Vec3>& positions)
{
    m_dataSize = positions.size();

    // Resize internal buffers if the data size exceeds current allocation
    if (m_cellEntries.size() < m_dataSize)
    {
        m_cellEntries.resize(m_dataSize);
        m_queryIds.resize(m_dataSize);
        m_firstAdjId.resize(m_dataSize + 1);
    }

    // Zero-initialize the cellStart array
    std::fill(m_cellStart.begin(), m_cellStart.end(), 0);

    // Count the number of particles per cell
    for (size_t id = 0; id < m_dataSize; ++id)
    {
        auto h = makeHash(positions[id]);
        auto hashed = hashCoords(h);
        m_cellStart[hashed]++;
    }

    auto start = 0;
    for (auto i = 0; i < m_tableSize; ++i)
    {
        start += m_cellStart[i];
        m_cellStart[i] = start;
    }
    m_cellStart[m_tableSize] = start;

    // Place entries into appropriate buckets
    for (size_t id = 0; id < m_dataSize; ++id)
    {
        auto h = makeHash(positions[id]);
        auto hashed = hashCoords(h);
        m_cellStart[hashed]--;
        m_cellEntries[m_cellStart[hashed]] = id;
    }
}

/// @brief Queries all neighbouring particles within a spatial radius from a given particle.
/// @param _maxDist - Radius of query region (in grid units).
/// @param _id - Index of particle for which we want neighbours.
/// @param positions - World-space coordinates of all particles.
void Hash::query(float maxDist, int _id, const std::vector<ngl::Vec3>& _positions)
{
    ngl::Vec3 posVec = _positions[_id];
    ngl::Vec3 queryVec = makeHash(posVec);

    // Define bounds for neighborhood search
    auto x0 = queryVec.m_x - maxDist;
    auto y0 = queryVec.m_y - maxDist;
    auto z0 = queryVec.m_z - maxDist;

    auto x1 = queryVec.m_x + maxDist;
    auto y1 = queryVec.m_y + maxDist;
    auto z1 = queryVec.m_z + maxDist;

    m_querySize = 0;

    // Iterate over surrounding cells in 3D grid
    for (auto xi = x0; xi <= x1; ++xi)
    {
        for (auto yi = y0; yi <= y1; ++yi)
        {
            for (auto zi = z0; zi <= z1; ++zi)
            {
                ngl::Vec3 h(xi, yi, zi);
                auto hashed = hashCoords(h);
                auto start = m_cellStart[hashed];
                auto end = m_cellStart[hashed + 1];

                // Collect all particle indices in this hashed cell
                for (auto i = start; i < end; ++i)
                {
                    if (m_querySize >= m_queryIds.size())
                    {
                        // Resize dynamically if needed
                        m_queryIds.resize(m_queryIds.size() * 2);
                    }

                    m_queryIds[m_querySize] = m_cellEntries[i];
                    m_querySize++;
                }
            }
        }
    }
}

/// @brief Runs a global proximity query on all particles.
/// @param maxDist - Search radius.
/// @param positions - All particle positions.
/// @return A pair of vectors: first contains offsets (start index per particle),
///         second contains adjacent particle indices.
std::pair<std::vector<int>, std::vector<int>> Hash::queryAll(float _maxDist, const std::vector<ngl::Vec3>& _positions)
{
    m_dataSize = _positions.size();

    if (m_firstAdjId.size() < m_dataSize + 1)
    {
        m_firstAdjId.resize(m_dataSize + 1);
    }

    auto adjCount = 0;
    float maxDist2 = _maxDist * _maxDist;

    // Loop through each particle and find nearby neighbors
    for (size_t id = 0; id < m_dataSize; ++id)
    {
        auto id0 = id;
        m_firstAdjId[id0] = adjCount;

        query(_maxDist, id0, _positions);

        for (auto i = 0; i < m_querySize; ++i)
        {
            auto id1 = m_queryIds[i];

            // Skip duplicate or symmetric pairs
            if (id1 >= id0)
                continue;

            float dist2 = (_positions[id0] - _positions[id1]).lengthSquared();
            if (dist2 > maxDist2)
                continue;

            if (adjCount >= m_adjIds.size())
            {
                m_adjIds.resize(adjCount * 2);
            }
            m_adjIds[adjCount++] = id1;
        }
    }
    m_firstAdjId[m_dataSize] = adjCount;
    return {m_firstAdjId, m_adjIds};
}
