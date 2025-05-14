#ifndef CLOTH_H_
#define ClOTH_H_
#include <vector>
#include <string_view>
#include <ngl/Vec3.h>
#include <ngl/Vec4.h>
#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <ngl/MultiBufferVAO.h>
#include <memory>
#include <QObject>
#include <Hash.h>
#include <Constraints.h>

class Cloth : public QObject
{
  Q_OBJECT
    //Q_PROPERTY(int m_numPerFrame WRITE setNumPerFrame);
public :

    // Change the constructor signature:
    Cloth(size_t _numX, size_t _numY, float yOffset, float spacing);
    //void update(float _dt);
    void render();
    void groundCollisions(float cloth_thickness, int p);
    void objectCollisions(ngl::Vec3 & objPos, float &radius);
    void solveCollisions ();
    void simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & objPos, float &radius);
    void resetCloth();
    void calculateNormals();

    //void move(float _dx, float _dy, float _dz);

    // CPU-side geometry data


private :
    std::vector<ngl::Vec3> m_currPos, m_prevPos, m_restPos, m_vel, m_normals;
    std::vector<float> m_invMass;
    size_t num_Particles;
    std::vector<GLuint> triIds;
    std::vector<int> firstAdjId;
    std::vector<int> adjIds;
    std::vector<float>restLengths;

    Constraints m_constraints;
    Hash m_hash;
    //void resetParticle(size_t _i);
    std::unique_ptr<ngl::MultiBufferVAO> clothVAO;
    float cloth_thickness = 0.1f;
    GLuint ebo;
    GLuint m_normalVBO;


};

#endif
