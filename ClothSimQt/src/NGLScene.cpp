#include <QMouseEvent>
#include <QGuiApplication>

#include "NGLScene.h"
#include <ngl/NGLInit.h>
#include <ngl/VAOPrimitives.h>
#include <ngl/ShaderLib.h>
#include <ngl/Transformation.h>
#include <ngl/Util.h>
#include <Torus.h>
#include <iostream>

NGLScene::NGLScene(QWidget * _parent) : QOpenGLWidget(_parent)
{
  // re-size the widget to that of the parent (in this case the GLFrame passed in on construction)
    m_simulateTrue=false;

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

constexpr auto shaderProgram = "PBR";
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

  /////PBR
  m_lightAngle = 0.0;
  m_lightPos.set(sinf(m_lightAngle), 2, cosf(m_lightAngle));
  constexpr auto vertexShader = "PBRVertex";
  constexpr auto fragShader = "PBRFragment";
  ngl::ShaderLib::createShaderProgram(shaderProgram);
  ngl::ShaderLib::attachShader(vertexShader, ngl::ShaderType::VERTEX);
  ngl::ShaderLib::attachShader(fragShader, ngl::ShaderType::FRAGMENT);
  // attach the source
  ngl::ShaderLib::loadShaderSource(vertexShader, "shaders/PBRVertex.glsl");
  ngl::ShaderLib::loadShaderSource(fragShader, "shaders/PBRFragment.glsl");
  // compile the shaders
  ngl::ShaderLib::compileShader(vertexShader);
  ngl::ShaderLib::compileShader(fragShader);
  // add them to the program
  ngl::ShaderLib::attachShaderToProgram(shaderProgram, vertexShader);
  ngl::ShaderLib::attachShaderToProgram(shaderProgram, fragShader);
  // now we have associated that data we can link the shader
  ngl::ShaderLib::linkProgramObject(shaderProgram);
  // and make it active ready to load values
  ngl::ShaderLib::use(shaderProgram);
 // from, to , up
  m_view = ngl::lookAt({0,40,100},{0,10,0},{0,1,0});
  ngl::ShaderLib::setUniform("camPos",0.0f, 40.0f, 150.0f);
  m_lightPos.set(0.0, 2.0f, 2.0f, 1.0f);

  ngl::ShaderLib::setUniform("lightPosition", m_lightPos.toVec3());
  ngl::ShaderLib::setUniform("lightColor", 600.0f, 600.0f, 600.0f);
  ngl::ShaderLib::setUniform("exposure", 4.6f);


  //create torus
  ngl::Torus torus;
  auto torusTriangles = torus.createTorus("TORUS", 4, 10, 60, 60, false);



  ngl::VAOPrimitives::createLineGrid("floor",100,100,50);


  //CREATE CLOTH
  m_cloth =std::make_unique<Cloth>();

  //CREATe SPhere
  ngl::VAOPrimitives::createSphere("SPHERE", m_radius , 30);



  m_cloth->getTriangles(torusTriangles);



  //from , to, up -sets viewmatrix to look at screen
  m_previousTime=std::chrono::steady_clock::now(); //stores current time- used to cal time dlera berween frames

  // m_text = std::make_unique<ngl::Text>("fonts/DejaVuSansMono.ttf",16);
  // m_text->setScreenSize(width(),height());
  // m_text->setColour(1,1,1); //sets text colour
  startTimer(10); //sets Qtimer that trigger timerevent() every 10 millisecs
}

void NGLScene::loadMatricesToShader()
{
  struct transform
  {
    ngl::Mat4 MVP;
    ngl::Mat4 normalMatrix;
    ngl::Mat4 M;
  };

  transform t;
  t.M = m_view * m_mouseGlobalTX * m_transform.getMatrix();

  t.MVP = m_project * t.M;
  t.normalMatrix = t.M;
  t.normalMatrix.inverse().transpose();
  ngl::ShaderLib::setUniformBuffer("TransformUBO", sizeof(transform), &t.MVP.m_00);

  ngl::ShaderLib::setUniform("lightPosition", (m_mouseGlobalTX * m_lightPos).toVec3());
}

