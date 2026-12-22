#include <vector>
#include <cmath>
#include <algorithm>
#include "raylib.h"
#include "raymath.h"

#define Quant 500

#define ScreenX 1600
#define ScreenY 900

using namespace std;

// Margens da area onde as bolas podem se mover.
int offsetX = 250;
int offsetY = 10;

// Parametros do fluido e tamanho das celulas da busca espacial.
const float Gravity = 450;
const float Floor = ScreenY-offsetY;
const float SmoothingRadius = 20;
const float GridTam = SmoothingRadius;
const float ParticleMass = 1;
const float RestDensity = 0.003f;
const float PressureStiffness = 60000;
const float Viscosity = 900;
const float WallRestitution = 0.05f;
const float MaxAcceleration = 3500;
const float MaxSpeed = 600;
const int PhysicsSubSteps = 3;
const float Pi = 3.14159265359f;
const float Poly6Scale = 4.0f / (Pi * pow(SmoothingRadius, 8));
const Color MenuColor = WHITE;

const size_t MaxBalls = 1000;

// Quantidade de celulas da grade nos eixos X e Y.
const int quantGridX = ceil((ScreenX-2*offsetX)/GridTam);
const int quantGridY = ceil((ScreenY-2*offsetY)/GridTam);

float MouseRadius = 100;

// Seleciona a busca de vizinhos: grade espacial ou todos os pares.
bool Config = 1;

// Controla a criacao automatica e as interacoes das bolas com o mouse.
bool CreateMode = 1;
bool MoveComMouse = 0;
bool AcumuleNoMouse = 0;

// Guarda os dados de movimento e desenho de uma bola.
class Ball
{
    public:
    size_t ID;
    Vector2 pos;
    Vector2 vel;
    Vector2 acel;
    Vector2 Grid;
    float radius;
    Color color = RED;
    
    // Constroi uma bola com posicao, velocidade e raio informados.
    Ball(int _ID,float _x,float _y,float _velx,float _vely,float _radius)
    {
        ID=_ID;
        pos.x=_x;
        pos.y=_y;
        vel.x=_velx;
        vel.y=_vely;
        radius=_radius;
        acel.x=0;
        acel.y=0;
        
    }
};

// Balls guarda as bolas; cada celula de BallGrid[y][x] guarda seus indices.
vector<Ball> Balls;
vector<vector<vector<size_t>>> BallGrid(quantGridY, vector<vector<size_t>>(quantGridX));
vector<vector<size_t>> FluidNeighbors;
vector<float> Densities;
vector<float> Pressures;
vector<Vector2> Accelerations;

static size_t ID=0;

// Cria bolas aleatorias ou na posicao do mouse. O limite inclusivo gera quant + 1 bolas.
void CreateBalls(int quant, int createMouse)
{
    for(int i=0;i<quant;i++)
    {
        if(Balls.size() >= MaxBalls) break;
        float x;
        float y;
        float radius = 9;
        if(createMouse==1)
        {
            x = GetMouseX();
            y = GetMouseY();
        }else
        {
            x = GetRandomValue(offsetX,ScreenX-offsetX-radius);
            y = GetRandomValue(offsetY,offsetY+100); 
        }
        float velx = GetRandomValue(-35,35);
        float vely = GetRandomValue(-30,30);
        Balls.emplace_back(ID,x,y,velx,vely,radius);
        ID++;
    }
}


// Converte a posicao da tela em coordenadas de celula e registra a particula.
void checkGridPos(Ball& ball, size_t ballIndex)
{
    float relativeX = ball.pos.x-offsetX;
    float relativeY = ball.pos.y-offsetY;

    int gridX = static_cast<int>(floor(relativeX / GridTam));
    int gridY = static_cast<int>(floor(relativeY / GridTam));

    ball.Grid.x = static_cast<float>(gridX);
    ball.Grid.y = static_cast<float>(gridY);

    if (gridX < 0 || gridX >= quantGridX ||
        gridY < 0 || gridY >= quantGridY)
    {
        return;
    }

    BallGrid[gridY][gridX].push_back(ballIndex);
}

void CleanBallGrid()
{
    for(auto& linha : BallGrid)
    {
        for(auto& celula : linha)
        {
            celula.clear();
        }
    }
}

