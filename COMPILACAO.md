# Resumo

O alvo padrão em todas as plataformas é o jogo (`apocaliptic_preview`). O
`main` do código base do laboratório continua compilável como alvo separado.
O jogo procura `data/` e os shaders (`src/preview_*.glsl`) ao lado do
executável ou dois níveis acima dele. Por isso ele roda direto de `bin/Debug`,
`bin/Release`, `bin/Linux` ou `bin/macOS`, de qualquer diretório atual, mas o
executável sozinho, sem essas pastas, não abre.

| Plataforma | Compilar o jogo | Compilar e executar o jogo | main do laboratório |
|---|---|---|---|
| Linux (Makefile) | `make` | `make run` | `make main` / `make run-main` |
| Linux/macOS (CMake) | `cmake -B build -S . && cmake --build build` | `cmake --build build --target run` | `cmake --build build --target run_main` |
| macOS (Makefile) | `make -f Makefile.macOS` | `make -f Makefile.macOS run` | `make -f Makefile.macOS run-main` |
| Windows (MSYS2 MinGW64) | `compilar.bat` | `compilar.bat run` | `cmake --build build-mingw-Debug --target main` |

O jogo também aceita `--self-test` (verificações automáticas, código de saída 0
quando tudo passa).

## Pacote portátil

Para levar o jogo para outra máquina (ou entregar), gere o pacote: uma pasta
`bin/pacote/ApocalipticKittens` com o executável, `data/` e os shaders, e um
`.zip` dela (`ApocalipticKittens-<Sistema>.zip`) ao lado.

| Plataforma | Comando |
|---|---|
| Windows | `compilar.bat pacote` (Release) |
| Linux (Makefile) | `make pacote` |
| macOS (Makefile) | `make -f Makefile.macOS pacote` |
| CMake (qualquer) | `cmake --build <pasta de build> --target pacote` |

No Windows o executável já inclui o runtime do MinGW; no Linux e no macOS a
máquina de destino precisa do GLFW/OpenGL instalados.

# Linux

Para compilar e executar este projeto no Linux, primeiro você precisa
instalar as bibliotecas necessárias (nos computadores dos laboratórios
do INF, estas bibliotecas já estão instaladas, então você pode pular
estes passos). Para tanto, execute o comando abaixo em um terminal.
Esse é normalmente suficiente em uma instalação de Linux Ubuntu:

```bash
sudo apt-get install build-essential make libx11-dev libxrandr-dev \
                     libxinerama-dev libxcursor-dev libxcb1-dev libxext-dev \
                     libxrender-dev libxfixes-dev libxau-dev libxdmcp-dev
```

Se você usa Linux Mint, talvez seja necessário instalar mais algumas bibliotecas:

```bash
sudo apt-get install libmesa-dev libxxf86vm-dev
```

Após a instalação das bibliotecas acima, você possui duas opções para compilação:

## Linux com CMake (melhor opção)

Abra um terminal, navegue até a pasta onde está este código fonte, e execute
o seguinte comando:

```bash
cmake --workflow --preset configure-build-run
```

isso é equivalente aos comandos:

```bash
cmake -B build -S .          # Cria e configura diretório de build
cmake --build build          # Faz a compilação
cmake --build build -- run   # Executa o código compilado
```

> [!TIP]
> Esta é a melhor opção, pois o CMake gera automaticamente uma
> configuração que reutiliza arquivos previamente compilados, e
> recompila somente os arquivos que foram modificados.

Também é possível remover todos arquivos compilados com:

```bash
cmake --build build -- clean # Remove arquivos compilados
cmake --build build -- run   # Re-compila e executa
```

## Linux com Makefile

Abra um terminal, navegue até a pasta onde está este código fonte, e execute
o comando "make" para compilar o jogo. Para executar o jogo, execute o
comando "make run". O main do laboratório é compilado com "make main" e
executado com "make run-main".

## Linux com VSCode

1) Instale o VSCode seguindo as instruções em https://code.visualstudio.com/ .

2) Instale as extensões "ms-vscode.cpptools" e "ms-vscode.cmake-tools"
no VSCode. Se você abrir o diretório deste projeto no VSCode,
automaticamente será sugerida a instalação destas extensões (pois
estão listadas no arquivo ".vscode/extensions.json").

