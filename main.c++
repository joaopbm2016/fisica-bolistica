#include <vector>
#include <cmath>
#include "raylib.h"
#include "raymath.h"

#define Quant 900

#define ScreenX 1000
#define ScreenY 900

using namespace std;

// Margens da area onde as bolas podem se mover.
int offsetX = 250;
int offsetY = 10;

// Gravidade, limite inferior, amortecimento nas paredes e tamanho das celulas.
const float Gravity = 450;
const float Floor = ScreenY-offsetY;
const float Fricton = 0.08;
const float GridTam = 8;
const Color MenuColor = WHITE;

const size_t MaxBalls = 1000;

// Quantidade de celulas da grade nos eixos X e Y.
const int quantGridX = ceil((ScreenX-2*offsetX)/GridTam);
const int quantGridY = ceil((ScreenY-2*offsetY)/GridTam);

float MouseRadius = 100;

// Seleciona o algoritmo de colisao: grade espacial ou todos os pares.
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

static size_t ID=0;

// Cria bolas aleatorias ou na posicao do mouse. O limite inclusivo gera quant + 1 bolas.
void CreateBalls(int quant, int createMouse)
{
    for(int i=0;i<quant;i++)
    {
        if(Balls.size()>=MaxBalls && CreateMode) break;
        float x;
        float y;
        float radius = 4;//GetRandomValue(5,10);
        if(createMouse==1)
        {
            x = GetMouseX();
            y = GetMouseY();
        }else
        {
            x = GetRandomValue(offsetX,ScreenX-offsetX-radius);
            y = GetRandomValue(offsetY,offsetY+100); 
        }
        float velx = GetRandomValue(-150,150);
        float vely = 0;
        Balls.emplace_back(ID,x,y,velx,vely,radius);
        ID++;
    }
}


// Aplica o impulso da colisao e separa as bolas quando estao sobrepostas.
void resolveColision(Ball &obj1,Ball &obj2,float dx,float dy,float dist,float radius)
{
    // Vetor normal entre os centros das duas bolas.
    dist = sqrt(dist);
    float nx = dx / dist;
    float ny = dy / dist;

    // Diferenca relativa das velocidades.
    float dsx = obj1.vel.x - obj2.vel.x;
    float dsy = obj1.vel.y - obj2.vel.y;

    // Produto escalar usado para decidir o sentido do impulso.
    float dot = (dsx * nx) + (dsy * ny);
    
     if(dist < radius && dist > 0)
    {
        float overlap = radius - dist;
        obj1.pos.x += nx * overlap *0.5;
        obj1.pos.y += ny * overlap *0.5;

        obj2.pos.x -= nx * overlap *0.5;
        obj2.pos.y -= ny * overlap *0.5;
    }
    
    if(dot>=0) return;
    
    float impulso = -(1.0f + Fricton) * dot;
    impulso /= 2.0f;

    obj1.vel.x += impulso * nx;
    obj1.vel.y += impulso * ny;

    obj2.vel.x -= impulso * nx;
    obj2.vel.y -= impulso * ny;
    
   

}

// Verifica a distancia entre duas bolas e resolve a colisao se houver contato.
void CheckColision(Ball &obj1,Ball &obj2)
{
    if(obj1.pos.x==obj2.pos.x && obj1.pos.y==obj2.pos.y)
    {
        return;
    }

    float dx = obj1.pos.x-obj2.pos.x;
    float dy = obj1.pos.y-obj2.pos.y;
    float dist = (dx)*(dx)+(dy)*(dy);
    float radius = obj1.radius+obj2.radius;

    if(dist<radius*radius &&dist>0)
    {
        resolveColision(obj1,obj2,dx,dy,dist,radius);
    }
}


// Procura possiveis colisores na celula da bola e nas celulas vizinhas.
void checkColisionGrid(size_t ballIndex)
{

    Ball& ball1 = Balls[ballIndex];

    for(int dx=-1;dx<=1;dx++)
    {
        for(int dy=-1;dy<=1;dy++)
        {
            int gridX = static_cast<int>(ball1.Grid.x) + dx;
            int gridY = static_cast<int>(ball1.Grid.y) + dy;
            
            if(gridX < 0 || gridX >=quantGridX || 
               gridY < 0 || gridY >= quantGridY)
            {
                // Ignora vizinhos fora da grade para evitar acesso invalido.
                continue;
            }

            const vector<size_t>& encontrados = BallGrid[gridY][gridX];
            
            for(size_t otherIndex : encontrados)
            {
                //if (otherIndex <= ballIndex) continue;
                CheckColision(ball1,Balls[otherIndex]);
            }
        }
    }
}

