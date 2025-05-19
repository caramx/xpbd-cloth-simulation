#ifndef NGLSCENE_H_
#define NGLSCENE_H_
#include <ngl/Vec3.h>
#include <ngl/Mat4.h>
#include "WindowParams.h"
// this must be included after NGL includes else we get a clash with gl libs
#include <QOpenGLWidget>
#include "Cloth.h"
#include <memory>
#include <chrono>
#include <QSet>
#include <ngl/Text.h>
#include <ngl/Transformation.h>
//----------------------------------------------------------------------------------------------------------------------
/// @file NGLScene.h
/// @brief this class inherits from the Qt OpenGLWindow and allows us to use NGL to draw OpenGL
/// @author Jonathan Macey
/// @version 1.0
/// @date 10/9/13
/// Revision History :
/// This is an initial version used for the new NGL6 / Qt 5 demos
/// @class NGLScene
/// @brief our main glwindow widget for NGL applications all drawing elements are
/// put in this file
//----------------------------------------------------------------------------------------------------------------------

class NGLScene : public QOpenGLWidget
{
    Q_OBJECT
public:


    //----------------------------------------------------------------------------------------------------------------------
    /// @brief ctor for our NGL drawing class
    /// @param [in] parent the parent window to the class
    //----------------------------------------------------------------------------------------------------------------------
    NGLScene(QWidget * _parent);
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief dtor must close down ngl and release OpenGL resources
    //----------------------------------------------------------------------------------------------------------------------
    ~NGLScene() override;
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief the initialize class is called once when the window is created and we have a valid GL context
    /// use this to setup any default GL stuff
    //----------------------------------------------------------------------------------------------------------------------
    void initializeGL() override;
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief this is called everytime we want to draw the scene
    //----------------------------------------------------------------------------------------------------------------------
    void loadMatricesToShader();



    void paintGL() override;
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief this is called everytime we resize the window
    //----------------------------------------------------------------------------------------------------------------------
    void resizeGL(int _w, int _h) override;
    //void updatePBR(float currentRoughness, float currentMetallic, float currentColorR, float currentColorG, float currentColorB);

public slots:
    //void getParameters(double value);
    void simulateCheck();
    void getClothThickness(double value);
    void checkIfHanging(bool);
    void windCheck(bool ticked);
    void windStrengthValue(int value);
    void callReset();
    void objSelection(int);
    void getWindDir(ngl::Vec3 value);
    void getObjStatus(bool noObj);
    void updatePBR(double currentRoughness, double currentMetallic, double currentColorR, double currentColorG, double currentColorB);

signals:
    void glInitialized();

private:

    //----------------------------------------------------------------------------------------------------------------------
    /// @brief Qt Event called when a key is pressed
    /// @param [in] _event the Qt event to query for size etc
    //----------------------------------------------------------------------------------------------------------------------
    void keyPressEvent(QKeyEvent *_event) override;
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief this method is called every time a mouse is moved
    /// @param _event the Qt Event structure
    //----------------------------------------------------------------------------------------------------------------------
    void mouseMoveEvent (QMouseEvent * _event ) override;
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief this method is called everytime the mouse button is pressed
    /// inherited from QObject and overridden here.
    /// @param _event the Qt Event structure
    //----------------------------------------------------------------------------------------------------------------------
    void mousePressEvent ( QMouseEvent *_event) override;
    //----------------------------------------------------------------------------------------------------------------------
    /// @brief this method is called everytime the mouse button is released
    /// inherited from QObject and overridden here.
    /// @param _event the Qt Event structure
    //----------------------------------------------------------------------------------------------------------------------
    void mouseReleaseEvent ( QMouseEvent *_event ) override;

    //----------------------------------------------------------------s------------------------------------------------------
    /// @brief this method is called everytime the mouse wheel is moved
    /// inherited from QObject and overridden here.
    /// @param _event the Qt Event structure
    //----------------------------------------------------------------------------------------------------------------------
    void wheelEvent( QWheelEvent *_event) override;

    void timerEvent(QTimerEvent *_event) override;
    void keyReleaseEvent(QKeyEvent *_event) override;
    void process_keys();
    /// @brief windows parameters for mouse control etc.
    WinParams m_win;
    /// position for our model
    ngl::Vec3 m_modelPos;

    //PBR
    ngl::Vec4 m_lightPos;
    ngl::Real m_lightAngle;
    ngl::Mat4 m_mouseGlobalTX;
    ngl::Transformation m_transform;


    //cloth
    std::unique_ptr<Cloth>m_cloth;
    //float m_clothThickness=0.1f;
    ngl::Vec3 m_clothAlbedo{0.7f, 0.0f, 0.7f};
    float m_clothRoughness= 0.4;
    float m_clothMetallic=0.5;
    GLuint m_ebo;
    float m_radius= 6;
    ngl::Vec3 m_objPos{0.0f, 20.0f, 0.0f};
    std::string m_obj= "SPHERE";
    bool m_noObj = false;

    bool m_simulateTrue = false;
    bool m_animate = true;
    ngl::Mat4 m_view;
    ngl::Mat4 m_project;
    std::chrono::steady_clock::time_point m_previousTime;
    QSet<Qt::Key> m_keysPressed;

    std::unique_ptr<ngl::Text> m_text;

};



#endif
