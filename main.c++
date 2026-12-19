#include <vector>
#include <cmath>
#include "raylib.h"
#include "raymath.h"

#define Quant 250

#define ScreenX 800
#define ScreenY 450

using namespace std;

// Margens da area onde as bolas podem se mover.
int offsetX = 50;
int offsetY = 10;

// Parametros fisicos e tamanho das celulas da grade.
const float Gravity = 100;
const float Floor = ScreenY-offsetY;
const float Fricton = 0.5;
const float GridTam = 20;

// Quantidade de celulas da grade nos eixos X e Y.
const int quantGridX = ceil((ScreenX-2*offsetX)/GridTam);
const int quantGridY = ceil((ScreenY-2*offsetY)/GridTam);

// true usa a grade para procurar colisores; false testa todos os pares.
bool Config = 1; //1 = usando Grid : 0 = teste todas 

bool CreateMode = 1; // 1 = criar Quant de bolas; 0 = criar ate 60 fps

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

// Balls guarda as bolas; BallGrid[y][x] guarda seus IDs por celula.
vector<Ball> Balls;
vector<vector<vector<size_t>>> BallGrid(quantGridY, vector<vector<size_t>>(quantGridX));

static size_t ID=0;

// Cria bolas aleatorias ou na posicao atual do mouse.
void CreateBalls(int quant, int createMouse)
{
    for(int i=0;i<=quant;i++)
    {
        float x;
        float y;
        float radius = GetRandomValue(5,10);//5;
        if(createMouse==1)
        {
            x = GetMouseX();
            y = GetMouseY();
        }else
        {
            x = GetRandomValue(offsetX,ScreenX-offsetX-radius);
            y = GetRandomValue(offsetY,Floor-radius); 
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
    float nx = dx / dist;
    float ny = dy / dist;

    // Diferenca relativa das velocidades.
    float dsx = obj1.vel.x - obj2.vel.x;
    float dsy = obj1.vel.y - obj2.vel.y;

    // Produto escalar usado para decidir o sentido do impulso.
    float dot = (dsx * nx) + (dsy * ny);
    
    if(dot>=0)
    {
        return;
    }
    
    float impulso = -(1.0f + Fricton) * dot;
    impulso /= 2.0f;

    obj1.vel.x += impulso * nx;
    obj1.vel.y += impulso * ny;

    obj2.vel.x -= impulso * nx;
    obj2.vel.y -= impulso * ny;
    
    if(dist < radius && dist > 0)
    {
        float overlap = radius - dist;
        obj1.pos.x += nx * overlap *0.5;
        obj1.pos.y += ny * overlap *0.5;

        obj2.pos.x -= nx * overlap *0.5;
        obj2.pos.y -= ny * overlap *0.5;
    }
    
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
    float dist = sqrt((dx)*(dx)+(dy)*(dy));
    float radius = obj1.radius+obj2.radius;

    if(dist<radius&&dist>0)
    {
        resolveColision(obj1,obj2,dx,dy,dist,radius);
    }
}


// Procura possiveis colisores na celula da bola e nas celulas vizinhas.
void checkColisionGrid(Ball& ball1)
{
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
            
            for(size_t i : encontrados)
            {
                Ball &ball2 = Balls[i];
                CheckColision(ball1,ball2);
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
void checkGridPos(Ball& ball)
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

    BallGrid[gridY][gridX].push_back(ball.ID);
}

// Atualiza movimento, limites da tela e posicao de cada bola na grade.
void UpdatePhysics(float dt)
{
    for(Ball& ball : Balls)
    {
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

        checkGridPos(ball);
    }

    // Escolhe entre a busca otimizada pela grade e o teste de todos os pares.
    if(Config == true)
    {
        for(Ball &obj : Balls){ checkColisionGrid(obj); }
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
        DrawCircle(
            static_cast<int>(ball.pos.x),
            static_cast<int>(ball.pos.y),
            ball.radius,
            ball.color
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
            DrawRectangleLines((i*GridTam)+offsetX,(j*GridTam)+offsetY,GridTam,GridTam,BLACK);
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
                BLACK
            );
        }
}

// Mostra informacoes da simulacao na tela.
void DrawScene(int FPS)
{
    DrawRectangle(0,static_cast<int>(Floor),ScreenX,ScreenY-static_cast<int>(Floor),DARKGRAY);
    DrawText(TextFormat("FPS: %i",FPS), 10,10,20, BLACK);
    DrawText(TextFormat("Objetos: %i",static_cast<int>(Balls.size())),110,10,20,BLACK);
    DrawText(TextFormat("Config: %s", Config==true ? "GRID" : "ALL"),10,30,20,BLACK);
    DrawText(TextFormat("CreateMode: %s", CreateMode==true ? "Quant" : "fps60"),150,30,20,BLACK);
}

// Opcionalmente cria uma bola quando a taxa de quadros passa de 60.
void CreateBall60(int FPS)
{
    if(FPS>62)
    {
        CreateBalls(1,0);
    }
}

// Controles visuais e de depuracao ligados a teclas do teclado.
void DebugRenders()
{
    // Estados persistentes usados para ligar e desligar visualizacoes.
    static bool showGrid = false;
    static bool showGridPosition = false;

    if(IsKeyPressed(KEY_ONE)) showGrid = !showGrid;
    if(IsKeyPressed(KEY_TWO)) CreateMode = !CreateMode;
    if(IsKeyPressed(KEY_THREE)) showGridPosition = !showGridPosition;

    if(showGrid) DrawGrid();
    if(showGridPosition) SHowGridPos;

    // Z limpa as bolas, X cria 250 bolas e C alterna o metodo de colisao.
    if(IsKeyPressed(KEY_Z)) {Balls.clear(); ID=0;}
    if(IsKeyPressed(KEY_X)) CreateBalls(250,0);
    if(IsKeyPressed(KEY_C)) Config=!Config;
    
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
        if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            CreateBalls(1,1);
        }

        BeginDrawing();
        ClearBackground(WHITE);
        DrawCircleInScreen();
        DrawScene(FPS);
        DebugRenders();
        //DrawText("teste1",ScreenX/2,ScreenY/2,30,BLACK);
        EndDrawing();   
    }
    CloseWindow();
    return 0;
}