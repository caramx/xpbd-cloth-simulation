#ifndef CLOTH_H_
#define CLOTH_H_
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
    void generateMesh();
    void groundCollisions(float cloth_thickness, int p);
    void objectCollisions(ngl::Vec3 & objPos, float &radius);
    void solveCollisions ();
    void simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & objPos, float &radius, bool  m_windTrue, int m_windStrength);
    void resetCloth();
    void calculateNormals();
    void calWindForce(float m_windStrength);

    //void move(float _dx, float _dy, float _dz);

    // CPU-side geometry data


private :
    std::vector<ngl::Vec3> m_currPos, m_prevPos, m_restPos, m_vel, m_normals, m_faceNormals, m_pWindForce;
    std::vector<float> m_invMass;
    size_t num_Particles;
    std::vector<GLuint> triIds, edgeIds;
    std::vector<int> firstAdjId;
    std::vector<int> adjIds;
    std::vector<float>restLengths;
    bool fixedCorners = false;
    float cloth_thickness = 0.1f;


    Constraints m_constraints;
    Hash m_hash;

    std::unique_ptr<ngl::MultiBufferVAO> clothVAO;
    GLuint ebo;
    GLuint m_normalVBO;



};

#endif
