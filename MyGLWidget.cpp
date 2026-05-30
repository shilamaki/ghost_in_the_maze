// MyGLWidget.cpp
#include "MyGLWidget.h"
#include <iostream>
#include <stdio.h>
#include <utility>
#include <algorithm>
#include <random>

//depuración y control de error
#define CHECK() printOglError(__FILE__, __LINE__, __FUNCTION__)
#define DEBUG(text) std::cout << __FILE__ << " " << __LINE__ << " " << __FUNCTION__ << ":"<<text<<std::endl;


MyGLWidget::~MyGLWidget() {
}

//****************** */
void MyGLWidget::initializeGL() {
    // Inicializa el widget base, carga shaders y activa el test de profundidad
    BL2GLWidget::initializeGL();
    carregaShaders();
    glEnable(GL_DEPTH_TEST);

    //carga de modelos 3D
    loadModel("../Models3D/Morty.obj",    mortyModel, VAO_Morty, VBO_Morty);
    bboxMorty = calculaCapsaModel(mortyModel);

    loadModel("../Models3D/Fantasma.obj", ghostModel, VAO_Ghost, VBO_Ghost);
    bboxGhost = calculaCapsaModel(ghostModel);

    loadModel("../Models3D/Coin.obj",     coinModel,  VAO_Coin,  VBO_Coin);
    bboxCoin  = calculaCapsaModel(coinModel);

    loadModel("../Models3D/tower.obj",    towerModel, VAO_Tower, VBO_Tower);
    bboxTower = calculaCapsaModel(towerModel);

    // Creación de primitivas, cálculo del tamaño de la escena e inicio del juego
    creaBuffers();
    calculaCapsaEscena();
    findInitialPositions();
    generateCoins();
    startGame();
}
///********************** */
// Control de la rotación de las monedas
void MyGLWidget::rotateCoins() {
    if (!coinRotating) return;
    // Incrementa el ángulo y lo mantiene en el rango de 0 a 2*PI radianes
    coinAngle += 0.05f;
    if (coinAngle > 2*M_PI) coinAngle -= 2*M_PI;
    update();
}

//****************************** */
// Obtención de los Uniform Locations para comunicar la CPU con los Shaders
void MyGLWidget::carregaShaders() {
    BL2GLWidget::carregaShaders();
 
    auto pid = program->programId();
    //ubucacion de matrices
    PMLoc    = glGetUniformLocation(pid, "PM");
    VMLoc    = glGetUniformLocation(pid, "VM");
    textActiveLoc = glGetUniformLocation(pid, "textActive");
    textLoc       = glGetUniformLocation(pid, "text");
 
    //ubicacion de propiedades de iluminacion global: sol, nightmode
    ambientColorLoc    = glGetUniformLocation(pid, "ambientColor");
    sunPosLoc          = glGetUniformLocation(pid, "sunPos");
    sunColorLoc        = glGetUniformLocation(pid, "sunColor");
    sunOnLoc           = glGetUniformLocation(pid, "sunOn");
    nightModeLoc       = glGetUniformLocation(pid, "nightMode");
    torchPosLoc        = glGetUniformLocation(pid, "torchPos");
    torchDirLoc        = glGetUniformLocation(pid, "torchDir");
    torchOnLoc         = glGetUniformLocation(pid, "torchOn");
    ghostLightPosLoc   = glGetUniformLocation(pid, "ghostLightPos");
    ghostLightDirLoc   = glGetUniformLocation(pid, "ghostLightDir");
    ghostLightOnLoc    = glGetUniformLocation(pid, "ghostLightOn");
    numCoinsLoc        = glGetUniformLocation(pid, "numCoins");
 
    //Mapeo dinámico mediante strings de los arrays de luces para las monedas
    for (int i = 0; i < 10; i++) {
        char buf[64];
        snprintf(buf, sizeof(buf), "coinLightPos[%d]", i);
        coinLightPosLoc[i] = glGetUniformLocation(pid, buf);
        snprintf(buf, sizeof(buf), "coinLightDir[%d]", i);
        coinLightDirLoc[i] = glGetUniformLocation(pid, buf);
    }
}


