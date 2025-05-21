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

/// @file NGLScene.cpp
/// @brief Main OpenGL rendering class for cloth simulation and PBR lighting.

/// @brief Constructor for the NGLScene class.
/// @param[in] _parent The parent widget passed to the QOpenGLWidget.
NGLScene::NGLScene(QWidget * _parent) : QOpenGLWidget(_parent)
{
    m_simulateTrue = false;
}

/// @brief Destructor for the NGLScene class.
NGLScene::~NGLScene()
{
    std::cout << "Shutting down NGL, removing VAO's and Shaders\n";
}

/// @brief Resizes the OpenGL viewport and updates the projection matrix.
/// @param[in] _w New width of the widget.
/// @param[in] _h New height of the widget.
void NGLScene::resizeGL(int _w , int _h)
{
    m_win.width  = static_cast<int>( _w * devicePixelRatio() );
    m_win.height = static_cast<int>( _h * devicePixelRatio() );
    m_project = ngl::perspective(45.0f, float(m_win.width) / float(m_win.height), 0.001f, 200.0f);
}

constexpr auto shaderProgram = "PBR";
/// @brief Initializes OpenGL context, shaders, scene geometry and simulation parameters.
void NGLScene::initializeGL()
{
    ngl::NGLInit::initialize();
    glClearColor(0.7f, 0.7f, 0.7f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // PBR shader setup
    m_lightAngle = 0.0;
    m_lightPos.set(sinf(m_lightAngle), 2, cosf(m_lightAngle));
    constexpr auto vertexShader = "PBRVertex";
    constexpr auto fragShader = "PBRFragment";
    ngl::ShaderLib::createShaderProgram(shaderProgram);
    ngl::ShaderLib::attachShader(vertexShader, ngl::ShaderType::VERTEX);
    ngl::ShaderLib::attachShader(fragShader, ngl::ShaderType::FRAGMENT);
    ngl::ShaderLib::loadShaderSource(vertexShader, "shaders/PBRVertex.glsl");
    ngl::ShaderLib::loadShaderSource(fragShader, "shaders/PBRFragment.glsl");
    ngl::ShaderLib::compileShader(vertexShader);
    ngl::ShaderLib::compileShader(fragShader);
    ngl::ShaderLib::attachShaderToProgram(shaderProgram, vertexShader);
    ngl::ShaderLib::attachShaderToProgram(shaderProgram, fragShader);
    ngl::ShaderLib::linkProgramObject(shaderProgram);
    ngl::ShaderLib::use(shaderProgram);

    m_view = ngl::lookAt({0, 40, 120}, {0, 10, 0}, {0, 1, 0});
    ngl::ShaderLib::setUniform("camPos", 0.0f, 40.0f, 150.0f);
    m_lightPos.set(0.0, 2.0f, 2.0f, 1.0f);
    ngl::ShaderLib::setUniform("lightPosition", m_lightPos.toVec3());
    ngl::ShaderLib::setUniform("lightColor", 600.0f, 600.0f, 600.0f);
    ngl::ShaderLib::setUniform("exposure", 4.6f);

    // Scene geometry
    ngl::Torus torus;
    auto torusTriangles = torus.createTorus("TORUS", 4, 10, 60, 60, false);
    ngl::VAOPrimitives::createLineGrid("floor", 100, 100, 50);
    m_cloth = std::make_unique<Cloth>();
    ngl::VAOPrimitives::createSphere("SPHERE", m_radius , 30);
    m_cloth->getTriangles(torusTriangles);

    m_previousTime = std::chrono::steady_clock::now();
    startTimer(10);
}

/// @brief Sends transformation matrices to the currently bound shader.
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

/// @brief Main rendering function called each frame by Qt.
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

    // Draw optional object
    if (!m_noObj)
    {
        ngl::ShaderLib::setUniform("albedo", 0.0f, 0.5f, 1.0f);
        ngl::ShaderLib::setUniform("metallic", 0.9f);
        ngl::ShaderLib::setUniform("roughness", 0.2f);
        ngl::Transformation objTransform;
        m_objPos[1] = 20;

        if (m_obj == "TORUS")
        {
            objTransform.setRotation(90.0, 0.0f, 0.0f);
            objTransform.setPosition(0.0f, 10.0f, 0.0f);
        }
        else
        {
            objTransform.setPosition(m_objPos[0], m_objPos[1], m_objPos[2]);
        }

        m_transform = objTransform;
        loadMatricesToShader();
        ngl::VAOPrimitives::draw(m_obj);
    }

    ngl::ShaderLib::use(ngl::nglTextShader);
}

