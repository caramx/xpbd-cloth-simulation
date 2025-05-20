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

    enum ObjectType {
        SPHERE,
        TORUS,
        TRIANGLE
    };

    //~Cloth();
    //void update(float _dt);
    void render();
    void generateMesh();
    void groundCollisions(int _p);
    void objectCollisions(ngl::Vec3 & _objPos, float & _radius, std::string _obj, float maxDist);
    void solveCollisions();
    void simulate(float _dt, size_t _numSubsteps, ngl::Vec3 & _objPos, float & _radius,  bool m_noObj, std::string _obj);
    void resetCloth();
    void addRandomness();
    void setHanging(bool ticked);
    void calculateNormals();
    void setThickness(float value);
    void calWindForce();
    ngl::Vec3 closestPointOnTriangle(const ngl::Vec3& P, const ngl::Vec3& A, const ngl::Vec3& B, const ngl::Vec3& C);
    void setWind(bool ticked);
    void setWindDir(ngl::Vec3 value);
    void setWindStrength(int value);
    void getTriangles(std::vector<std::array<ngl::Vec3, 3>>& torusTriangles);

    // CPU-side geometry data


private :
    std::vector<ngl::Vec3> m_currPos, m_prevPos, m_restPos, m_vel, m_normals, m_faceNormals, m_pWindForce;
    size_t m_numX=80;
    size_t m_numY=80;
    float m_yOffset = 30.0f;
    float m_spacing = 0.6f;
    std::vector<float> m_invMass;

    size_t m_numParticles;
    std::vector<GLuint> m_triIds, m_edgeIds;
   // std::vector<int> m_firstAdjId;
  //  std::vector<int> m_adjIds;
    std::vector<int> m_pFirstAdjId;
    std::vector<int> m_pAdjIds;
  //  std::vector<int> m_triFirstAdjId;
   // std::vector<int> m_triAdjIds;
    std::vector<float>m_restLengths;
    std::vector<std::array<ngl::Vec3, 3>>m_torusTriangles;
    float m_clothThickness=0.25f; //particle radius
    bool m_hanging =false;
    bool m_windTrue = false;
    int m_windStrength=1;
    ngl::Vec3 m_windDir;

    Constraints m_constraints;
    Hash m_hash;
  //  Hash m_triangleHash;

    std::unique_ptr<ngl::MultiBufferVAO> m_clothVAO;
    GLuint m_ebo;
    GLuint m_normalVBO;




};

#endif