// Alternativa simples: testa cada par de bolas uma unica vez.
void checkColisonAll()
{
    for(size_t i = 0; i < Balls.size();i++)
    {
        for(size_t j = i + 1; j < Balls.size();j++)
        {
            CheckColision(Balls[i],Balls[j]);
        }
    }
}

// Converte a posicao da tela em coordenadas de celula e registra o ID.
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

// Desenha a area de influencia do mouse e retorna sua velocidade aproximada.
Vector2 MoveBalls()
{
    if(MoveComMouse) DrawCircleLinesEx(GetMousePosition(), MouseRadius, 5, GRAY);

    Vector2 DeltaMouse = GetMouseDelta();
    Vector2 Vel = DeltaMouse/GetFrameTime();
    return Vel;
}

// Atualiza interacoes com o mouse, movimento, paredes e celulas da grade.
void UpdatePhysics(float dt)
{
    Vector2 MouseVel = {0,0};
    Vector2 MousePos = GetMousePosition();

    if(MoveComMouse) MouseVel = MoveBalls();
    if(AcumuleNoMouse) DrawCircleLinesEx(MousePos, MouseRadius, 5, DARKGRAY);        
    
    

    for(Ball& ball : Balls)
    {

        size_t index;

        float DistToMouse = Vector2DistanceSqr(ball.pos,MousePos);

        if(DistToMouse <= MouseRadius * MouseRadius && MoveComMouse)
        {
            ball.vel += MouseVel * dt;
        }

        if(DistToMouse <= MouseRadius * MouseRadius && AcumuleNoMouse)
        {
            
            Vector2 Distance = MousePos - ball.pos;

            ball.vel += Distance * dt * 15;
        }

        ball.acel.y=Gravity;

        ball.vel.x+=ball.acel.x * dt;
        ball.vel.y+=ball.acel.y * dt;

        ball.pos.x+=ball.vel.x * dt;
        ball.pos.y+=ball.vel.y * dt;

        if(ball.pos.x+ball.radius>=ScreenX-offsetX)
        {
            ball.pos.x=ScreenX-offsetX-ball.radius;
            ball.vel.x=ball.vel.x*-1;
        }
        if(ball.pos.x-ball.radius<=offsetX)
        {
            ball.pos.x=offsetX+ball.radius;
            ball.vel.x=ball.vel.x*-1;
        }

        if(ball.pos.y+ball.radius>=ScreenY-offsetY)
        {
            ball.pos.y=ScreenY-offsetY-ball.radius;
            ball.vel.y=(ball.vel.y*-1)*Fricton;
        }
        if(ball.pos.y-ball.radius<=offsetY)
        {
            ball.pos.y=offsetY+ball.radius;
            ball.vel.y=(ball.vel.y*-1)*Fricton;
        }

        index = &ball - &Balls[0];
        checkGridPos(ball, index);
    }

    // Escolhe entre a busca otimizada pela grade e o teste de todos os pares.
    if(Config == true)
    {
        for(size_t i=0; i<Balls.size();i++){ checkColisionGrid(i); }
    }else{
        checkColisonAll();
    }

}

// Esvazia as celulas antes de reconstruir a grade no proximo subpasso.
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

// Divide o tempo do quadro em passos menores para atualizar a simulacao.
void UpdatePhysicsSubSteps(float dt, int subSteps)
{
    float Subdt = dt/float(subSteps);
    
    //CleanBallGrid();
    //for (auto &ball : Balls) {size_t index = &ball - &Balls[0]; checkGridPos(ball, index);}
    for(int i = subSteps;i--;)
    {
        CleanBallGrid();
        UpdatePhysics(Subdt);
    }
}

// Desenha todas as bolas usando suas posicoes e cores.
void DrawCircleInScreen()
{
    for(const Ball& ball : Balls)
    {
        
        int azul = min(int(Vector2Length(ball.vel)),255);
        Color azulAgua = {0,0,255,255};
        azulAgua.g = azul;
        azulAgua.r = azul;
        DrawCircle(
            static_cast<int>(ball.pos.x),
            static_cast<int>(ball.pos.y),
            ball.radius,
            azulAgua
        );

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

    // Z limpa as bolas, X cria uma leva aleatoria e C alterna o metodo de colisao.
    if(IsKeyPressed(KEY_Z)) {Balls.clear(); ID=0;}
    if(IsKeyPressed(KEY_X)) CreateBalls(250,0);
    if(IsKeyPressed(KEY_C)) Config=!Config;

    MoveBalls();
    
}

// Inicializa a janela e executa atualizacao, entrada e desenho a cada quadro.
int main()
{
    InitWindow(ScreenX,ScreenY,"fisica bolistica");

    CreateBalls(Quant,0);
    
    while(!WindowShouldClose())
    {
        int FPS = GetFPS();
        float DT = GetFrameTime();
        UpdatePhysicsSubSteps(DT,5);
        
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