float Poly6Kernel(float distanceSquared)
{
    const float hSquared = SmoothingRadius * SmoothingRadius;
    if(distanceSquared >= hSquared) return 0;

    const float difference = hSquared - distanceSquared;
    return Poly6Scale * difference * difference * difference;
}

void BuildFluidNeighbors()
{
    CleanBallGrid();
    if(FluidNeighbors.size() < Balls.size())
    {
        FluidNeighbors.resize(Balls.size());
    }

    for(size_t i = 0; i < Balls.size(); ++i)
    {
        FluidNeighbors[i].clear();
    }

    for(size_t i = 0; i < Balls.size(); ++i)
    {
        checkGridPos(Balls[i], i);
    }

    const float hSquared = SmoothingRadius * SmoothingRadius;

    for(size_t i = 0; i < Balls.size(); ++i)
    {
        const Ball& ball = Balls[i];
        if(Config)
        {
            const int cellX = static_cast<int>(ball.Grid.x);
            const int cellY = static_cast<int>(ball.Grid.y);
            for(int y = cellY - 1; y <= cellY + 1; ++y)
            {
                for(int x = cellX - 1; x <= cellX + 1; ++x)
                {
                    if(x < 0 || x >= quantGridX || y < 0 || y >= quantGridY) continue;
                    for(size_t j : BallGrid[y][x])
                    {
                        const float dx = ball.pos.x - Balls[j].pos.x;
                        const float dy = ball.pos.y - Balls[j].pos.y;
                        if(dx * dx + dy * dy < hSquared) FluidNeighbors[i].push_back(j);
                    }
                }
            }
        }
        else
        {
            for(size_t j = 0; j < Balls.size(); ++j)
            {
                const float dx = ball.pos.x - Balls[j].pos.x;
                const float dy = ball.pos.y - Balls[j].pos.y;
                if(dx * dx + dy * dy < hSquared) FluidNeighbors[i].push_back(j);
            }
        }
    }
}

// Desenha a area de influencia do mouse e retorna sua velocidade aproximada.
Vector2 MoveBalls()
{
    if(MoveComMouse) DrawCircleLinesEx(GetMousePosition(), MouseRadius, 5, GRAY);

    Vector2 DeltaMouse = GetMouseDelta();
    Vector2 Vel = DeltaMouse/GetFrameTime();
    return Vel;
}