//********* */
//Generación manual de (VBOs y VAOs) para el suelo y paredes
void MyGLWidget::creaBuffers() {
    glm::vec3 pos[36] = {
        {0,0,1},{1,0,1},{1,1,1}, {0,0,1},{1,1,1},{0,1,1},
        {1,0,0},{0,0,0},{0,1,0}, {1,0,0},{0,1,0},{1,1,0},
        {0,0,0},{0,0,1},{0,1,1}, {0,0,0},{0,1,1},{0,1,0},
        {1,0,1},{1,0,0},{1,1,0}, {1,0,1},{1,1,0},{1,1,1},
        {0,1,1},{1,1,1},{1,1,0}, {0,1,1},{1,1,0},{0,1,0},
        {0,0,0},{1,0,0},{1,0,1}, {0,0,0},{1,0,1},{0,0,1},
    };
    
    //normales para cada una de las 6 caras del cubo
    glm::vec3 normals[6] = {
        {0,0,1},{0,0,-1},{-1,0,0},{1,0,0},{0,1,0},{0,-1,0}
    };
 
    // Stride: posicio(3) + normal(3) + color(3) = 9 floats
    //shila: change this
    auto makeBuffer = [&](GLuint &vao, GLuint &vbo,float r, float g, float b) {
        float data[36*9];
        for (int i = 0; i < 36; i++) {
            int face = i / 6;
            data[i*9+0] = pos[i].x;      data[i*9+1] = pos[i].y;      data[i*9+2] = pos[i].z;
            data[i*9+3] = normals[face].x; data[i*9+4] = normals[face].y; data[i*9+5] = normals[face].z;
            data[i*9+6] = r;              data[i*9+7] = g;              data[i*9+8] = b;
        }
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(data), data, GL_STATIC_DRAW);
 
        GLuint vLoc = glGetAttribLocation(program->programId(), "vertex");
        GLuint nLoc = glGetAttribLocation(program->programId(), "normal");
        GLuint cLoc = glGetAttribLocation(program->programId(), "color");
 
        glVertexAttribPointer(vLoc, 3, GL_FLOAT, GL_FALSE, 9*sizeof(float), (void*)0);
        glEnableVertexAttribArray(vLoc);
        glVertexAttribPointer(nLoc, 3, GL_FLOAT, GL_FALSE, 9*sizeof(float), (void*)(3*sizeof(float)));
        glEnableVertexAttribArray(nLoc);
        glVertexAttribPointer(cLoc, 3, GL_FLOAT, GL_FALSE, 9*sizeof(float), (void*)(6*sizeof(float)));
        glEnableVertexAttribArray(cLoc);

        /*GLuint uvLoc = glGetAttribLocation(program->programId(), "UV");
        glDisableVertexAttribArray(uvLoc); 
        program->setAttributeValue(uvLoc, QVector2D(0.0f, 0.0f));*/

        glBindVertexArray(0);
    };
 
    makeBuffer(VAO_Cub,  VBO_Cub,  0.55f, 0.27f, 0.07f);  // terra – marró
    makeBuffer(VAO_Wall, VBO_Wall, 0.50f, 0.50f, 0.50f);   // paret – gris
}

// **************************************************
//Definicion de las dimensiones max y min que delimitan la escena 3D
void MyGLWidget::calculaCapsaEscena() {
    // Amplía los límites geométricos para dar cabida a los elementos exteriores 
    // (torre, muros periféricos)
    escenaPmin = glm::vec3(-2.0f, -0.1f, -2.0f); 
    escenaPmax = glm::vec3(N + 2.0f, 6.0f, M + 2.0f); 

    //calcula el centro geometrico de la escena y el radio de la esfera contenedora
    escenaCentre = (escenaPmin + escenaPmax) / 2.0f;
    glm::vec3 diag = escenaPmax - escenaPmin;
    escenaRadi = glm::length(diag) / 2.0f;
}




// Configuracion y calculo de las matrices View (VM) y Projection (PM) de la camara activa
void MyGLWidget::calculaCamera()
{
    float fov = zoomFov;
    //float d   = escenaRadi / tan(fov / 2.0f);

    float d = (escenaRadi / tan(fov / 2.0f)) * 1.5f;

    if (firstPerson) {
        //Situa el punto de vista a la altura de los ojos del personaje (Y = 1.6)
        glm::vec3 eye(playerRow + 0.5f, 1.6f, playerCol + 0.5f);

        //Calcula el vector de direcc frontal segun la rotacion actual en el eje Y
        glm::vec3 front(
            -sin(playerAngle),   // eix X (files)
             0.0f,
            -cos(playerAngle)    // eix Z (columnes)
        );

        //Aplica las matrices usando lookAt y una proyección de perspectiva amplia (90 grados)
        VM = glm::lookAt(eye, eye + front, glm::vec3(0, 1, 0));
        float aspect = (float)ample / (float)alt;
        PM = glm::perspective(glm::radians(90.0f), aspect, 0.05f, d * 3.0f);

    } else {
        //Lógica para la cámara en Tercera Persona (Vista general orbital mediante ángulos de Euler)
        //Restringe el cabeceo (theta) para impedir la inversión de la cámara o Gimbal Lock
        theta = glm::clamp(theta, 0.1f, glm::half_pi<float>() - 0.05f);

        //Conversión de coordenadas esféricas a cartesianas para posicionar el punto de vista
        glm::vec3 eye = escenaCentre + glm::vec3(
             d * cos(theta) * sin(psi),
             d * sin(theta),
             d * cos(theta) * cos(psi)
        );
        // Define la matriz de vista apuntando al centro de 
        // la escena y calcula la perspectiva con zoom dinámico
        VM = glm::lookAt(eye, escenaCentre, glm::vec3(0, 1, 0));

        float aspect = (float)ample / (float)alt;
        PM = glm::perspective(fov, aspect, 0.1f, d * 3.0f);
    }

    // Envía las matrices finales calculadas al Vertex Shader
    glUniformMatrix4fv(VMLoc, 1, GL_FALSE, &VM[0][0]);
    glUniformMatrix4fv(PMLoc, 1, GL_FALSE, &PM[0][0]);
}
//********** */
// ─────────────────────────────────────────────────────
//configuracion de la cámara cenital ortográfica utilizada para el minimapa
void MyGLWidget::calculaCameraOrtho() {
    glm::vec3 eye = escenaCentre + glm::vec3(0, escenaRadi * 2.0f, 0);
    glm::mat4 vmOrtho = glm::lookAt(eye, escenaCentre, glm::vec3(0, 0, -1));
    float r = escenaRadi * 1.05f;
    glm::mat4 pmOrtho = glm::ortho(-r, r, -r, r, 0.1f, escenaRadi * 5.0f);
    glUniformMatrix4fv(VMLoc, 1, GL_FALSE, &vmOrtho[0][0]);
    glUniformMatrix4fv(PMLoc, 1, GL_FALSE, &pmOrtho[0][0]);
}




