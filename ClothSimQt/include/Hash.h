#ifndef HASH_H
#define HASH_H

#include <vector>
#include <ngl/Vec3.h>

/// @brief Spatial hashing structure for neighbor search.
class Hash
{
public:
    /// @brief Constructor.
    /// @param _spacing Grid cell size.
    /// @param initialCapacity Initial number of hash buckets.
    Hash(float _spacing, size_t _initialCapacity = 1000);

    /// @brief Convert position to grid cell coordinates.
    /// @param _coordsVec Position in world space.
    /// @return Discrete cell coordinates.
    ngl::Vec3 makeHash(ngl::Vec3 _coordsVec);

    /// @brief Build hash table from positions.
    /// @param positions Particle positions.
    void buildHash(const std::vector<ngl::Vec3>& _positions);

    /// @brief Hash a coordinate to an index.
    /// @param _coordsVec Grid cell coordinates.
    /// @return Hash index.
    int hashCoords(ngl::Vec3 _coordsVec);

    /// @brief Query neighboring particles for a given particle.
    /// @param _maxDist Search radius.
    /// @param _id Index of particle to query around.
    /// @param positions Particle positions.
    void query(float _maxDist, int _id, const std::vector<ngl::Vec3>& _positions);

    /// @brief Query neighbors for all particles.
    /// @param _maxDist Search radius.
    /// @param positions Particle positions.
    /// @return Pair of adjacency list data: first indices and IDs.
    std::pair<std::vector<int>, std::vector<int>> queryAll(float _maxDist, const std::vector<ngl::Vec3>& _positions);

private:
    /// @brief Cell size for hashing.
    float m_spacing;

    size_t m_numParticles;

    // @brief Arrays for spatial hash indexing
    std::vector<int> m_cellStart;
    std::vector<int> m_cellEntries;
    std::vector<int> m_queryIds;

    int m_querySize = 0;

    /// @brief First index in adjacency list per particle.
    std::vector<int> m_firstAdjId;

    /// @brief Hashed particle positions.
    std::vector<ngl::Vec3> m_hashedPoints;

    /// @brief Flattened list of adjacent particle indices.
    std::vector<int> m_adjIds;

    /// @brief Size of spatial domain.
    size_t m_domainSize = 0;

    /// @brief Size of hash table.
    size_t m_tableSize;
    size_t m_dataSize;
};

#endif // HASH_H
