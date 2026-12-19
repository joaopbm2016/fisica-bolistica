# Fisica Bolistica

Simulacao de bolas em C++ usando [raylib](https://www.raylib.com/). O projeto
combina gravidade, limites da tela, colisao entre bolas e uma grade espacial
para limitar quais pares precisam ser analisados.

## Requisitos no Windows

Este projeto foi preparado para o ambiente MSYS2 com o compilador UCRT64:

- `g++`
- `make`
- `pkg-config`
- raylib instalada no ambiente UCRT64

Confirme os programas:

```powershell
g++ --version
make --version
pkg-config --modversion raylib
```

## Compilar e executar

No terminal aberto na pasta do projeto:

```powershell
make
make run
```

O Makefile gera o executavel `wind.exe` e o executa. Tambem e possivel compilar
diretamente:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic main.c++ -o wind.exe -lraylib
.\wind.exe
```

Se `make` nao estiver disponivel no PowerShell, use os comandos `g++` e execute
`.\wind.exe` diretamente.

## Controles

- **Clique esquerdo:** cria uma bola na posicao do mouse.
- **1:** mostra ou esconde as linhas da grade.
- **2:** alterna entre criacao inicial em quantidade e criacao continua por FPS.
- **3:** mostra ou esconde as coordenadas `y;x` da grade em cada bola.
- **C:** alterna entre colisao pela grade e colisao entre todos os pares.
- **Z:** remove todas as bolas e reinicia o contador de IDs.
- **X:** cria 250 bolas em posicoes aleatorias.

A tela mostra o numero de bolas, o metodo de colisao ativo e o modo de criacao.

## Estrutura principal

- `Balls`: vetor que contem todas as bolas.
- `Ball`: classe com posicao, velocidade, aceleracao, raio, cor, ID e celula da grade.
- `BallGrid[y][x]`: vetor tridimensional usado como grade; cada celula guarda os IDs das bolas presentes nela.
- `UpdatePhysicsSubSteps`: divide o tempo de quadro em subpassos.
- `UpdatePhysics`: atualiza movimento, limites e posicao na grade.
- `checkGridPos`: transforma a posicao da tela em coordenadas de celula.
- `checkColisionGrid`: verifica colisoes nas celulas vizinhas.
- `checkColisonAll`: verifica todas as combinacoes de pares, usado como modo comparativo.
- `DebugRenders`: controla desenhos e comandos de depuracao por teclado.

## Metodo de colisao

No modo `GRID`, cada bola e registrada em `BallGrid[y][x]` e suas colisoes sao
procuradas apenas nas nove celulas ao redor. No modo `ALL`, todas as bolas sao
comparadas entre si por pares, sem utilizar a grade.

Os indices negativos ou maiores que a grade sao ignorados antes do acesso ao
vetor. A grade e limpa a cada subpasso e reconstruida depois da atualizacao das
posicoes.

## Arquivos

- `main.c++`: implementacao da simulacao.
- `Makefile`: compilacao e execucao no ambiente configurado.
- `wind.exe`: executavel gerado no Windows.
- `RELATORIO_PROJETO.txt`: descricao geral anterior do projeto.

## Diagnostico de compilacao

No MSYS2, use:

```powershell
pkg-config --cflags raylib
pkg-config --libs raylib
```

Se os arquivos da raylib nao forem encontrados, confira a instalacao no ambiente
UCRT64 e execute o terminal do MSYS2 UCRT64 antes de compilar.