//************ */
//Envío y actualización de las variables uniformes de iluminación (World Space)
void MyGLWidget::uploadLightUniforms() {
    // Ajusta la intensidad de la luz ambiental según el ciclo Día/Noche
    glm::vec3 amb = nightMode ? glm::vec3(0.05f) : glm::vec3(0.15f);
    glUniform3fv(ambientColorLoc, 1, &amb[0]);

    // Calcula la posición orbital del sol sobre el plano Z=0 usando coordenadas polares
    float rad = glm::radians(sunAngle);
    glm::vec3 sPos = escenaCentre + escenaRadi * glm::vec3(cos(rad), sin(rad), 0.0f);
    glUniform3fv(sunPosLoc,   1, &sPos[0]);
    glUniform3fv(sunColorLoc, 1, &sunColorVal[0]);
    glUniform1f(sunOnLoc, nightMode ? 0.0f : 1.0f);
 
    // Activa o desactiva los cálculos shader del modo noche
    glUniform1i(nightModeLoc, nightMode ? 1 : 0);
 
    //Define los datos espaciales e intensidad de la linterna focal del jugador
    glm::vec3 torchP(playerRow + 0.5f, 1.6f, playerCol + 0.5f);
    glm::vec3 torchD(-sin(playerAngle), -0.2f, -cos(playerAngle));
    torchD = glm::normalize(torchD);
    glUniform3fv(torchPosLoc, 1, &torchP[0]);
    glUniform3fv(torchDirLoc, 1, &torchD[0]);
    glUniform1f(torchOnLoc, nightMode ? 1.0f : 0.0f);
 
    // Focus del fantasma
    glm::vec3 ghostP(ghostRow + 0.5f, 0.65f, ghostCol + 0.5f);
    glm::vec3 ghostD(0.0f, -1.0f, 0.0f);  // apunta avall com a llum cenital
    glUniform3fv(ghostLightPosLoc, 1, &ghostP[0]);
    glUniform3fv(ghostLightDirLoc, 1, &ghostD[0]);
    glUniform1f(ghostLightOnLoc, nightMode ? 1.0f : 0.0f);
 
    //Actualiza las posiciones y direcciones de los focos de luz individuales de cada moneda
    int nc = (int)coins.size();
    glUniform1i(numCoinsLoc, nc);
    for (int i = 0; i < nc && i < 10; i++) {
        // Posicio de la moneda
        glm::vec3 cp(coins[i].first + 0.5f, 0.3f + 0.25f, coins[i].second + 0.5f);
        // Normal de la cara frontal de la moneda, rotada amb coinAngle
        glm::vec3 cd(sin(coinAngle), 0.0f, cos(coinAngle));  // apunta al pla XZ
        glUniform3fv(coinLightPosLoc[i], 1, &cp[0]);
        glUniform3fv(coinLightDirLoc[i], 1, &cd[0]);
    }
}