// Calcula densidade, pressao, viscosidade e integra o movimento das particulas.
void UpdatePhysics(float dt)
{
    if(dt <= 0) return;

    Vector2 MouseVel = {0,0};
    Vector2 MousePos = GetMousePosition();
    if(MoveComMouse) MouseVel = MoveBalls();
    if(AcumuleNoMouse) DrawCircleLinesEx(MousePos, MouseRadius, 5, DARKGRAY);

    BuildFluidNeighbors();
    Densities.resize(Balls.size());
    Pressures.resize(Balls.size());
    Accelerations.resize(Balls.size());
    std::fill(Densities.begin(), Densities.end(), 0.0f);

    for(size_t i = 0; i < Balls.size(); ++i)
    {
        for(size_t j : FluidNeighbors[i])
        {
            const float dx = Balls[i].pos.x - Balls[j].pos.x;
            const float dy = Balls[i].pos.y - Balls[j].pos.y;
            const float distanceSquared = dx * dx + dy * dy;
            Densities[i] += ParticleMass * Poly6Kernel(distanceSquared);
        }

        Densities[i] = std::max(Densities[i], 0.0001f);
        Pressures[i] = PressureStiffness * std::max(Densities[i] - RestDensity, 0.0f);
    }

    std::fill(Accelerations.begin(), Accelerations.end(), Vector2{0, Gravity});
    const float h5 = pow(SmoothingRadius, 5);
    const float pressureGradientScale = -30.0f / (Pi * h5);
    const float viscosityLaplacianScale = 40.0f / (Pi * h5);

    for(size_t i = 0; i < Balls.size(); ++i)
    {
        for(size_t j : FluidNeighbors[i])
        {
            if(i == j) continue;

            const float dx = Balls[i].pos.x - Balls[j].pos.x;
            const float dy = Balls[i].pos.y - Balls[j].pos.y;
            const float distanceSquared = dx * dx + dy * dy;
            if(distanceSquared <= 0.000001f) continue;

            const float distance = sqrt(distanceSquared);
            const float kernelDistance = SmoothingRadius - distance;
            const float gradient = pressureGradientScale * kernelDistance * kernelDistance;
            const float pressureTerm =
                Pressures[i] / (Densities[i] * Densities[i]) +
                Pressures[j] / (Densities[j] * Densities[j]);
            const float pressureAcceleration = -ParticleMass * pressureTerm * gradient;

            Accelerations[i].x += pressureAcceleration * dx / distance;
            Accelerations[i].y += pressureAcceleration * dy / distance;

            const float viscosityLaplacian = viscosityLaplacianScale * kernelDistance;
            const float viscosityFactor =
                Viscosity * ParticleMass * viscosityLaplacian / Densities[j];
            Accelerations[i].x += (Balls[j].vel.x - Balls[i].vel.x) * viscosityFactor;
            Accelerations[i].y += (Balls[j].vel.y - Balls[i].vel.y) * viscosityFactor;
        }

        const float accelerationSquared =
            Accelerations[i].x * Accelerations[i].x +
            Accelerations[i].y * Accelerations[i].y;
        if(accelerationSquared > MaxAcceleration * MaxAcceleration)
        {
            const float scale = MaxAcceleration / sqrt(accelerationSquared);
            Accelerations[i].x *= scale;
            Accelerations[i].y *= scale;
        }
    }

    for(size_t i = 0; i < Balls.size(); ++i)
    {
        Ball& ball = Balls[i];
        ball.acel = Accelerations[i];
        ball.vel.x += Accelerations[i].x * dt;
        ball.vel.y += Accelerations[i].y * dt;

        const float distanceToMouseSquared = Vector2DistanceSqr(ball.pos, MousePos);
        if(distanceToMouseSquared <= MouseRadius * MouseRadius && MoveComMouse)
        {
            ball.vel.x += MouseVel.x * dt;
            ball.vel.y += MouseVel.y * dt;
        }
        if(distanceToMouseSquared <= MouseRadius * MouseRadius && AcumuleNoMouse)
        {
            ball.vel.x += (MousePos.x - ball.pos.x) * dt * 15;
            ball.vel.y += (MousePos.y - ball.pos.y) * dt * 15;
        }

        const float speedSquared = ball.vel.x * ball.vel.x + ball.vel.y * ball.vel.y;
        if(speedSquared > MaxSpeed * MaxSpeed)
        {
            const float scale = MaxSpeed / sqrt(speedSquared);
            ball.vel.x *= scale;
            ball.vel.y *= scale;
        }

        ball.pos.x += ball.vel.x * dt;
        ball.pos.y += ball.vel.y * dt;

        if(ball.pos.x + ball.radius >= ScreenX - offsetX)
        {
            ball.pos.x = ScreenX - offsetX - ball.radius;
            ball.vel.x = -fabs(ball.vel.x) * WallRestitution;
        }
        if(ball.pos.x - ball.radius <= offsetX)
        {
            ball.pos.x = offsetX + ball.radius;
            ball.vel.x = fabs(ball.vel.x) * WallRestitution;
        }
        if(ball.pos.y + ball.radius >= ScreenY - offsetY)
        {
            ball.pos.y = ScreenY - offsetY - ball.radius;
            ball.vel.y = -fabs(ball.vel.y) * WallRestitution;
        }
        if(ball.pos.y - ball.radius <= offsetY)
        {
            ball.pos.y = offsetY + ball.radius;
            ball.vel.y = fabs(ball.vel.y) * WallRestitution;
        }
        ball.Grid.x = floor((ball.pos.x - offsetX) / GridTam);
        ball.Grid.y = floor((ball.pos.y - offsetY) / GridTam);
    }
}

// Divide o tempo do quadro em passos menores para atualizar a simulacao.
void UpdatePhysicsSubSteps(float dt, int subSteps)
{
    const float subDt = dt / static_cast<float>(subSteps);
    for(int i = 0; i < subSteps; ++i)
    {
        UpdatePhysics(subDt);
    }
}

