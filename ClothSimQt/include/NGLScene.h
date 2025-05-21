#ifndef NGLSCENE_H_
#define NGLSCENE_H_

#include <ngl/Vec3.h>
#include <ngl/Mat4.h>
#include "WindowParams.h"
#include <QOpenGLWidget>
#include "Cloth.h"
#include <memory>
#include <chrono>
#include <QSet>
#include <ngl/Text.h>
#include <ngl/Transformation.h>

/// @file NGLScene.h
/// @brief Main OpenGL widget for cloth simulation using NGL and Qt.

/// @class NGLScene
/// @brief Handles all OpenGL rendering and user interaction for the cloth simulation.
class NGLScene : public QOpenGLWidget
{
    Q_OBJECT

public:
    /// @brief Constructor for the OpenGL scene.
    /// @param _parent Optional parent widget.
    NGLScene(QWidget *_parent);

    /// @brief Destructor to clean up OpenGL resources.
    ~NGLScene() override;

    /// @brief Initialize OpenGL context and scene.
    void initializeGL() override;

    /// @brief Render the scene.
    void paintGL() override;

    /// @brief Resize viewport when window changes.
    /// @param _w Width
    /// @param _h Height
    void resizeGL(int _w, int _h) override;

    /// @brief Load transformation matrices to shader.
    void loadMatricesToShader();

public slots:
    /// @brief Toggle cloth simulation.
    void simulateCheck();

    /// @brief Update cloth particle thickness.
    /// @param value New thickness value.
    void getClothThickness(double value);

    /// @brief Set whether cloth is hanging.
    void checkIfHanging(bool);

    /// @brief Toggle wind simulation.
    void windCheck(bool ticked);

    /// @brief Update wind strength.
    void windStrengthValue(int value);

    /// @brief Reset cloth to initial state.
    void callReset();

    /// @brief Change object used for collision.
    void objSelection(int);

    /// @brief Update wind direction.
    void getWindDir(ngl::Vec3 value);

    /// @brief Set object collision state.
    void getObjStatus(bool noObj);

    /// @brief Update physically based rendering (PBR) parameters.
    void updatePBR(double _currentRoughness, double _currentMetallic, double _currentColorR, double _currentColorG, double _currentColorB);

signals:
    /// @brief Emitted once OpenGL is fully initialized.
    void glInitialized();

private:
    /// @brief Handle mouse and keybaord events
    void keyPressEvent(QKeyEvent *_event) override;
    void keyReleaseEvent(QKeyEvent *_event) override;
    void mouseMoveEvent(QMouseEvent *_event) override;
    void mousePressEvent(QMouseEvent *_event) override;
    void mouseReleaseEvent(QMouseEvent *_event) override;
    void wheelEvent(QWheelEvent *_event) override;
    void timerEvent(QTimerEvent *_event) override;
    void process_keys();
    WinParams m_win;
    ngl::Mat4 m_mouseGlobalTX;

    /// @brief Camera, Lighting and Matrix class members
    ngl::Vec3 m_modelPos;
    ngl::Vec4 m_lightPos;
    ngl::Real m_lightAngle;
    ngl::Mat4 m_view;
    ngl::Mat4 m_project;
    QSet<Qt::Key> m_keysPressed;

    /// @brief General transformation object.
    ngl::Transformation m_transform;

    /// @brief Pointer to cloth simulation object.
    std::unique_ptr<Cloth> m_cloth;

    /// @brief PBR values
    ngl::Vec3 m_clothAlbedo{0.7f, 0.0f, 0.7f};
    float m_clothRoughness = 0.4f;
    float m_clothMetallic = 0.5f;

    /// @brief Element buffer object ID.
    GLuint m_ebo;

    /// @brief Radius of collision object.
    float m_radius = 6.0f;

    /// @brief Position of the collision object.
    ngl::Vec3 m_objPos{0.0f, 20.0f, 0.0f};

    /// @brief Type of collision object (e.g., "SPHERE").
    std::string m_obj = "SPHERE";

    /// @brief Flag for no collision object.
    bool m_noObj = false;

    /// @brief Whether simulation is active.
    bool m_simulateTrue = false;

    /// @brief Time point for previous frame.
    std::chrono::steady_clock::time_point m_previousTime;
};

#endif // NGLSCENE_H_