/*void MyGLWidget::uploadLightUniforms() {
    // Ambient suau
    glm::vec3 amb = nightMode ? glm::vec3(0.05f) : glm::vec3(0.15f);
    glUniform3fv(ambientColorLoc, 1, &amb[0]);
 
    // 1. Sol mòbil (Pasamos la posición a View Space)
    float rad = glm::radians(sunAngle);
    glm::vec3 sPos = escenaCentre + escenaRadi * glm::vec3(cos(rad), sin(rad), 0.0f);
    
    // CORRECCIÓN: Multiplicar por VM con w=1.0f
    glm::vec3 sPos_VS = glm::vec3(VM * glm::vec4(sPos, 1.0f)); 
    glUniform3fv(sunPosLoc,   1, &sPos_VS[0]);
    glUniform3fv(sunColorLoc, 1, &sunColorVal[0]);
    glUniform1f(sunOnLoc, nightMode ? 0.0f : 1.0f);
 
    // Mode nocturn
    glUniform1i(nightModeLoc, nightMode ? 1 : 0);
 
    // 2. Llanterna groga del jugador 
    glm::vec3 torchP(playerRow + 0.5f, 1.6f, playerCol + 0.5f);
    glm::vec3 torchD(-sin(playerAngle), -0.2f, -cos(playerAngle));
    torchD = glm::normalize(torchD);
    
    // CORRECCIÓN: Posición (w=1.0) y Dirección (w=0.0) a View Space
    glm::vec3 torchP_VS = glm::vec3(VM * glm::vec4(torchP, 1.0f));
    glm::vec3 torchD_VS = glm::vec3(VM * glm::vec4(torchD, 0.0f));
    glUniform3fv(torchPosLoc, 1, &torchP_VS[0]);
    glUniform3fv(torchDirLoc, 1, &torchD_VS[0]);
    glUniform1f(torchOnLoc, nightMode ? 1.0f : 0.0f);
 
    // 3. Focus del fantasma
    glm::vec3 ghostP(ghostRow + 0.5f, 0.65f, ghostCol + 0.5f);
    glm::vec3 ghostD(0.0f, -1.0f, 0.0f);  
    
    // CORRECCIÓN: Posición (w=1.0) y Dirección (w=0.0) a View Space
    glm::vec3 ghostP_VS = glm::vec3(VM * glm::vec4(ghostP, 1.0f));
    glm::vec3 ghostD_VS = glm::vec3(VM * glm::vec4(ghostD, 0.0f));
    glUniform3fv(ghostLightPosLoc, 1, &ghostP_VS[0]);
    glUniform3fv(ghostLightDirLoc, 1, &ghostD_VS[0]);
    glUniform1f(ghostLightOnLoc, nightMode ? 1.0f : 0.0f);
 
    // 4. Spotlight de cada moneda (Increment 7)
    int nc = (int)coins.size();
    glUniform1i(numCoinsLoc, nc);
    for (int i = 0; i < nc && i < 10; i++) {
        glm::vec3 cp(coins[i].first + 0.5f, 0.3f + 0.25f, coins[i].second + 0.5f);
        glm::vec3 cd(sin(coinAngle), 0.0f, cos(coinAngle));  
        
        // CORRECCIÓN: Posición (w=1.0) y Dirección (w=0.0) a View Space por cada moneda
        glm::vec3 cp_VS = glm::vec3(VM * glm::vec4(cp, 1.0f));
        glm::vec3 cd_VS = glm::vec3(VM * glm::vec4(cd, 0.0f));
        glUniform3fv(coinLightPosLoc[i], 1, &cp_VS[0]);
        glUniform3fv(coinLightDirLoc[i], 1, &cd_VS[0]);
    }
}*/








//******** */
void MyGLWidget::paintMinimap()
{
    // Mida i posició del minimap (cantonada inferior dreta)
    int size = std::min(ample, alt) / 3;
    int x    = ample - size - 10;
    int y    = 10;

    //Configura el Viewport secundario y restringe el limpiado de píxeles mediante Scissor Test
    glViewport(x, y, size, size);
    glScissor (x, y, size, size);
    glEnable(GL_SCISSOR_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);   //Conserva el color de fondo previo, solo limpia profundidad

    // Fuerza el cambio de cámaras y luces al modo ortográfico
    calculaCameraOrtho();
    uploadLightUniforms();

    // Redibujo masivo: Suelo del laberinto
    glBindVertexArray(VAO_Cub);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < M; j++) {
            modelTransformFloor(i, j);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

    // Redibujo masivo: Muros estructurales
    glBindVertexArray(VAO_Wall);
    for (int i = 0; i < N; i++)
        for (int j = 0; j < M; j++)
            if (maze[i][j] == 1) {
                modelTransformWall(i, j);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }

    // Redibujo de personajes: Morty y el Fantasma
    glBindVertexArray(VAO_Morty);
    modelTransformMorty();
    glDrawArrays(GL_TRIANGLES, 0, mortyModel.faces().size() * 3);

    glBindVertexArray(VAO_Ghost);
    modelTransformGhost();
    glDrawArrays(GL_TRIANGLES, 0, ghostModel.faces().size() * 3);

    // Redibujo de elementos recolectables: Monedas activas
    glBindVertexArray(VAO_Coin);
    for (auto &c : coins) {
        modelTransformCoin(c.first, c.second);
        glDrawArrays(GL_TRIANGLES, 0, coinModel.faces().size() * 3);
    }

    // Finaliza el render del minimapa y restaura el estado original del buffer
    glBindVertexArray(0);
    glDisable(GL_SCISSOR_TEST);
}

// Escaneo inicial de la matriz del laberinto para identificar los puntos de spawn
void MyGLWidget::findInitialPositions() {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < M; j++) {
            if (maze[i][j] == 2) { 
                playerRow = i; playerCol = j; 
                initialPlayerRow = i; initialPlayerCol = j; // <--- AÑADE ESTO
            }
            if (maze[i][j] == 3) { 
                ghostRow = i;  ghostCol = j;  
                initialGhostRow = i;  initialGhostCol = j;  // <--- AÑADE ESTO
            }
            if (maze[i][j] == 4) { 
                exitRow = i;   exitCol = j;   
            }
        }
    }
}


