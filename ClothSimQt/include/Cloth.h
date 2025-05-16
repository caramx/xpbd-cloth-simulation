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
    Cloth();
    //~Cloth();
    //void update(float _dt);
    void render();
    void generateMesh();
    void groundCollisions(int _p);
    void objectCollisions(ngl::Vec3 & _objPos, float & _radius);
    void solveCollisions();
    void simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & _objPos, float & _radius);
    void resetCloth();
    void addRandomness();
    void setHanging(bool ticked);
    void calculateNormals();
    void setThickness(float value);
    void calWindForce();
    void setWind(bool ticked);
    void setWindStrength(int value);

    // CPU-side geometry data


private :
    std::vector<ngl::Vec3> m_currPos, m_prevPos, m_restPos, m_vel, m_normals, m_faceNormals, m_pWindForce;
    size_t m_numX=80;
    size_t m_numY=80;
    float m_yOffset = 30.0f;
    float m_spacing = 0.5f;
    std::vector<float> m_invMass;

    size_t m_numParticles;
    std::vector<GLuint> m_triIds, m_edgeIds;
    std::vector<int> m_firstAdjId;
    std::vector<int> m_adjIds;
    std::vector<float>m_restLengths;

    float m_clothThickness=0.1f;
    bool m_hanging =false;
    bool m_windTrue = false;
    int m_windStrength=1;

    Constraints m_constraints;
    Hash m_hash;

    std::unique_ptr<ngl::MultiBufferVAO> m_clothVAO;
    GLuint m_ebo;
    GLuint m_normalVBO;



};

#endif
