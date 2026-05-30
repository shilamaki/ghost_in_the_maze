// MyGLWidget.h
#include "BL2GLWidget.h"
#include "../Model/model.h"
#include <cfloat>
#include <QTimer> 
#define N 10
#define M 12

struct BBox {
    glm::vec3 pmin, pmax;
    float altura()   { return pmax.y - pmin.y; }
    glm::vec3 centreBase() {
        return glm::vec3((pmin.x+pmax.x)/2.0f, pmin.y, (pmin.z+pmax.z)/2.0f);
    }
  };

enum class GameState { IDLE, PLAYING, WIN, GAMEOVER };

class MyGLWidget : public BL2GLWidget {
  Q_OBJECT

  public:
    MyGLWidget(QWidget *parent=0) : BL2GLWidget(parent) {
      QTimer *timer = new QTimer(this);
      connect(timer, &QTimer::timeout, this, &MyGLWidget::rotateCoins);
      timer->start(16);  // 60fps
    }
    ~MyGLWidget();

  int maze[N][M] = {
      {1,1,1,1,1,1,1,1,1,1,1,1},
      {1,0,0,0,1,0,0,0,0,0,0,1},
      {1,0,1,0,1,0,1,1,1,0,1,1},
      {1,2,1,0,0,0,0,0,1,0,0,1},  // ← [3][0] = 1, personatge a [3][1]
      {1,0,1,1,1,1,0,1,1,1,0,1},
      {1,0,0,0,0,1,0,0,0,1,0,1},
      {1,1,1,0,1,1,1,1,0,1,0,1},
      {1,0,0,0,0,0,0,0,0,0,3,1},
      {1,0,1,1,1,0,1,1,1,1,0,1},
      {1,1,1,1,1,1,1,1,1,1,4,1},
  };

      void startGame();
      void setNightMode(bool on);
      void setCoinRotation(bool on);
      void setSunColor(QColor c);
      void setSunAngle(float angleDeg);   // angle d'elevació 0-90
      void setFirstPerson(bool fp);
      void setPsi(float v);
      void setTheta(float v);
      void setZoom(float fovDeg);
  
      float getPsi()   const { return psi; }
      float getTheta() const { return theta; }
      float getZoom()  const { return glm::degrees(zoomFov); }



  protected:
    // initializeGL - Aqui incluim les inicialitzacions del contexte grafic.
    void initializeGL( )  override;
    // paintGL - Mètode cridat cada cop que cal refrescar la finestra.
    // Tot el que es dibuixa es dibuixa aqui.
    void paintGL( ) override;
    void carregaShaders() override;
    void creaBuffers () override;
    void resizeGL(int w, int h) override;
    //hmm
    void modelTransform() override;

    /*glm::vec3 calculaPmin(Model& m);
    glm::vec3 calculaPmax(Model& m);

    void calculaCapsaModel(Model &m, glm::vec3 &Pmin, glm::vec3 &Pmax);*/
    void loadModel(const QString &path, Model &model,GLuint &vao, GLuint &vbo);

    //hmm*8
    void modelTransformMorty();
    void modelTransformGhost();
    void modelTransformCoin(int row, int col);
    void modelTransformTower();
    void modelTransformWall(int row, int col);
    void modelTransformFloor(int row, int col);
    BBox calculaCapsaModel(Model &m);
    void findInitialPositions();
    void generateCoins();
    void calculaCapsaEscena();
    void calculaCamera();

    void keyPressEvent(QKeyEvent *event) override;

    void mousePressEvent  (QMouseEvent *event) override;
    void mouseMoveEvent   (QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintMinimap();          // dibuixa el 2n viewport
    void calculaCameraOrtho();    // càmera ortogràfica per al minimap

    void checkGameStatus();
    void moveGhost();

     void resetScene();
     void uploadLightUniforms();


  private:
    GLuint PMLoc, VMLoc, transLoc2;
    GLuint normalLoc;

    

    // Lighting
    GLuint ambientColorLoc;
    GLuint sunPosLoc, sunColorLoc, sunOnLoc;
    GLuint nightModeLoc;
    GLuint torchPosLoc, torchDirLoc, torchOnLoc;
    GLuint ghostLightPosLoc, ghostLightDirLoc, ghostLightOnLoc;
    GLuint numCoinsLoc;
    GLuint coinLightPosLoc[10];
    GLuint coinLightDirLoc[10];


    //Models
    Model mortyModel, ghostModel, towerModel, coinModel;


    GLuint VAO_Morty, VBO_Morty;
    GLuint VAO_Ghost, VBO_Ghost;
    GLuint VAO_Coin,  VBO_Coin;
    GLuint VAO_Tower, VBO_Tower;
    GLuint VAO_Cub,  VBO_Cub;
    GLuint VAO_Wall, VBO_Wall;
    BBox bboxMorty, bboxGhost, bboxCoin, bboxTower;

    GameState gameState = GameState::IDLE;
    int playerRow, playerCol;
    int ghostRow,  ghostCol;

    int ghostDirRow = 0;
    int ghostDirCol = 1;
    // Posició de la sortida (per la torre)
    int exitRow, exitCol;
    float playerAngle = 0.0f;
    std::vector<std::pair<int,int>> coins;

    int initialPlayerRow, initialPlayerCol;
    int initialGhostRow,  initialGhostCol;

    //camera
    glm::vec3 escenaPmin, escenaPmax;
    glm::vec3 escenaCentre;
    float escenaRadi;
    glm::mat4 VM, PM;
    bool firstPerson = false;

    float   psi   = 0.0f;          // rotació horitzontal (ratolí eix X)
    float   theta = 0.5f;  
    float   zoomFov  = glm::radians(50.0f);
    bool    draggingLeft  = false;   // botó esquerre → rotar
    bool    draggingRight = false;   // botó dret     → zoom
    QPoint  lastMousePos;




    //float   fovBase  = glm::radians(50.0f);  // FOV de referència (igual al que tenies)
    // ── Il·luminació ──────────────────────────────────
    bool       nightMode    = false;
    float      sunAngle     = 30.0f;      // graus d'elevació, 0-90-0 = meridià
    glm::vec3  sunColorVal  = glm::vec3(1.0f, 1.0f, 1.0f);
    bool       coinRotating = true;
    float      coinAngle    = 0.0f;

    GLuint textActiveLoc;
    GLuint textLoc;
    GLuint textureID;





    public slots:
        void rotateCoins();

    signals:
      void coinsChanged(int current, int total);
      void gameStateChanged(GameState state);
      void psiChanged(float v);
      void thetaChanged(float v);
      void zoomChanged(float fovDeg);


};
