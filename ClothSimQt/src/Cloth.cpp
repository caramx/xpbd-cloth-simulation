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
#include <Torus.h>
#include <Constraints.h>
#include <cstdlib>
#include <ctime>



Cloth::Cloth():
    m_numParticles((m_numX + 1) * (m_numY + 1)),
    m_hash(m_spacing),
    m_constraints(m_numParticles, m_numX, m_numY)

{
    m_currPos.resize(m_numParticles);
    m_prevPos.resize(m_numParticles);
    m_restPos.resize(m_numParticles);
    m_vel.resize(m_numParticles);
    m_invMass.resize(m_numParticles);
    m_normals.resize(m_numParticles);
    m_faceNormals.resize(m_numX * m_numY * 2);
    m_pWindForce.resize(m_numParticles);

    generateMesh();

    //opengl connection
    m_clothVAO = ngl::vaoFactoryCast<ngl::MultiBufferVAO>(
        ngl::VAOFactory::createVAO(ngl::multiBufferVAO,GL_TRIANGLES));
    if (!m_clothVAO)
    {
        std::cerr << "lothVAO is null in Cloth constructor\n";
        return;
    }
    m_clothVAO->bind();

    // Setup Buffer 0 for Vertex Positions (managed by MultiBufferVAO)
    m_clothVAO->setData(ngl::MultiBufferVAO::VertexData(m_currPos.size() * sizeof(ngl::Vec3), m_currPos[0].m_x));

    // Setup EBO (Element Buffer Object for indices)
    glGenBuffers(1, &m_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_triIds.size() * sizeof(GLuint), m_triIds.data(), GL_STATIC_DRAW);

    // Setup VBO for Normals (m_normalVBO - we manage this one manually with the VAO)
    glGenBuffers(1, &m_normalVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_normalVBO);
    glBufferData(GL_ARRAY_BUFFER, m_normals.size() * sizeof(ngl::Vec3), nullptr, GL_DYNAMIC_DRAW); // Initialize with null data for dynamic updates

    m_clothVAO->unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Unbind the VBO after VAO unbind
    // EBO remains bound to the VAO state, no need to unbind GL_ELEMENT_ARRAY_BUFFER here generally.

    //calculateNormals(); // Calculate initial normals

}


void Cloth::generateMesh()
{


    //make particle grid, make functiyon?
    for (auto _xi = 0; _xi <= m_numX; ++_xi)
    {
        for (auto _yi = 0; _yi <= m_numY; ++_yi)
        {
            auto _id = _xi * (m_numY + 1) + _yi;
            m_currPos[_id].set((-static_cast<float>(m_numX) * 0.5f + _xi) * m_spacing, static_cast<float>(m_yOffset), (-static_cast<float>(m_numY) * 0.5f + _yi) * m_spacing);
            m_vel[_id].set(0.0f, 0.0f, 0.0f);
            m_invMass[_id] = 1.0f;
        }
    }

    addRandomness();


    m_prevPos= m_currPos;
    m_restPos=m_currPos;

    //cretae hash
    m_constraints.makeConstraintPairs();
    m_restLengths= m_constraints.calRestLengths(m_currPos);


    //FIND TRINAGLE INDEXES, make a function??
    //triIds= array for my triangles indexes
    int row = m_numY + 1;
    for(int i=0; i<m_numX; ++i) {
        for(int j=0; j<m_numY; ++j) {
            unsigned int topLeft     = i    * row + j;
            unsigned int topRight    = (i+1)* row + j;
            unsigned int bottomLeft  = i    * row + (j+1);
            unsigned int bottomRight = (i+1)* row + (j+1);
            // Tri 1 in quad
            m_triIds.push_back(topLeft);
            m_triIds.push_back(bottomLeft);
            m_triIds.push_back(topRight);
            // Tri 2 in quad
            m_triIds.push_back(topRight);
            m_triIds.push_back(bottomLeft);
            m_triIds.push_back(bottomRight);

            m_edgeIds.push_back(topLeft);
            m_edgeIds.push_back(topRight);

            //edgeIds.push_back(topLeft);
            // edgeIds.push_back(bottomLeft);


        }
    }
}