// Ubicación aleatoria y dispersión de hasta 10 monedas en pasillos vacíos
void MyGLWidget::generateCoins() {
    coins.clear();
    std::vector<std::pair<int,int>> free;

    // Almacena las coordenadas de todas las casillas transitables libres (tipo 0)
    for (int i=0;i<N;i++)
        for (int j=0;j<M;j++)
            if (maze[i][j]==0) free.push_back({i,j});

    // Mezcla de manera pseudoaleatoria el vector de posiciones libres
    std::shuffle(free.begin(), free.end(),std::default_random_engine(std::random_device{}()));
    
    // Selecciona como máximo las primeras 10 posiciones mezcladas
    int n = std::min(10, (int)free.size());
    coins.assign(free.begin(), free.begin()+n);
}





// ─────────────────────────────────────────
// modelTransform() base — no s'usa directament
void MyGLWidget::modelTransform() {}
// ─────────────────────────────────────────


//posicionar un bloque de pared
void MyGLWidget::modelTransformWall(int row, int col) {
    glm::mat4 TG(1.0f);
    TG = glm::translate(TG, glm::vec3(row, 0.0f, col));
    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
}


//posicionar y achatar un bloque de suelo
void MyGLWidget::modelTransformFloor(int row, int col) {
    glm::mat4 TG(1.0f);
    TG = glm::translate(TG, glm::vec3(row, -0.1f, col));
    TG = glm::scale(TG, glm::vec3(1.0f, 0.1f, 1.0f));
    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
}

//escalado automático, rotación física y ajuste de base
void MyGLWidget::modelTransformMorty() {
    float s = 1.5f / bboxMorty.altura();
    glm::vec3 cb = bboxMorty.centreBase();
    glm::mat4 TG(1.0f);
    TG = glm::translate(TG, glm::vec3(playerRow+0.5f, 0.0f, playerCol+0.5f));
    TG = glm::rotate(TG, playerAngle, glm::vec3(0,1,0));
    TG = glm::scale(TG, glm::vec3(s));
    TG = glm::translate(TG, -cb);  // corregeix origen
    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
}

void MyGLWidget::modelTransformGhost() {
    float s = 0.65f / bboxGhost.altura();
    glm::vec3 cb = bboxGhost.centreBase();
    glm::mat4 TG(1.0f);
    TG = glm::translate(TG, glm::vec3(ghostRow+0.5f, 0.0f, ghostCol+0.5f));
    TG = glm::scale(TG, glm::vec3(s));
    TG = glm::translate(TG, -cb);
    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
}


// ─── Lògica del joc ──────────────────────────────────
//Inicialización del estado del bucle del juego
void MyGLWidget::startGame() {
    resetScene();
    gameState = GameState::PLAYING;
    emit gameStateChanged(gameState);
    emit coinsChanged(0, 10);
    update();
}


// Restauración de variables globales del juego a sus valores por defecto
void MyGLWidget::resetScene() {
    playerRow  = initialPlayerRow;  
    playerCol  = initialPlayerCol;
    ghostRow   = initialGhostRow;   
    ghostCol   = initialGhostCol;
    playerAngle = 0.0f;
    coinAngle   = 0.0f;

    ghostDirRow = 0;
    ghostDirCol = 1;

    generateCoins();
    // Càmera
    psi   = 0.0f;
    theta = 0.5f;
    zoomFov = glm::radians(50.0f);
    firstPerson = false;

    //notifica cambios
    emit psiChanged(psi);
    emit thetaChanged(theta);
    emit zoomChanged(glm::degrees(zoomFov));
}



/*void MyGLWidget::moveGhost() {
    // Definimos las 4 direcciones posibles (Arriba, Abajo, Izquierda, Derecha)
    std::vector<std::pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    std::vector<std::pair<int, int>> validMoves;
    bool currentDirIsValid = false;

    for (auto d : directions) {
        int r = ghostRow + d.first;
        int c = ghostCol + d.second;
        // Si está dentro de los límites y no es pared (1)
        if (r >= 0 && r < N && c >= 0 && c < M && maze[r][c] != 1) {
            validMoves.push_back({r, c});
        }
    }

    if (!validMoves.empty()) {
        // Elegir una dirección aleatoria de las válidas
        int index = rand() % validMoves.size();
        ghostRow = validMoves[index].first;
        ghostCol = validMoves[index].second;
    }
}*/
void MyGLWidget::moveGhost() {
    // Definir las 4 direcciones cardinales posibles
    std::vector<std::pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    std::vector<std::pair<int, int>> validMoves;
    bool currentDirIsValid = false;

    //Escanea el entorno para validar qué casillas adyacentes no tienen paredes
    for (auto d : directions) {
        int r = ghostRow + d.first;
        int c = ghostCol + d.second;
        if (r >= 0 && r < N && c >= 0 && c < M && maze[r][c] != 1) {
            validMoves.push_back(d);
            // Comprovar si la direcció que ja portava segueix estant lliure
            if (d.first == ghostDirRow && d.second == ghostDirCol) {
                currentDirIsValid = true;
            }
        }
    }

    //Evalúa si se encuentra bloqueado de frente o ante una 
    // bifurcación/crucesbool isIntersection = (validMoves.size() > 2);
    bool isBlocked = !currentDirIsValid;

    // Cambia el rumbo aleatoriamente sólo si se choca o llega a un cruce de caminos
    if (isBlocked || isIntersection) {
        if (!validMoves.empty()) {
            // Tria una nova direcció completament a l'atzar d'entre les lliures
            int index = rand() % validMoves.size();
            ghostDirRow = validMoves[index].first;
            ghostDirCol = validMoves[index].second;
        }
    }

    // Desplaza físicamente al fantasma una casilla según la dirección elegida
    ghostRow += ghostDirRow;
    ghostCol += ghostDirCol;
}


