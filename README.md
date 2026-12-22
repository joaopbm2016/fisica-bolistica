# Fisica Bolistica

Simulacao de bolas em C++ usando [raylib](https://www.raylib.com/). O programa combina gravidade, limites da janela, colisao entre bolas e uma grade espacial para comparar dois metodos de deteccao.

## Requisitos

O projeto esta configurado para Windows com MSYS2 UCRT64:

- `g++`
- `make`
- `pkg-config`
- raylib instalada no ambiente UCRT64

Verifique se os comandos e a biblioteca estao disponiveis:

```powershell
g++ --version
make --version
pkg-config --modversion raylib
```

## Compilar e executar

Abra o terminal MSYS2 UCRT64 na pasta do projeto e execute:

```bash
make
make run
```

O alvo `make` cria `wind.exe`; `make run` executa esse arquivo. Tambem e possivel compilar diretamente:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic $(pkg-config --cflags raylib) main.c++ -o wind.exe $(pkg-config --libs raylib)
./wind.exe
```

No PowerShell, o executavel pode ser iniciado com:

```powershell
.\wind.exe
```

Para compilar e executar a versao experimental de fluido, use:

```bash
make fluid
make run-fluid
```

Essa versao e independente: `main-fluid.c++` usa SPH para aproximar densidade, pressao e viscosidade, enquanto `main.c++` e o alvo padrao permanecem separados.
A versao SPH inicia com 500 particulas e limita a simulacao a 1000 para manter o custo controlado.

Se `make` ou `pkg-config` nao forem reconhecidos, use o terminal MSYS2 UCRT64 e confira se o pacote de desenvolvimento da raylib esta instalado nesse ambiente.

## Controles

- **Clique esquerdo:** cria bolas na posicao do mouse.
- **1:** mostra ou esconde as linhas da grade.
- **2:** alterna a criacao automatica por FPS. Quando ativa, uma leva e criada se o FPS passar de 62.
- **3:** mostra ou esconde as coordenadas da celula sobre cada bola, no formato `y;x`.
- **4:** alterna o efeito do movimento do mouse nas bolas proximas.
- **5:** alterna a atracao das bolas proximas em direcao ao mouse.
- **C:** alterna entre colisao por grade (`GRID`) e verificacao de todos os pares (`ALL`).
- **Z:** remove todas as bolas e reinicia o contador de IDs.
- **X:** cria uma leva de bolas em posicoes aleatorias.

A simulacao comeca com `Quant` definido como 900. `CreateBalls` usa `i < quant`, portanto o argumento define exatamente a quantidade criada.

No modo automatico, `CreateBall60` cria uma bola por quadro enquanto o FPS estiver acima de 62. `MaxBalls` esta definido como 1000, mas a verificacao atual dentro de `CreateBalls` depende de `CreateMode` e nao limita separadamente o modo automatico.

## Como o codigo esta organizado

- `Ball` guarda ID, posicao, velocidade, aceleracao, raio, cor e coordenadas da grade.
- `Balls` e o vetor principal com todas as bolas.
- `BallGrid[y][x]` guarda, em cada celula, indices de `Balls`.
- `checkGridPos` converte a posicao da tela em coordenadas da grade e registra o indice.
- `checkColisionGrid` procura candidatos na celula atual e nas oito vizinhas.
- `checkColisonAll` compara todos os pares sem usar a grade.
- `resolveColision` calcula a normal, corrige sobreposicao e aplica o impulso.
- `UpdatePhysics` atualiza mouse, movimento, limites da tela e posicao na grade.
- `UpdatePhysicsSubSteps` divide cada quadro em cinco subpassos.
- `CleanBallGrid` limpa todas as celulas antes de reconstruir a grade.
- `DebugRenders` controla desenhos e comandos de depuracao.


No modo `GRID`, a grade e limpa e reconstruida em cada subpasso. A busca atual encontra outra bola nas duas direcoes.

No modo `ALL`, todos os pares possiveis são testado

## Arquivos

- `main.c++`: codigo da simulacao.
- `main-fluid.c++`: versao experimental com dinamica SPH.
- `Makefile`: comandos de compilacao e execucao.
- `wind.exe`: executavel gerado pela compilacao.