void Cloth::addRandomness()
{

    auto jitter = 0.001* m_spacing;

    for (auto &pos : m_currPos) //use this templatye
    {

        float randX = static_cast<float>(std::rand()) / RAND_MAX; // 0 to 1
        float randY = static_cast<float>(std::rand()) / RAND_MAX;
        float randZ = static_cast<float>(std::rand()) / RAND_MAX;

        ngl::Vec3 jitterVec = jitter * ngl::Vec3(randX, randY, randZ);
        pos += jitterVec;
    }
}



void Cloth::simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & _objPos, float & _radius, bool m_noObj, std::string _obj)
{

    std::cout<<"weight " << m_clothThickness <<"\n";
    ngl::Vec3 const gravity(0.0f, -9.81f, 0.0f);
    auto subDT =_dt / _numSubsteps;
    auto maxVel = 0.2 * m_clothThickness / subDT;  //bigger thickness bigger maxVel

    //createspatialhash
    m_hash.buildHash(m_currPos);
    auto maxDist= maxVel * subDT;
    std::tie(m_pFirstAdjId, m_pAdjIds) = m_hash.queryAll(maxDist, m_currPos);

    std::fill(m_invMass.begin(), m_invMass.end(), 1.0f);

    //per substep & per p
    for (auto step = 0; step < _numSubsteps; ++step)
    {


        //calWindForce
        if(m_windTrue)
        {
            calWindForce();
        }

        if(m_hanging)
        {


            int row = m_numY + 1;  // Number of particles per row

            int farLeftIndex = 0;
            int farRightIndex = (m_numX) * row;
            int frontRightIndex = (m_numX) * row + m_numY;            // First particle (top-left corner)
            int frontLeftIndex = m_numX;
            //std::
            m_invMass[farLeftIndex]= 0.0f;
            m_invMass[farRightIndex] = 0.0f;
            m_vel[farLeftIndex].set( 0.0f, 0.0f, 0.0f);
            m_vel[farRightIndex].set( 0.0f, 0.0f, 0.0f);


        }

        for (auto p = 0; p < m_numParticles; ++p)
        {
            if (m_invMass[p]>0) //anchred in space =infitemass= inversemass =0
            {
                m_vel[p] += gravity * subDT;
                if(m_windTrue)
                {
                    m_vel[p] += (m_pWindForce[p] * m_invMass[p]) * subDT;
                }

                auto c_vel= m_vel[p].length();
                if(c_vel>maxVel)
                {
                    m_vel[p] *= maxVel/ c_vel;  // maxVel/c_vel are scalar speeds and make up fatctor to scale
                }
            }
            m_prevPos[p] = m_currPos[p];
            m_currPos[p] += m_vel[p] * subDT;
            //for p in particles...
            groundCollisions(p);
        }
        //otuisde as for c in numconstriants
        //make and

        m_constraints.solveConstraints(m_restLengths, subDT, m_invMass, m_currPos);
        solveCollisions();
        if (m_noObj==false)
        {
            objectCollisions(_objPos, _radius, _obj, maxDist);
        }

        //update velocities
        for(auto p= 0; p < m_numParticles; ++p)
        {
            if (m_invMass[p]>0)
            {
                m_vel[p]= (m_currPos[p]- m_prevPos[p])/ subDT;
            }
        }

    }
}

void Cloth::groundCollisions(int _p)
{

    auto p_y = m_currPos[ _p].m_y;
    auto ground_level= 0.5f *  m_clothThickness;
    if (m_invMass[ _p]>0) //anchred in space =infitemass= inversemass =0
    {
        if (p_y < ground_level)
        {
            auto damping = 0.5f; //reduce bounce
            auto posDiff= m_currPos[_p]-m_prevPos[_p];
            m_currPos[_p] = m_prevPos[_p] + (posDiff * - damping);
            m_currPos[_p].m_y=ground_level; //clamp y pos to groun level
        }
    }
}