// Desenha todas as bolas usando suas posicoes e cores.
void DrawCircleInScreen()
{
    for(const Ball& ball : Balls)
    {
        DrawCircleV(ball.pos, ball.radius * 1.8f, Color{35, 145, 255, 230});
    }
}

// Desenha as linhas que delimitam as celulas da grade.
void DrawGrid()
{
    int quantGridX = (ScreenX-2*offsetX)/GridTam;
    int quantGridY = (ScreenY-2*offsetY)/GridTam;

    for(int i = 0;i<quantGridX;i++)
    {
        for(int j = 0;j<=quantGridY;j++)
        {
            DrawRectangleLines((i*GridTam)+offsetX,(j*GridTam)+offsetY,GridTam,GridTam,MenuColor);
        }
    }
}

void SHowGridPos()
{
    for(const Ball& ball : Balls)
        {
            DrawText(
                TextFormat("%d;%d", static_cast<int>(ball.Grid.y), static_cast<int>(ball.Grid.x)),
                ball.pos.x,
                ball.pos.y,
                10,
                MenuColor
            );
        }
}

// Mostra informacoes da simulacao na tela.
void DrawScene(int FPS)
{
    DrawRectangle(0,static_cast<int>(Floor),ScreenX,ScreenY-static_cast<int>(Floor),DARKGRAY);
    DrawText(TextFormat("FPS: %i",FPS), 10,10,20, MenuColor);
    DrawText(TextFormat("Objetos: %i",static_cast<int>(Balls.size())),110,10,20,MenuColor);
    DrawText(TextFormat("Config: %s", Config==true ? "GRID" : "ALL"),10,30,20,MenuColor);
    DrawText(TextFormat("CreateMode: %s", CreateMode==true ? "Quant" : "fps60"),150,30,20,MenuColor);
}

// No modo automatico, cria bolas quando a taxa de quadros passa de 62 FPS.
void CreateBall60(int FPS)
{
    if(FPS>62) CreateBalls(1,0);
}



// Teclas 1/3 mostram a grade e coordenadas; 2/4/5 alternam modos de interacao.
void DebugRenders()
{
    // Estados persistentes usados para ligar e desligar visualizacoes.
    static bool showGrid = false;
    static bool showGridPosition = false;

    if(IsKeyPressed(KEY_ONE)) showGrid = !showGrid;
    if(IsKeyPressed(KEY_TWO)) CreateMode = !CreateMode;
    if(IsKeyPressed(KEY_THREE)) showGridPosition = !showGridPosition;
    if(IsKeyPressed(KEY_FOUR)) MoveComMouse = !MoveComMouse;
    if(IsKeyPressed(KEY_FIVE)) AcumuleNoMouse = !AcumuleNoMouse;

    if(showGrid) DrawGrid();
    if(showGridPosition) SHowGridPos();

    // Z limpa as bolas, X cria uma leva aleatoria e C alterna a busca de vizinhos.
    if(IsKeyPressed(KEY_Z)) {Balls.clear(); ID=0;}
    if(IsKeyPressed(KEY_X)) CreateBalls(250,0);
    if(IsKeyPressed(KEY_C)) Config=!Config;

    MoveBalls();
    
}

// Inicializa a janela e executa atualizacao, entrada e desenho a cada quadro.
int main()
{
    InitWindow(ScreenX,ScreenY,"fisica bolistica - fluido SPH");

    CreateBalls(Quant,0);
    
    while(!WindowShouldClose())
    {
        int FPS = GetFPS();
        float DT = GetFrameTime();
        UpdatePhysicsSubSteps(DT,PhysicsSubSteps);
        
        if(!CreateMode) CreateBall60(FPS);

        // Clique esquerdo cria uma bola na posicao do mouse.
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) CreateBalls(1,1);

        BeginDrawing();
        ClearBackground(BLACK);
        DrawCircleInScreen();
        DrawScene(FPS);
        DebugRenders();
        //DrawText("teste1",ScreenX/2,ScreenY/2,30,BLACK);
        EndDrawing();   
    }
    CloseWindow();
    return 0;
}