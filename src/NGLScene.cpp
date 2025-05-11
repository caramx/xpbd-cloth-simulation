#include <QMouseEvent>
#include <QGuiApplication>

#include "NGLScene.h"
#include <ngl/NGLInit.h>
#include <ngl/VAOPrimitives.h>
#include <ngl/ShaderLib.h>
#include <ngl/Transformation.h>
#include <ngl/Util.h>
#include <iostream>

NGLScene::NGLScene()
{
  // re-size the widget to that of the parent (in this case the GLFrame passed in on construction)
  setTitle("Cloth Sim");
}

NGLScene::~NGLScene()
{
  std::cout<<"Shutting down NGL, removing VAO's and Shaders\n";
}

void NGLScene::resizeGL(int _w , int _h)
{
  m_win.width  = static_cast<int>( _w * devicePixelRatio() );
  m_win.height = static_cast<int>( _h * devicePixelRatio() );
  m_project=ngl::perspective(45.0f, float(m_win.width)/float(m_win.height), 0.001f,200.0f);
}


void NGLScene::initializeGL()
{

  // we must call that first before any other GL commands to load and link the
  // gl commands from the lib, if that is not done program will crash
  ngl::NGLInit::initialize();
  glClearColor(0.7f, 0.7f, 0.7f, 1.0f);			   // sets Grey Background
  // enable depth testing for drawing
  glEnable(GL_DEPTH_TEST);
  // enable multisampling for smoother drawing
  glEnable(GL_MULTISAMPLE);
  ngl::VAOPrimitives::createLineGrid("floor",100,100,50);
  m_cloth =std::make_unique<Cloth>(40, 60, 1.0f, 1.0f);
  ngl::ShaderLib::loadShader("ParticleShader","shaders/ParticleVertex.glsl","shaders/ParticleFragment.glsl");
  ngl::ShaderLib::use("ParticleShader");
  m_view = ngl::lookAt({0,40,150},{0,0,0},{0,1,0}); //sets viewmatrix to look at screen
  m_previousTime=std::chrono::steady_clock::now(); //stores current time- used to cal time dlera berween frames

  m_text = std::make_unique<ngl::Text>("fonts/DejaVuSansMono.ttf",16);
  m_text->setScreenSize(width(),height());
  m_text->setColour(1,1,1); //sets text colour
  startTimer(10); //sets Qtimer that trigger timerevent() every 10 millisecs
}


void NGLScene::paintGL()
{
  // clear the screen and depth buffer
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glViewport(0,0,m_win.width,m_win.height);
  auto rotX = ngl::Mat4::rotateX(m_win.spinXFace);
  auto rotY = ngl::Mat4::rotateY(m_win.spinYFace);
  auto mouseRotation = rotX * rotY;
  mouseRotation.m_m[3][0]=m_modelPos.m_x;
  mouseRotation.m_m[3][1]=m_modelPos.m_y;
  mouseRotation.m_m[3][2]=m_modelPos.m_z;

  ngl::ShaderLib::use("ParticleShader");
  ngl::ShaderLib::setUniform("MVP",m_project*m_view*mouseRotation);   //MVP= model view matrix - M-project= projection matrix , m_view = view matrix(camera pos/target
  m_cloth->render();
   ngl::ShaderLib::use(ngl::nglColourShader);
  ngl::ShaderLib::setUniform("MVP",m_project*m_view*mouseRotation);
  ngl::ShaderLib::setUniform("Colour",1.0f,1.0f,1.0f,1.0f);
  ngl::VAOPrimitives::draw("floor");



  ngl::ShaderLib::use(ngl::nglTextShader);
  m_text->renderText(10,700,"Cloth Simulation");


}

//----------------------------------------------------------------------------------------------------------------------

void NGLScene::keyReleaseEvent(QKeyEvent *_event)
{
  m_keysPressed -=(Qt::Key)_event->key();
}

void NGLScene::keyPressEvent(QKeyEvent *_event)
{
  m_keysPressed +=(Qt::Key)_event->key();
  // this method is called every time the main window recives a key event.
  // we then switch on the key value and set the camera in the GLWindow
  switch (_event->key())
  {
  // escape key to quite
  case Qt::Key_Escape : QGuiApplication::exit(EXIT_SUCCESS); break;
  case Qt::Key_Space :
      m_win.spinXFace=0;
      m_win.spinYFace=0;
      m_modelPos.set(ngl::Vec3::zero());
  break;
    case Qt::Key_A : m_animate^=true; break;
  default : break;
  }
  // finally update the GLWindow and re-draw

    update();
}

void NGLScene::process_keys()
{
  std::cout<<"Set Size " << m_keysPressed.size()<<"\n";
  float dx=0.0f;
  float dy=0.0f;
  float dz=0.0f;
  const float inc=0.2f;
  for(auto key : m_keysPressed)
  {
    switch(key)
    {
      case Qt::Key_Left : dx -= inc; break;
      case Qt::Key_Right : dx +=inc; break;
      case Qt::Key_Up : dz += inc; break;
      case Qt::Key_Down : dz -=inc; break;

    }
  }
}

void NGLScene::timerEvent(QTimerEvent *_event)
{
  auto now = std::chrono::steady_clock::now();
  //compute time diff between now and prev time
  auto delta = std::chrono::duration<float,std::chrono::seconds::period>(now-m_previousTime);
  m_previousTime=now;
  std::cout<<"time delta" << delta.count()<<'\n';
  if(m_animate)
  {
    process_keys();
  }
  size_t numSubSteps = 10; // Set number of substeps for simulation
  m_cloth->simulate(delta.count(), numSubSteps);

  //m_cloth->update(delta.count());
  update();
}