void Cloth::solveCollisions()
{
    auto thickness2= m_clothThickness * m_clothThickness;
    auto minDist= m_clothThickness;

    for (auto p0 = 0; p0 < m_numParticles; ++p0)
    {
        if (m_invMass[p0]>0)
        {
            auto first = m_pFirstAdjId[p0];
            auto last = m_pFirstAdjId[p0+1];
            for (auto i = first; i < last; ++i)
            {
                auto p1= m_pAdjIds[i];
                if(m_invMass[p1]>0)
                {
                    auto posDiff = m_currPos[p1] - m_currPos[p0];
                    auto dist = posDiff.length();
                    auto dist2 = dist * dist;
                    if(dist2>thickness2 || dist2 != 0.0)
                    {
                        auto restDiff= m_restPos[p0]- m_restPos[p1];
                        auto restDist= restDiff.length();
                        auto restDist2= restDist* restDist;
                        if (restDist2<thickness2)
                        {
                            minDist = restDist;
                        }
                    }

                    //pos correction
                    auto scaleF= (minDist- dist)/dist;
                    m_currPos[p0] -= posDiff * scaleF * 0.5f;
                    m_currPos[p1] += posDiff * scaleF * 0.5f;

                    //vel corr
                    auto velDiffp0 = m_currPos[p0] - m_prevPos[p0];
                    auto velDiffp1 = m_currPos[p1] - m_prevPos[p1];

                    //avg vel
                    auto velAvg= (velDiffp0 + velDiffp1)* 0.5f;

                    //corr vel
                    auto corrVec0= velAvg - velDiffp0;
                    auto corrVec1= velAvg - velDiffp1;

                    //friction?
                    auto friction= 0.5f;
                    m_currPos[p0] += corrVec0 * friction;
                    m_currPos[p1] += corrVec1 * friction;
                }
            }
        }


    }
}

ngl::Vec3 Cloth::closestPointOnTriangle(const ngl::Vec3& P, const ngl::Vec3& A, const ngl::Vec3& B, const ngl::Vec3& C)
{

    auto AB = B - A;
    auto AC = C - A;
    auto AP = P - A;
              // Compute dot products
    float d1 = AB.dot(AP);
    float d2 = AC.dot(AP);
              // Check if P is in vertex region outside A
    if (d1 <= 0.0f && d2 <= 0.0f)
        return A;
           // Check if P is in vertex region outside B
    auto BP = P - B;
    auto d3 = AB.dot(BP);
    auto d4 = AC.dot(BP);
    if (d3 >= 0.0f && d4 <= d3)
        return B;
           // Check if P is in edge region of AB
    auto vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
    {
        float v = d1 / (d1 - d3);
    return A + v * AB;
    }

 // Check if P is in vertex region outside C
   auto CP = P - C;
   auto d5 = AB.dot(CP);
   auto d6 = AC.dot(CP);
   if (d6 >= 0.0f && d5 <= d6)
     return C;

  // Check if P is in edge region of AC
   auto vb = d5 * d2 - d1 * d6;
   if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
   {
     auto w = d2 / (d2 - d6);
   return A + w * AC;
   }

 // Check if P is in edge region of BC
   auto va = d3 * d6 - d5 * d4;
   if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f)
   {
     auto w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
   return B + w * (C - B);
   }

 // P is inside face region. Compute barycentric coordinates (u, v, w)
   auto denom = 1.0f / (va + vb + vc);
   auto v = vb * denom;
   auto w = vc * denom;
   return A + AB * v + AC * w;

}

