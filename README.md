# Fisica Bolistica

Simulacao de bolas em C++ com [raylib](https://www.raylib.com/). O programa aplica gravidade, colisao com as paredes e colisao entre bolas. A deteccao pode usar uma grade espacial ou testar todos os pares.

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

A simulacao comeca com `Quant` definido como 250. A funcao `CreateBalls` usa um limite inclusivo (`i <= quant`), portanto cada chamada cria uma bola a mais que o argumento: a inicializacao e a tecla X criam 251 bolas; o clique do mouse e cada chamada do modo automatico criam duas. Isso descreve o comportamento atual do codigo.

## Como o codigo esta organizado

- `Ball` guarda ID, posicao, velocidade, aceleracao, raio, cor e coordenadas da grade.
- `Balls` e o vetor com todas as bolas.
- `BallGrid[y][x]` guarda, em cada celula, os indices das bolas que ocupam aquela regiao.
- `checkGridPos` converte a posicao da tela em coordenadas da grade e registra o indice.
- `checkColisionGrid` procura colisores na celula atual e nas oito vizinhas.
- `checkColisonAll` verifica todos os pares e serve como alternativa de comparacao.
- `UpdatePhysics` avanca a simulacao, aplica os limites da tela e atualiza as colisoes.
- `UpdatePhysicsSubSteps` divide cada quadro em cinco passos menores.
- `DebugRenders` trata os controles de teclado e as visualizacoes auxiliares.

A grade e limpa e reconstruida em cada subpasso. Coordenadas de celulas vizinhas fora dos limites sao ignoradas antes do acesso ao vetor.

## Arquivos

- `main.c++`: codigo da simulacao.
- `Makefile`: comandos de compilacao e execucao.
- `RELATORIO_PROJETO.txt`: relatorio de contexto do projeto.
- `wind.exe`: executavel gerado pela compilacao.