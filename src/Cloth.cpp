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

Cloth::Cloth(size_t _numX, size_t _numY, float zOffset, float spacing)

{
  num_Particles=(_numX + 1) * (_numY + 1);
  m_currPos.resize(num_Particles);
  m_prevPos.resize(num_Particles);
  m_restPos.resize(num_Particles);
  m_vel.resize(num_Particles);
  m_invMass.resize(num_Particles);
  m_tempVec.resize(1);
  //make particle grid
  for (auto _xi = 0; _xi <= _numX; ++_xi)
  {
    for (auto _yi = 0; _yi <= _numY; ++_yi)
    {
      auto _id = _xi * (_numY + 1) + _yi;
      m_currPos[_id].set((-static_cast<float>(_numX) * 0.5f + _xi) * spacing, (static_cast<float>(_numY) * 0.2f + _yi) * spacing,  static_cast<float>(zOffset));
      m_vel[_id].set(0.0f, 0.0f, 0.0f);
      m_invMass[_id] = 1.0f;
    }
  }
  m_prevPos= m_currPos;
  m_restPos=m_currPos;
  Hash(spacing, num_Particles, m_currPos);


//FIND TRINAGLE INDEXES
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

  clothVAO = ngl::vaoFactoryCast<ngl::MultiBufferVAO>(
  ngl::VAOFactory::createVAO(ngl::multiBufferVAO,GL_TRIANGLES));
  glGenBuffers(1, &ebo); // 1 means 1 buffer object
  if (!clothVAO)
  {
    std::cerr << "1clothVAO is null in setCloth()\n";
    return;
  }
  clothVAO->bind();
  clothVAO->setData(ngl::MultiBufferVAO::VertexData(0,0));
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  // use the index buffer ebo to look up vertex positions and vertex buffer (from m_currPos) to fetch the actual positions.
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, triIds.size() * sizeof(GLuint), triIds.data(), GL_STATIC_DRAW);
  clothVAO->unbind();

}
 void Cloth::simulate(float _dt, size_t _numSubsteps)
{
  ngl::Vec3 const gravity(0.0f, -9.81f, 0.0f);
  auto cloth_thickness = 1.0f;
  auto subDT =_dt / _numSubsteps;
  auto maxVel = 0.2 * cloth_thickness / subDT;  //bigger thickness bigger maxVel

  for (auto step = 0; step < _numSubsteps; ++step)
  {
    for (auto p = 0; p < num_Particles; ++p)
    {
      if (m_invMass[p]>0) //anchred in space =infitemass= inversemass =0
      {
        m_vel[p] += gravity * subDT;
        auto c_vel= m_vel[p].length();
        if(c_vel>maxVel)
        {
          m_vel[p] *= maxVel/ c_vel;  // maxVel/c_vel are scalar speeds and make up fatctor to scale
        }
      }
      m_prevPos[p] = m_currPos[p];
      m_currPos[p] += m_vel[p] * subDT;
      groundCollisions(cloth_thickness,p);
    }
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
      auto damping = 1.0f; //reduce bounce
      m_tempVec[0].set(m_currPos[p]-m_prevPos[p]);
      m_currPos[p] = m_prevPos[p] + m_tempVec[0] * (1.0f - damping);
      m_currPos[p].m_y=ground_level; //clamp y pos to groun level
    }
  }
}

void Cloth::solveConstraints(float dt)
{

}

void Cloth::update(float _dt)
{
  std::cout << "Updated" << std::endl;
}

// void Cloth::resetParticle()
// {
//   const auto& vert = m_currPos[_i];  // Get the vertex data for the particle

//   m_restPos[_i].set(vert.x, vert.y, vert.z); // Using the vertex position (x, y, z)
//
//   m_vel[_i] = ngl::Vec3(0.0f, -9.81f, 0.0f);
//
// }

void Cloth::render() const
{
  if (!clothVAO)
  {
    std::cerr << "clothVAO is null in render()\n";
    return;
  }

  clothVAO->bind();
  clothVAO->setData(0, ngl::MultiBufferVAO::VertexData(
      m_currPos.size() * sizeof(ngl::Vec3),
      m_currPos[0].m_x));

  clothVAO->setVertexAttributePointer(0, 3, GL_FLOAT, 0, 0);// the 3 means 3 componetes (xyz) [er vertex attr)
  // Upload triangle indices once
  // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(triIds.size()), GL_UNSIGNED_INT, nullptr);
  //glEnable(GL_PROGRAM_POINT_SIZE);
  //clothVAO->draw();
  //glDisable(GL_PROGRAM_POINT_SIZE);
  clothVAO->unbind();
}


// void Cloth::move(float _dx, float _dy, float _dz)
// {
//   m_pos.m_x +=_dx;
//   m_pos.m_y +=_dy;
//   m_pos.m_z +=_dz;
// }