void Cloth::objectCollisions(ngl::Vec3 & _objPos, float & _radius,  std::string _obj, float maxDist )
 {
     auto offset= 0.9f;

    if(_obj== "SPHERE")
    {

        for (size_t i = 0; i < m_numParticles; ++i)
        {
            if (m_invMass[i] > 0.0f)
            {


                auto dir = m_currPos[i] - _objPos;
                auto dist = dir.length();
                if (dist < _radius + m_clothThickness + offset)
                {
                    dir.normalize();
                     auto penetration = _radius + m_clothThickness + offset - dist;
                    m_currPos[i] += dir * penetration;

                                // dampen velocity
                    auto vel = m_currPos[i] - m_prevPos[i];
                    m_prevPos[i] = m_currPos[i] - vel * 0.5f;

                }

            }
        }
    }
    if(_obj== "TORUS")
    {
        std::vector<ngl::Vec3> triangleCenters;

        triangleCenters.reserve(m_torusTriangles.size());
        for(const auto& tri : m_torusTriangles)
        {
            ngl::Vec3 center = (tri[0] + tri[1] + tri[2]) / 3.0f;
            triangleCenters.push_back(center);
        }

        // Create a separate hash for triangle centers with appropriate size
        Hash triangleHash(m_clothThickness * 5.0f);
        triangleHash.buildHash(triangleCenters);

        maxDist+=1.2;
        // Use the new hash to query all particles against triangle centers
        std::vector<int> triFirstAdjId;
        std::vector<int> triAdjIds;
        std::tie(triFirstAdjId, triAdjIds) = triangleHash.queryAll(maxDist, m_currPos);

        // For each particle
        for(size_t i = 0; i < m_numParticles; ++i)
        {
            if (m_invMass[i] <= 0.0f) continue; // Skip fixed particles

            // Get the query results
            int queryStart = triFirstAdjId[i];
            int queryEnd = triFirstAdjId[i+1];

            // Check only nearby triangles
            for(int q = queryStart; q < queryEnd; ++q)
            {
                int triIdx = triAdjIds[q];

                if(triIdx >= 0 && triIdx < m_torusTriangles.size())
                {
                    const auto& tri = m_torusTriangles[triIdx];

                    // Your existing closest point and collision code
                    auto v0 = tri[0];
                    auto v1 = tri[1];
                    auto v2 = tri[2];

                    auto closestP = closestPointOnTriangle(m_currPos[i], v0, v1, v2);
                    auto dir = m_currPos[i] - closestP;
                    auto dist = dir.length();

                    if (dist < m_clothThickness + offset)
                    {
                        // Collision response
                        dir.normalize();
                        auto penetration = m_clothThickness + offset - dist;
                        m_currPos[i] += dir * penetration;

                        // Dampen velocity
                        auto vel = m_currPos[i] - m_prevPos[i];
                        m_prevPos[i] = m_currPos[i] - vel * 0.5f;
                    }
                }
            }
        }
    }

    if(_obj==" TRIANGLE")
    {


    }
}

void Cloth::calculateNormals()
{
    // zeros
    std::fill(m_normals.begin(), m_normals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    std::fill(m_faceNormals.begin(), m_faceNormals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));

    // Iterate over all triangles
    for (size_t i = 0; i < m_triIds.size(); i += 3)
    {
        // Get the indices of the vertices for this triangle
        GLuint id0 = m_triIds[i];
        GLuint id1 = m_triIds[i + 1];
        GLuint id2 = m_triIds[i + 2];

        auto p0 = m_currPos[id0];
        auto p1 = m_currPos[id1];
        auto p2 = m_currPos[id2];

        ngl::Vec3 edge1 = p1 - p0;
        ngl::Vec3 edge2 = p2 - p0;

        ngl::Vec3 unNormFaceNormal = edge1.cross(edge2);
        //faceNormal.normalize();

        // Store per-face normal
        m_faceNormals[i / 3] = unNormFaceNormal;

        // Accumulate for vertex normals
        m_normals[id0] += unNormFaceNormal;
        m_normals[id1] += unNormFaceNormal;
        m_normals[id2] += unNormFaceNormal;
    }

    // Normalize vertex normals
    for (auto &n : m_normals)
        n.normalize();
}