//Transformación geométrica para las monedas (Añade elevación y rotación sobre su eje)
void MyGLWidget::modelTransformCoin(int row, int col) {
    float s = 0.5f / bboxCoin.altura();
    glm::vec3 cb = bboxCoin.centreBase();
    glm::mat4 TG(1.0f);
    TG = glm::translate(TG, glm::vec3(row+0.5f, 0.3f, col+0.5f)); // 0.3 d'alçada
    TG = glm::rotate(TG, coinAngle, glm::vec3(0,1,0));  // ← rotació
    TG = glm::scale(TG, glm::vec3(s));
    TG = glm::translate(TG, -cb);
    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
}


// Colocación inteligente de la torre exterior en función de la salida del laberinto
void MyGLWidget::modelTransformTower()
{
    float s  = 6.0f / bboxTower.altura();
    glm::vec3 cb = bboxTower.centreBase();
    glm::mat4 TG(1.0f);

    // Detectar en qué lado del borde está la salida y colocar la torre
    // fuera del laberinto, adyacente a la casilla de salida
    glm::vec3 offset(0.0f);
    float rotY = 0.0f;

    // Detecta en qué extremo exterior del laberinto se encuentra la salida y orienta la torre
    if (exitRow == 0) {
        // Borde superior → torre al norte (Z negativa)
        offset = glm::vec3(exitCol + 0.5f, 0.0f, -1.0f);
        rotY   = 0.0f;
    } else if (exitRow == N-1) {
        // Borde inferior → torre al sur (Z positiva)
        offset = glm::vec3(exitCol + 0.5f, 0.0f, M + 0.5f);
        rotY   = glm::radians(180.0f);
    } else if (exitCol == 0) {
        // Borde izquierdo → torre al oeste (X negativa)
        offset = glm::vec3(-1.0f, 0.0f, exitRow + 0.5f);
        rotY   = glm::radians(270.0f);
    } else {
        // Borde derecho → torre al este (X positiva)
        offset = glm::vec3(N + 0.5f, 0.0f, exitRow + 0.5f);
        rotY   = glm::radians(90.0f);
    }

    TG = glm::translate(TG, offset);
    TG = glm::rotate(TG, rotY, glm::vec3(0, 1, 0));
    TG = glm::scale(TG, glm::vec3(s));
    TG = glm::translate(TG, -cb);
    glUniformMatrix4fv(transLoc, 1, GL_FALSE, &TG[0][0]);
}


//************************* */
void MyGLWidget::paintGL ( ){

    // Limpia los buffers de color y de profundidad antes de pintar el frame
    glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0, 0, ample, alt);

    // Sincroniza la cámara activa y actualiza las luces en el shader
    calculaCamera();
    uploadLightUniforms();

    // ── Terra ──
    // Dibujo del suelo mediante instanciación lógica por bucles
    glBindVertexArray(VAO_Cub);
    for (int i=0; i<N; i++)
        for (int j=0; j<M; j++) {
            modelTransformFloor(i, j);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }


    // ── Parets ──
    // Dibujo de los bloques estructurales de los muros
    glBindVertexArray(VAO_Wall);
    for (int i=0; i<N; i++)
        for (int j=0; j<M; j++)
            if (maze[i][j] == 1) {
                modelTransformWall(i, j);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }

    
    
    //Envío y dibujado de mallas complejas cargadas de archivos .obj (Morty y Fantasma)
    glBindVertexArray(VAO_Morty);
    modelTransformMorty();
    glDrawArrays(GL_TRIANGLES, 0, mortyModel.faces().size() * 3);

    glBindVertexArray(VAO_Ghost);
    modelTransformGhost();
    glDrawArrays(GL_TRIANGLES, 0, ghostModel.faces().size() * 3);

    // Bucle para iterar y pintar cada una de las monedas que queden en el mapa
    glBindVertexArray(VAO_Coin);
    for (auto &c : coins) {
        modelTransformCoin(c.first, c.second);
        glDrawArrays(GL_TRIANGLES, 0, coinModel.faces().size() * 3);
    }


    //Configuración especial de flags de shader para aplicar texturas sobre el modelo de la Torre
    glUniform1i(textActiveLoc, 1);
    glUniform1i(textLoc, 0);

    glBindVertexArray(VAO_Tower);
    modelTransformTower();
    glDrawArrays(GL_TRIANGLES, 0, towerModel.faces().size() * 3);

    glUniform1i(textActiveLoc, 0);

    paintMinimap();

    //Restaura el Viewport completo principal para evitar corrupción en futuros frames
    glViewport(0, 0, ample, alt);

    glBindVertexArray(0);
}

