#include "MainWindow.h"
#include "ui/ui_MainWindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_ui(new Ui::MainWindow)
{
    m_ui->setupUi(this);
    m_gl = new NGLScene(this);
    m_ui->mgridLayout->addWidget(m_gl,0,0,3,3);

    //connect(m_ui->sizeXBox, SIGNAL(valueChanged(double)),
        //    m_gl, SLOT(getParameters(double)));

   // connect(m_ui->sizeYBox, SIGNAL(valueChanged(double)),
       //     m_gl, SLOT(getPBR(double)));


    // connect(m_ui->thicknessBox, SIGNAL(valueChanged(double)),
    //     m_gl, SLOT(getPBR(double)));

    connect(m_ui->roughnessBox, SIGNAL(valueChanged(double)),
            this, SLOT(getPBR(double)));

    connect(m_ui->metallicBox, SIGNAL(valueChanged(double)),
            this, SLOT(getPBR(double)));

    connect(m_ui->colRBox, SIGNAL(valueChanged(double)),
            this, SLOT(getPBR(double)));

    connect(m_ui->colGBox, SIGNAL(valueChanged(double)),
            this, SLOT(getPBR(double)));

    connect(m_ui->colBBox, SIGNAL(valueChanged(double)),
            this, SLOT(getPBR(double)));


     //RESET
    connect(m_ui->resetButton, SIGNAL(clicked(bool)),
             m_gl, SLOT(callReset()));

    //SIMULATE
     connect(m_ui->simulateButton, SIGNAL(clicked(bool)),
             m_gl, SLOT(simulateCheck()));

    //activate wind
    connect(m_ui->windTick, SIGNAL(toggled(bool)),
            m_gl, SLOT(windCheck(bool)));

    connect(m_ui->windStrengthSlider, SIGNAL(valueChanged(int)),
             m_gl, SLOT(windStrengthValue(int)));

}


MainWindow::~MainWindow()
{
    delete m_ui;
}

//void Ma
void MainWindow::getPBR(double)
{
    if (!m_gl) return;
    double currentRoughness = m_ui->roughnessBox->value();
    double currentMetallic = m_ui->metallicBox->value();
    double currentColorR = m_ui->colRBox->value();
    double currentColorG = m_ui->colGBox->value();
    double currentColorB = m_ui->colBBox->value();
    m_gl->updatePBR( currentRoughness, currentMetallic, currentColorR, currentColorG, currentColorB);

}