void Cloth::calWindForce()
{
    double scaledStrength = m_windStrength/1+ m_clothThickness; //1000.0f

    ngl::Vec3 windVel = m_windDir* scaledStrength ;

    std::fill( m_pWindForce.begin(),  m_pWindForce.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));

    calculateNormals();


    for (size_t tri = 0; tri < m_triIds.size(); tri += 3)
    {
        auto id0 = m_triIds[tri];
        auto id1 = m_triIds[tri + 1];
        auto id2 = m_triIds[tri + 2];

        ngl::Vec3 unnormalized_face_normal = m_faceNormals[tri / 3];

        // Calculate the actual face area using the length of the unnormalized normal
        float faceArea = unnormalized_face_normal.length() * 0.5f;

        // Create a normalized version of the face normal for dot product and force direction
        ngl::Vec3 normalized_face_normal = unnormalized_face_normal;
        // Add a check for zero-length normal to prevent division by zero if triangle is degenerate
        if (unnormalized_face_normal.lengthSquared() > std::numeric_limits<float>::epsilon())
        {
            normalized_face_normal.normalize();
        }
        else
        {
            // Handle degenerate triangle case, e.g., by applying no wind force or logging an error
            normalized_face_normal.set(0.0f, 0.0f, 0.0f); // Or continue to next triangle
        }

        auto avgTriVel = (m_vel[id0] + m_vel[id1] + m_vel[id2]) / 3.0f;
        auto relativeWindVel = windVel - avgTriVel;

        // Use the NORMALIZED face normal for the dot product
        auto forceFactor = relativeWindVel.dot(normalized_face_normal);

        if (forceFactor > 0.0f)
        {
            // Apply force proportional to faceArea, in the direction of the NORMALIZED face normal
            auto perTriForce = faceArea * normalized_face_normal * forceFactor;
            auto perParticleForce = perTriForce / 3.0f;

            m_pWindForce[id0] += perParticleForce;
            m_pWindForce[id1] += perParticleForce;
            m_pWindForce[id2] += perParticleForce;
        }
    }

}

void Cloth::setWindDir(ngl::Vec3 value)
{
    m_windDir = value;
}

void Cloth::setWind(bool ticked)
{
    if (ticked)
    {
        m_windTrue=true;
    }
    else m_windTrue=false;
}

void Cloth::setWindStrength(int value)
{
    m_windStrength= value;
}

void Cloth::setThickness(float value)
{
    m_clothThickness=value;
}

void Cloth::setHanging(bool ticked)
{
    if (ticked)
    {
        m_hanging= true;
    }
    else m_hanging =false;
}

void Cloth::getTriangles(std::vector<std::array<ngl::Vec3, 3>>& torusTriangles )
{
    m_torusTriangles= torusTriangles;
    std::cout << "Received " << m_torusTriangles.size() << " triangles for collision" << std::endl;
}

void Cloth::resetCloth()
{
    m_currPos = m_restPos;
    m_prevPos = m_restPos;
    std::fill(m_normals.begin(), m_normals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    std::fill(m_faceNormals.begin(), m_faceNormals.end(), ngl::Vec3(0.0f,0.0f,0.0f));
    std::fill(m_vel.begin(), m_vel.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));

}

void Cloth::render()
{
    calculateNormals();

    if (!m_clothVAO)
    {
        std::cerr << "m_clothVAO is null in render()\n";
        return;
    }

    m_clothVAO->bind();
    // Update and set up Positions (using MultiBufferVAO for buffer 0, attribute location 0)
    m_clothVAO->setData(0, ngl::MultiBufferVAO::VertexData(
                             m_currPos.size() * sizeof(ngl::Vec3),
                             m_currPos[0].m_x));
    m_clothVAO->setVertexAttributePointer(0, 3, GL_FLOAT, 0, 0);
    glEnableVertexAttribArray(0);

    // Update and set up Normals (manually using m_normalVBO for attribute location 1)
    glBindBuffer(GL_ARRAY_BUFFER, m_normalVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, m_normals.size() * sizeof(ngl::Vec3), &m_normals[0].m_x);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr); // Attribute location 1 for normals
    glEnableVertexAttribArray(1);

    // EBO is already bound to the VAO from the constructor (glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);)
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_triIds.size()), GL_UNSIGNED_INT, nullptr);

    // Disable attribute arrays
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);

    m_clothVAO->unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Unbind VBO after VAO unbind
}