void MyGLWidget::resizeGL(int w, int h) {
    BL2GLWidget::resizeGL(w, h);  // actualitza ample i alt
    // PM es recalcula a calculaCamera() amb el nou aspect ratio
    // No cal fer res més aquí si calculaCamera() usa ample/alt
}
//*************************** */

void MyGLWidget::loadModel(const QString &path, Model &model,GLuint &vao, GLuint &vbo) {
    model.load(path.toStdString());
    int numVerts = model.faces().size() * 3;

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    GLuint vbos[3];
    glGenBuffers(3, vbos);

    // Posicions
    glBindBuffer(GL_ARRAY_BUFFER, vbos[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float)*numVerts*3,model.VBO_vertices(), GL_STATIC_DRAW);
    GLuint vLoc = glGetAttribLocation(program->programId(), "vertex");
    glVertexAttribPointer(vLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(vLoc);

    // Normals
    glBindBuffer(GL_ARRAY_BUFFER, vbos[1]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float)*numVerts*3,model.VBO_normals(), GL_STATIC_DRAW);
    GLuint nLoc = glGetAttribLocation(program->programId(), "normal");
    glVertexAttribPointer(nLoc, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(nLoc);

    // Color (matamb, RGBA → agafem RGB)
    glBindBuffer(GL_ARRAY_BUFFER, vbos[2]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float)*numVerts*4,model.VBO_matamb(), GL_STATIC_DRAW);
    GLuint cLoc = glGetAttribLocation(program->programId(), "color");
    glVertexAttribPointer(cLoc, 3, GL_FLOAT, GL_FALSE,4*sizeof(float), (void*)0);
    glEnableVertexAttribArray(cLoc);

    vbo = vbos[0];
    glBindVertexArray(0);
}



// Algoritmo de cálculo de los puntos extremos de una Caja del Modelo (AABB)
BBox MyGLWidget::calculaCapsaModel(Model &m) {
    BBox bb;
    const float *v = m.VBO_vertices();
    int n = m.faces().size() * 3 * 3;

    // Inicializa los límites con valores máximos y mínimos inversos infinitos
    bb.pmin = glm::vec3(FLT_MAX);
    bb.pmax = glm::vec3(-FLT_MAX);

    // Compara vértice a vértice en los tres ejes para estirar la caja contenedora
    for (int i = 0; i < n; i += 3) {
        glm::vec3 vert(v[i], v[i+1], v[i+2]);
        bb.pmin = glm::min(bb.pmin, vert);
        bb.pmax = glm::max(bb.pmax, vert);
    }
    return bb;
}

// Slot/Método setter para activar o desactivar la noche
void MyGLWidget::setNightMode(bool on) {
    nightMode = on;
    update();
}


// Slot/Método setter para pausar o reanudar el giro de las monedas
void MyGLWidget::setCoinRotation(bool on) {
    coinRotating = on;
}


// Slot/Método setter para aplicar un nuevo color al sol
void MyGLWidget::setSunColor(QColor c) {
    sunColorVal = glm::vec3(c.redF(), c.greenF(), c.blueF());
    update();
}


// Slot/Método setter para variar la inclinación angular del sol
void MyGLWidget::setSunAngle(float angleDeg) {
    // angleDeg va de -90 a 90 descrivint el meridià
    sunAngle = glm::clamp(angleDeg, -89.9f, 89.9f);
    update();
}


// Slot/Método setter para alternar entre Primera y Tercera persona
void MyGLWidget::setFirstPerson(bool fp) {
    firstPerson = fp;
    update();
}


// Setters para la rotación de cámara 
// en coordenadas polares (Psi y Theta) e inyección de FOV (Zoom)
void MyGLWidget::setPsi(float v) {
    psi = v;
    update();
}


void MyGLWidget::setTheta(float v) {
    theta = glm::clamp(v, 0.1f, glm::half_pi<float>() - 0.05f);
    update();
}


void MyGLWidget::setZoom(float fovDeg) {
    zoomFov = glm::clamp(glm::radians(fovDeg), glm::radians(5.0f), glm::radians(150.0f));
    update();
}