void NGLScene::paintGL()
{
  m_transform.reset();
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glViewport(0, 0, m_win.width, m_win.height);
  auto rotX = ngl::Mat4::rotateX(m_win.spinXFace);
  auto rotY = ngl::Mat4::rotateY(m_win.spinYFace);

  m_mouseGlobalTX = rotY * rotX;
  m_mouseGlobalTX.m_m[3][0] = m_modelPos.m_x;
  m_mouseGlobalTX.m_m[3][1] = m_modelPos.m_y;
  m_mouseGlobalTX.m_m[3][2] = m_modelPos.m_z;

  ngl::ShaderLib::use(shaderProgram);

  // Draw cloth

   // Cloth is at origin relative to m_mouseGlobalTX
  ngl::ShaderLib::setUniform("albedo", m_clothAlbedo);
  ngl::ShaderLib::setUniform("metallic", m_clothMetallic);
  ngl::ShaderLib::setUniform("roughness", m_clothRoughness);
  ngl::ShaderLib::setUniform("ao", 0.2f);
  loadMatricesToShader();
  m_cloth->render();

  // Draw floor

  ngl::Transformation floorTransform;
  m_transform = floorTransform;
  ngl::ShaderLib::setUniform("albedo", 0.5f, 0.5f, 1.0f);
  loadMatricesToShader();
  ngl::VAOPrimitives::draw("floor");

  if(m_noObj==false)
  {
    ngl::ShaderLib::setUniform("albedo", 0.0f, 0.5f, 1.0f);
    ngl::ShaderLib::setUniform("metallic", 0.9f);
    ngl::ShaderLib::setUniform("roughness", 0.2f);
         // ngl::ShaderLib::setUniform("ao", 0.2f);
    ngl::Transformation objTransform;


    m_objPos[1]=20;
    if( m_obj=="TORUS")
    {
        objTransform.setRotation(90.0, 0.0f,0.0f);
        objTransform.setPosition(0.0f, 10.0f,0.0f);

    }
    else
    {
    objTransform.setPosition(m_objPos[0],m_objPos[1],m_objPos[2]);
    }
    m_transform = objTransform;

    loadMatricesToShader();
    ngl::VAOPrimitives::draw(m_obj);
  }



  // Draw text
  ngl::ShaderLib::use(ngl::nglTextShader);
  //m_text->renderText(10, 700, "Cloth Simulation");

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
  //std::cout<<"Set Size " << m_keysPressed.size()<<"\n";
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

//void NGLScene::getParameters(double value)

void NGLScene::simulateCheck()
{
    m_simulateTrue= true;
}

void NGLScene::callReset()
{
    m_cloth->resetCloth();
    m_simulateTrue= false;
    update();
}

void NGLScene::windCheck(bool ticked)
{

    m_cloth-> setWind(ticked);

}

void NGLScene::windStrengthValue(int value)
{
    m_cloth-> setWindStrength(value);
}

void NGLScene::updatePBR(double currentRoughness, double currentMetallic, double currentColorR, double currentColorG, double currentColorB)
{
    m_clothRoughness = static_cast<float>(currentRoughness);
    m_clothMetallic = static_cast<float>(currentMetallic);
    float R=static_cast<float>(currentColorR);
    float G=static_cast<float>(currentColorG);
    float B=static_cast<float>(currentColorB);
    m_clothAlbedo.set(R, G, B);
    update(); // trigger redraw
}


void NGLScene::objSelection(int value)
{
    if(value==2)
    {
        m_obj = "SPHERE";
    }

    if(value==1)
    {
         m_obj = "TORUS";
    }

    if(value==0)
    {
        m_obj = "TRIANGLE";
    }

}

void NGLScene::checkIfHanging(bool ticked)
{

    m_cloth->setHanging(ticked);

}
void NGLScene::getClothThickness(double value)
{
    m_cloth-> setThickness(value);
    update();
}

void NGLScene::getWindDir(ngl::Vec3 value)
{
    m_cloth -> setWindDir(value);
}

void NGLScene::getObjStatus(bool noObj)
{
    m_noObj= false;
    if (noObj)
    {
        m_noObj= true;
    }
}


void NGLScene::timerEvent(QTimerEvent *_event)
{
  auto now = std::chrono::steady_clock::now();
  //compute time diff between now and prev time
  auto delta = std::chrono::duration<float,std::chrono::seconds::period>(now-m_previousTime);
  m_previousTime=now;
  //std::cout<<"time delta" << delta.count()<<'\n';
  if(m_animate)
  {
    process_keys();
  }
  size_t numSubSteps = 15; // Set number of substeps for simulation

  if(m_simulateTrue)
  {
    m_cloth->simulate(delta.count(), numSubSteps, m_objPos, m_radius, m_noObj, m_obj);
  }
//make obj a struct??
  update();
}
