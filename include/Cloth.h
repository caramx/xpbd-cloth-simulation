#ifndef EMITTER_H_
#define EMITTER_H_
#include <vector>
#include <string_view>
#include <ngl/Vec3.h>
#include <ngl/Vec4.h>
#include <ngl/VAOFactory.h>
#include <ngl/VAOPrimitives.h>
#include <ngl/MultiBufferVAO.h>
#include <memory>
#include <QObject>
class Cloth : public QObject
{
  Q_OBJECT
    //Q_PROPERTY(int m_numPerFrame WRITE setNumPerFrame);
public :

    // Change the constructor signature:
    Cloth(size_t _numX, size_t _numY, float zOffset, float spacing);
    void update(float _dt);
    void render() const;
    void groundCollisions(float cloth_thickness, int p);
    void solveCollisions ();
    void simulate(float _dt, size_t _numSubsteps);
    void resetCloth();

    //void move(float _dx, float _dy, float _dz);

    // CPU-side geometry data


private :
    std::vector<ngl::Vec3> m_currPos;
    std::vector<ngl::Vec3> m_prevPos;
    std::vector<ngl::Vec3> m_restPos;
    std::vector<ngl::Vec3> m_vel;
    std::vector<ngl::Vec3> m_tempVec;
    std::vector<float> m_invMass;
    size_t num_Particles;
    std::vector<GLuint> triIds;

    //void resetParticle(size_t _i);
    std::unique_ptr<ngl::MultiBufferVAO> clothVAO;
    GLuint ebo;


};

#endif
