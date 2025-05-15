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
#include <Constraints.h>
#include <cstdlib>
#include <ctime>



Cloth::Cloth(size_t _numX, size_t _numY, float yOffset, float spacing):
    num_Particles((_numX + 1) * (_numY + 1)),
    m_hash(spacing, num_Particles),
    m_constraints(num_Particles, _numX, _numY)

{
    m_currPos.resize(num_Particles);
    m_prevPos.resize(num_Particles);
    m_restPos.resize(num_Particles);
    m_vel.resize(num_Particles);
    m_invMass.resize(num_Particles);
    m_normals.resize(num_Particles);
    m_faceNormals.resize(_numX * _numY * 2);
    m_pWindForce.resize(num_Particles);

    generateMesh();

    //opengl connection
    clothVAO = ngl::vaoFactoryCast<ngl::MultiBufferVAO>(
        ngl::VAOFactory::createVAO(ngl::multiBufferVAO,GL_TRIANGLES));
    if (!clothVAO)
    {
        std::cerr << "ClothVAO is null in Cloth constructor\n";
        return;
    }
    clothVAO->bind();

    // Setup Buffer 0 for Vertex Positions (managed by MultiBufferVAO)
    clothVAO->setData(ngl::MultiBufferVAO::VertexData(m_currPos.size() * sizeof(ngl::Vec3), m_currPos[0].m_x));

    // Setup EBO (Element Buffer Object for indices)
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, triIds.size() * sizeof(GLuint), triIds.data(), GL_STATIC_DRAW);

    // Setup VBO for Normals (m_normalVBO - we manage this one manually with the VAO)
    glGenBuffers(1, &m_normalVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_normalVBO);
    glBufferData(GL_ARRAY_BUFFER, m_normals.size() * sizeof(ngl::Vec3), nullptr, GL_DYNAMIC_DRAW); // Initialize with null data for dynamic updates

    clothVAO->unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Unbind the VBO after VAO unbind
    // EBO remains bound to the VAO state, no need to unbind GL_ELEMENT_ARRAY_BUFFER here generally.

    //calculateNormals(); // Calculate initial normals

}

void Cloth::generateMesh()
{
    //make particle grid, make functiyon?
    for (auto _xi = 0; _xi <= _numX; ++_xi)
    {
        for (auto _yi = 0; _yi <= _numY; ++_yi)
        {
            auto _id = _xi * (_numY + 1) + _yi;
            m_currPos[_id].set((-static_cast<float>(_numX) * 0.5f + _xi) * spacing, static_cast<float>(yOffset), (-static_cast<float>(_numY) * 0.5f + _yi) * spacing);
            m_vel[_id].set(0.0f, 0.0f, 0.0f);
            m_invMass[_id] = 1.0f;
        }
    }
    auto jitter = 0.001* spacing;

    for (auto &pos : m_currPos) //use this templatye
    {

        float randX = static_cast<float>(std::rand()) / RAND_MAX; // 0 to 1
        float randY = static_cast<float>(std::rand()) / RAND_MAX;
        float randZ = static_cast<float>(std::rand()) / RAND_MAX;

        ngl::Vec3 jitterVec = jitter * ngl::Vec3(randX, randY, randZ);
        pos += jitterVec;
    }

    m_prevPos= m_currPos;
    m_restPos=m_currPos;

    //cretae hash
    m_constraints.makeConstraintPairs();
    restLengths= m_constraints.calRestLengths(m_currPos);


    //FIND TRINAGLE INDEXES, make a function??
    //triIds= array for my triangles indexes
    int row = _numY + 1;
    for(int i=0; i<_numX; ++i) {
        for(int j=0; j<_numY; ++j) {
            unsigned int topLeft     = i    * row + j;
            unsigned int topRight    = (i+1)* row + j;
            unsigned int bottomLeft  = i    * row + (j+1);
            unsigned int bottomRight = (i+1)* row + (j+1);
            // Tri 1 in quad
            triIds.push_back(topLeft);
            triIds.push_back(bottomLeft);
            triIds.push_back(topRight);
            // Tri 2 in quad
            triIds.push_back(topRight);
            triIds.push_back(bottomLeft);
            triIds.push_back(bottomRight);
        }
    }
}

void Cloth::simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & objPos, float &radius, bool m_windTrue, int m_windStrength )
{
    ngl::Vec3 const gravity(0.0f, -9.81f, 0.0f);
    auto subDT =_dt / _numSubsteps;
    auto maxVel = 0.2 * cloth_thickness / subDT;  //bigger thickness bigger maxVel

    //createspatialhash
    m_hash.buildHash(m_currPos);
    auto maxDist= maxVel * subDT;
    std::tie(firstAdjId, adjIds) = m_hash.queryAll(maxDist, m_currPos);

    //per substep & per p
    for (auto step = 0; step < _numSubsteps; ++step)
    {

        std::cout<<"wind " << m_windTrue<<"\n";
        //calWindForce
        if(m_windTrue)
        {
            calWindForce(m_windStrength);
        }



        for (auto p = 0; p < num_Particles; ++p)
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
            groundCollisions(cloth_thickness,p);
        }
        //otuisde as for c in numconstriants
        //make and

        m_constraints.solveConstraints(restLengths, subDT, m_invMass, m_currPos);
        solveCollisions();
        objectCollisions(objPos, radius);

        //update velocities
        for(auto p= 0; p < num_Particles; ++p)
        {
            if (m_invMass[p]>0)
            {
                m_vel[p]= (m_currPos[p]- m_prevPos[p])/ subDT;
            }
        }
        //update mesh

    }
}