3) Clique no botão de "Play" *NA BARRA INFERIOR* do VSCode para compilar
e executar o projeto. Na primeira compilação, a extensão do CMake para
o VSCode irá perguntar qual compilador você quer utilizar. Selecione
da lista o compilador que você deseja utilizar.

Veja mais instruções de uso do CMake no VSCode em:

https://github.com/microsoft/vscode-cmake-tools/blob/main/docs/README.md

# macOS
Para compilar e executar esse projeto no macOS, primeiro você precisa instalar o
HOMEBREW, um gerenciador de pacotes para facilitar a instação de bibliotecas. O
HOMEBREW pode ser instalado com o seguinte comando no terminal:

```zsh
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

Após a instalação do HOMEBREW, a biblioteca GLFW deve ser instalada. Isso pode
ser feito pelo terminal com o comando:

```zsh
brew install glfw
```

## macOS com Makefile
Abra um terminal, navegue até a pasta onde está este código fonte, e execute
o comando "make -f Makefile.macOS" para compilar o jogo. Para executar o jogo,
execute o comando "make -f Makefile.macOS run". O SDK é descoberto com
`xcrun --show-sdk-path`, então é preciso ter as Command Line Tools do Xcode
(`xcode-select --install`). O main do laboratório é compilado com
"make -f Makefile.macOS main" e executado com "make -f Makefile.macOS run-main".

## macOS com CMake
Com o GLFW do Homebrew instalado, os mesmos comandos do Linux funcionam:

```zsh
cmake -B build -S .
cmake --build build --target run
```

O executável fica em `bin/macOS`.

# Windows

## Windows com MSYS2 MinGW64 (compilar.bat)

Com o MSYS2 instalado em `C:\msys64` e o compilador do ambiente MINGW64
(`pacman -S mingw-w64-x86_64-gcc`), além do CMake no PATH, basta executar
`compilar.bat` (Debug), `compilar.bat release`, `compilar.bat run`
(compila e executa o jogo) ou `compilar.bat pacote` (Release + pacote
portátil). O executável fica em `bin\Debug` ou `bin\Release`.

## Windows com VSCode (Visual Studio Code)

1) Instale o VSCode seguindo as instruções em https://code.visualstudio.com/ .

2) Instale o compilador GCC no Windows seguindo as instruções em
https://code.visualstudio.com/docs/cpp/config-mingw#_installing-the-mingww64-toolchain .

Alternativamente, se você já possui o Code::Blocks instalado no seu PC
(versão que inclui o MinGW), você pode utilizar o GCC que vem com esta
instalação no passo 5.

3) Instale o CMake seguindo as instruções em https://cmake.org/download/ .
Alternativamente, você pode utilizar algum package manager do
Windows para fazer esta instalação, como https://chocolatey.org/ .

4) Instale as extensões "ms-vscode.cpptools" e "ms-vscode.cmake-tools"
no VSCode. Se você abrir o diretório deste projeto no VSCode,
automaticamente será sugerida a instalação destas extensões (pois
estão listadas no arquivo ".vscode/extensions.json").

5) Abra as configurações da extensão cmake-tools (Ctrl-Shift-P e
busque por "CMake: Open CMake Tools Extension Settings"), e adicione o
caminho de instalação do GCC na opção de configuração "additionalCompilerSearchDirs".

Por exemplo, se você quiser utilizar o compilador MinGW que vem junto
com o Code::Blocks, pode preencher o diretório como
"C:\Program Files\CodeBlocks\MinGW\bin" (verifique se este é o local
de instalação do seu Code::Blocks).

6) Clique no botão de "Play" na barra inferior do VSCode para compilar
e executar o projeto. Na primeira compilação, a extensão do CMake para
o VSCode irá perguntar qual compilador você quer utilizar. Selecione
da lista o compilador GCC que você instalou com o MSYS/MinGW.

Veja mais instruções de uso do CMake no VSCode em:

https://github.com/microsoft/vscode-cmake-tools/blob/main/docs/README.md

## Soluções de Problemas

Caso você tenha problemas de compilação no Windows com GCC, cuide para
extrair o código do laboratório em um caminho que não contenha espaços
no nome de algum diretório:

- Caminho OK: `C:\Users\JohnDoe\Documents\CGVis\Lab1`

- Caminho NÃO OK: `C:\Users\JohnDoe\Documents\Fundamentos de CG\Lab1`

Caso você tenha problemas em executar o código deste projeto, tente atualizar o
driver da sua placa de vídeo.