/// @brief Handles key release events.
/// @param[in] _event Pointer to the key event.
void NGLScene::keyReleaseEvent(QKeyEvent *_event)
{
    m_keysPressed -= static_cast<Qt::Key>(_event->key());
}

/// @brief Handles key press events.
/// @param[in] _event Pointer to the key event.
void NGLScene::keyPressEvent(QKeyEvent *_event)
{
    m_keysPressed += static_cast<Qt::Key>(_event->key());

    switch (_event->key())
    {
    case Qt::Key_Escape : QGuiApplication::exit(EXIT_SUCCESS); break;
    case Qt::Key_Space :
        m_win.spinXFace = 0;
        m_win.spinYFace = 0;
        m_modelPos.set(ngl::Vec3::zero());
        break;
   // case Qt::Key_A : m_animate ^= true; break;
    default : break;
    }

    update();
}

/// @brief Processes key inputs for object movement.
void NGLScene::process_keys()
{
    float dx = 0.0f;
    float dy = 0.0f;
    float dz = 0.0f;
    const float inc = 0.2f;

    for (auto key : m_keysPressed)
    {
        switch (key)
        {
        case Qt::Key_Left : dx -= inc; break;
        case Qt::Key_Right : dx += inc; break;
        case Qt::Key_Up : dz += inc; break;
        case Qt::Key_Down : dz -= inc; break;
        }
    }
}

/// @brief Enables simulation on next update.
void NGLScene::simulateCheck()
{
    m_simulateTrue = true;
}

/// @brief Resets the cloth simulation.
void NGLScene::callReset()
{
    m_cloth->resetCloth();
    m_simulateTrue = false;
    update();
}

/// @brief Enables or disables wind based on UI checkbox.
/// @param[in] ticked True if wind should be enabled.
void NGLScene::windCheck(bool ticked)
{
    m_cloth->setWind(ticked);
}

/// @brief Sets the strength of the wind.
/// @param[in] value The wind strength value from the UI slider.
void NGLScene::windStrengthValue(int value)
{
    m_cloth->setWindStrength(value);
}

/// @brief Updates PBR material properties.
/// @param[in] currentRoughness Roughness value.
/// @param[in] currentMetallic Metallic value.
/// @param[in] currentColorR Red albedo component.
/// @param[in] currentColorG Green albedo component.
/// @param[in] currentColorB Blue albedo component.
void NGLScene::updatePBR(double _currentRoughness, double _currentMetallic,
                         double _currentColorR, double _currentColorG, double _currentColorB)
{
    m_clothRoughness = static_cast<float>(_currentRoughness);
    m_clothMetallic = static_cast<float>(_currentMetallic);
    m_clothAlbedo.set(static_cast<float>(_currentColorR),
                      static_cast<float>(_currentColorG),
                      static_cast<float>(_currentColorB));
    update();
}

/// @brief Sets which object to drop in simulation.
/// @param[in] value 0 for TORUS, 1 for SPHERE.
void NGLScene::objSelection(int value)
{
    m_obj = (value == 1) ? "SPHERE" : "TORUS";
}

/// @brief Toggles hanging mode for cloth.
/// @param[in] ticked True if cloth should hang from top.
void NGLScene::checkIfHanging(bool ticked)
{
    m_cloth->setHanging(ticked);
}

/// @brief Sets the cloth thickness.
/// @param[in] value The new thickness.
void NGLScene::getClothThickness(double value)
{
    m_cloth->setThickness(value);
    update();
}

/// @brief Sets the wind direction.
/// @param[in] value Wind direction vector.
void NGLScene::getWindDir(ngl::Vec3 value)
{
    m_cloth->setWindDir(value);
}

/// @brief Enables or disables object collision.
/// @param[in] noObj True to disable object.
void NGLScene::getObjStatus(bool noObj)
{
    m_noObj = noObj;
}

/// @brief Called by Qt timer every 10ms to advance simulation and redraw.
/// @param[in] _event The timer event object.
void NGLScene::timerEvent(QTimerEvent *_event)
{
    auto now = std::chrono::steady_clock::now();
    auto delta = std::chrono::duration<float, std::chrono::seconds::period>(now - m_previousTime);
    m_previousTime = now;

    size_t numSubSteps = 15;

    if (m_simulateTrue)
    {
        m_cloth->simulate(delta.count(), numSubSteps, m_objPos, m_radius, m_noObj, m_obj);
    }

    update();
}