void Cloth::groundCollisions(float cloth_thickness, int p)
{

    auto p_y = m_currPos[p].m_y;
    auto ground_level= 0.5f * cloth_thickness ;
    if (m_invMass[p]>0) //anchred in space =infitemass= inversemass =0
    {
        if (p_y < ground_level)
        {
            auto damping = 0.5f; //reduce bounce
            auto posDiff= m_currPos[p]-m_prevPos[p];
            m_currPos[p] = m_prevPos[p] + (posDiff * - damping);
            m_currPos[p].m_y=ground_level; //clamp y pos to groun level
        }
    }
}

void Cloth::solveCollisions()
{
    auto thickness2= cloth_thickness * cloth_thickness;
    auto minDist= cloth_thickness;

    for (auto p0 = 0; p0 < num_Particles; ++p0)
    {
        if (m_invMass[p0]>0)
        {
            auto first = firstAdjId[p0];
            auto last = firstAdjId[p0+1];
            for (auto i = first; i < last; ++i)
            {
                auto p1= adjIds[i];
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
                    auto friction= 1.0f;
                    m_currPos[p0] += corrVec0 * friction;
                    m_currPos[p1] += corrVec1 * friction;
                }
            }
        }


    }
}

void Cloth::objectCollisions(ngl::Vec3 & objPos, float &radius)
{
    auto offset= 0.9f;
    for (size_t i = 0; i < num_Particles; ++i)
    {
        if (m_invMass[i] > 0.0f)
        {
            auto dir = m_currPos[i] - objPos;
            auto dist = dir.length();
            if (dist < radius + cloth_thickness + offset)
            {
                dir.normalize();
                auto penetration = radius + cloth_thickness + offset - dist;
                m_currPos[i] += dir * penetration;

                // dampen velocity
                auto vel = m_currPos[i] - m_prevPos[i];
                m_prevPos[i] = m_currPos[i] - vel * 0.5f;
            }
        }
    }
}

void Cloth::calculateNormals()
{
    // zeros
    std::fill(m_normals.begin(), m_normals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));
    std::fill(m_faceNormals.begin(), m_faceNormals.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));

    // Iterate over all triangles
    for (size_t i = 0; i < triIds.size(); i += 3)
    {
        // Get the indices of the vertices for this triangle
        GLuint id0 = triIds[i];
        GLuint id1 = triIds[i + 1];
        GLuint id2 = triIds[i + 2];

        auto p0 = m_currPos[id0];
        auto p1 = m_currPos[id1];
        auto p2 = m_currPos[id2];

        ngl::Vec3 edge1 = p1 - p0;
        ngl::Vec3 edge2 = p2 - p0;

        ngl::Vec3 unNormfaceNormal = edge1.cross(edge2);
        //faceNormal.normalize();

        // Store per-face normal
        m_faceNormals[i / 3] = unNormfaceNormal;

        // Accumulate for vertex normals
        m_normals[id0] += unNormfaceNormal;
        m_normals[id1] += unNormfaceNormal;
        m_normals[id2] += unNormfaceNormal;
    }

    // Normalize vertex normals
    for (auto &n : m_normals)
        n.normalize();
}


void Cloth::calWindForce(float m_windStrength)
{
    double scaledStrength = m_windStrength; //1000.0f
    std::cout<<"wind strength" << scaledStrength <<'\n';
    ngl::Vec3 windDir{1.0f,0.0f,0.0f};
    ngl::Vec3 windVel = windDir* scaledStrength ;

    std::fill( m_pWindForce.begin(),  m_pWindForce.end(), ngl::Vec3(0.0f, 0.0f, 0.0f));

    calculateNormals();


    for (size_t tri = 0; tri < triIds.size(); tri += 3)
    {
        auto id0 = triIds[tri];
        auto id1 = triIds[tri + 1];
        auto id2 = triIds[tri + 2];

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

    if (!clothVAO)
    {
        std::cerr << "clothVAO is null in render()\n";
        return;
    }

    clothVAO->bind();
    // Update and set up Positions (using MultiBufferVAO for buffer 0, attribute location 0)
    clothVAO->setData(0, ngl::MultiBufferVAO::VertexData(
                             m_currPos.size() * sizeof(ngl::Vec3),
                             m_currPos[0].m_x));
    clothVAO->setVertexAttributePointer(0, 3, GL_FLOAT, 0, 0);
    glEnableVertexAttribArray(0);

    // Update and set up Normals (manually using m_normalVBO for attribute location 1)
    glBindBuffer(GL_ARRAY_BUFFER, m_normalVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, m_normals.size() * sizeof(ngl::Vec3), &m_normals[0].m_x);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr); // Attribute location 1 for normals
    glEnableVertexAttribArray(1);

    // EBO is already bound to the VAO from the constructor (glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);)
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(triIds.size()), GL_UNSIGNED_INT, nullptr);

    // Disable attribute arrays
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);

    clothVAO->unbind();
    glBindBuffer(GL_ARRAY_BUFFER, 0); // Unbind VBO after VAO unbind
}