void MyGLWidget::keyPressEvent(QKeyEvent *event) {
    makeCurrent();

    // Tecles de llum (sempre actives)
    if (event->key() == Qt::Key_O) {
        sunAngle -= 5.0f;
        if (sunAngle < -89.9f) sunAngle = 89.9f;  // cicle
        update(); return;
    }
    if (event->key() == Qt::Key_P) {
        sunAngle += 5.0f;
        if (sunAngle > 89.9f) sunAngle = -89.9f;
        update(); return;
    }
    if (event->key() == Qt::Key_N) {
        nightMode = !nightMode;
        update(); return;
    }

    // Zoom (sempre actiu)
    if (event->key() == Qt::Key_Plus || event->key() == Qt::Key_Equal) {
        zoomFov -= glm::radians(2.0f);
        zoomFov = glm::clamp(zoomFov, glm::radians(5.0f), glm::radians(150.0f));
        emit zoomChanged(glm::degrees(zoomFov));
        update(); return;
    }
    if (event->key() == Qt::Key_Minus) {
        zoomFov += glm::radians(2.0f);
        zoomFov = glm::clamp(zoomFov, glm::radians(5.0f), glm::radians(150.0f));
        emit zoomChanged(glm::degrees(zoomFov));
        update(); return;
    }
 
    // Càmera
    if (event->key() == Qt::Key_C) {
        firstPerson = !firstPerson;
        update(); return;
    }
 
    // Moviment  only when PLAYING
    if (gameState != GameState::PLAYING) {
        if (event->key() == Qt::Key_Space || event->key() == Qt::Key_S) {
            startGame();
            return;
        }
        event->ignore(); 
        return; 
    }
 
    int nextRow = playerRow, nextCol = playerCol;
    bool moved = false;
    switch (event->key()) {
        case Qt::Key_Left:
            // Giro del personaje 90 grados a la izquierda (+PI/2 radianes)
            playerAngle += M_PI / 2.0f;
            if (playerAngle >= 2.0f * M_PI) playerAngle -= 2.0f * M_PI;
            break;

        case Qt::Key_Right:
            // Giro del personaje 90 grados a la derecha (-PI/2 radianes)
            playerAngle -= M_PI / 2.0f;
            if (playerAngle < 0.0f) playerAngle += 2.0f * M_PI;
            break;

        case Qt::Key_Up: {
            // Avanzar hacia adelante proyectando el paso 
            // trigonométricamente según la orientación
            // Multipliquem per -cos i -sin respectant el mapeig original del teu projecte
            int dc = glm::round(-cos(playerAngle));
            int dr = glm::round(-sin(playerAngle));
            
            nextRow = playerRow + dr;
            nextCol = playerCol + dc;
            moved = true;
            break;
        }
        case Qt::Key_Down: {
            // Retrocedir cap enrere basant-se en l'orientació actual
            // Retroceder en la dirección contraria a la mirada
            int dc = glm::round(-cos(playerAngle));
            int dr = glm::round(-sin(playerAngle));
            
            // Restamos en lugar de sumar para ir en dirección opuesta
            nextRow = playerRow - dr;
            nextCol = playerCol - dc;
            moved = true;
            break;
        }
        default:
            event->ignore();
            return;
    }

    // Comprobador y ejecutor físico de desplazamiento libre de colisiones estructurales
    if (moved) {
        if (nextRow >= 0 && nextRow < N && nextCol >= 0 && nextCol < M
            && maze[nextRow][nextCol] != 1) {
            playerRow = nextRow;
            playerCol = nextCol;
            // El fantasma es mou de forma automàtica només quan el personatge avança
            moveGhost();
        }
    }
    emit psiChanged(psi);
    emit thetaChanged(theta);

    // Recollida de monedes
    size_t antes = coins.size();
    coins.erase(std::remove_if(coins.begin(), coins.end(),
        [&](const std::pair<int,int> &c) {
            return c.first == playerRow && c.second == playerCol;
        }), coins.end());
    if (coins.size() < antes)
        emit coinsChanged(10 - (int)coins.size(), 10);

    checkGameStatus();
    update();
}




void MyGLWidget::mousePressEvent(QMouseEvent *event)
{
    lastMousePos = event->pos();
    if (event->button() == Qt::LeftButton)  draggingLeft  = true;
    if (event->button() == Qt::RightButton) draggingRight = true;
    setFocus();
}

void MyGLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)  draggingLeft  = false;
    if (event->button() == Qt::RightButton) draggingRight = false;
    setFocus();
}

void MyGLWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (firstPerson) return;   // en 1a persona el ratolí no mou la càmera general
    makeCurrent(); // not sure if this should be here
    QPoint delta = event->pos() - lastMousePos;
    lastMousePos = event->pos();


    // Botón izquierdo: rota los ángulos de Euler (Psi y Theta) para orbitar la escena
    if (draggingLeft) {
        // Rotar càmera – Euler angles
        psi   -= delta.x() * 0.01f;   // horitzontal
        theta += delta.y() * 0.01f;   // vertical (invertit per comportament natural)
        theta  = glm::clamp(theta, 0.1f, glm::half_pi<float>() - 0.05f);
        emit psiChanged(psi);
        emit thetaChanged(theta);

    }

    // Botón derecho: incrementa o decrementa de forma analógica el FOV simulando zoom óptico
    if (draggingRight) {
        // Zoom: moure cap amunt → ampliar (FOV menor)
        zoomFov -= delta.y() * 0.005f;
        zoomFov  = glm::clamp(zoomFov, glm::radians(5.0f), glm::radians(150.0f));
        emit zoomChanged(glm::degrees(zoomFov));
    }

    
    update();
}


//*********************** */
// Comprobación analítica de las dos condiciones de fin de partida (Victoria o Derrota)
void MyGLWidget::checkGameStatus() {
    if (playerRow == ghostRow && playerCol == ghostCol) {
        gameState = GameState::GAMEOVER;
        emit gameStateChanged(gameState);
    }
    if (maze[playerRow][playerCol] == 4 && coins.empty()) {
        gameState = GameState::WIN;
        emit gameStateChanged(gameState);
    }
}



