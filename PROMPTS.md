# Registro de prompts de IA — Apocaliptic Kittens

**Codigo gerado com assistencia de IA.** Ao incorporar estas alteracoes num
repositorio Git da disciplina, o commit correspondente deve iniciar por `IA: `,
conforme as regras do professor. Nao fazer um unico commit para simular um
historico de desenvolvimento incremental; o processo e as contribuicoes da dupla
precisam ser documentados fielmente.

As secoes seguem a ordem cronologica: a conversa de concepcao (que gerou os ZIPs
do V1 e da V2), a integracao do V1 no repositorio e as entregas seguintes.

## Conversa de concepção, V1 e V2 (ChatGPT, Henrique Knorst)

Ferramenta de IA utilizada: ChatGPT.

Registro exportado da conversa no ChatGPT em que o jogo foi concebido e em que foram
gerados o ZIP do protótipo V1 (`legacy/apocaliptic_kittens_prototipo_opengl.zip`)
e os ZIPs da V2 e da V2.1. Commits relacionados: `3fcfc34` (V1) e `6b04cae` (V2.1).

> **Finalidade:** registrar as solicitações feitas pelo usuário nesta conversa durante a concepção e a evolução do projeto *Apocaliptic Kittens*.
>
> **Escopo e transparência:** os textos entre aspas/blocos abaixo reproduzem os pedidos do usuário disponíveis no histórico desta conversa. Este documento **não** é uma transcrição dos prompts internos usados por ferramentas nem comprova, sozinho, quais trechos de código foram gerados por IA. Para cumprir as regras da disciplina, a dupla deve relacionar os prompts relevantes aos respectivos commits de código e acrescentar eventuais prompts enviados fora desta conversa.

### 1. Concepção e escopo do jogo

#### Prompt 01 — Ideia original

> Apocaliptic Kittens é um jogo de ação e sobrevivência 3D ambientado nas ruínas do Campus do Vale da UFRGS após um apocalipse provocado por Inteligências Artificiais. O jogador controla Teodora, uma gata laranja cuja missão é proteger as "Betinhas" (humanas sobreviventes) e aniquilar os "Chads" (homens de caráter duvidoso que odeiam gatos). O jogo estabelece que as ideias absurdas propagadas pelos Chads nas primeiras décadas dos anos 2000 foram o verdadeiro estopim para a revolta das máquinas.
>
> a ideia é ser um jogo estilo doom, no mapa que lembra o campus do vale ufrgs, a teodora é uma gata laranja, uma camera veria apenas as orelhinhas e parte da cabeça, a outra camera estamos definindo.
>
> graficos seria estilo doom/ps2, pra ser meio zoeira. tu pode me ajudar nisso?

#### Prompt 02 — Definição das câmeras e primeira arena

> Vamos seguir com Apocaliptic Kittens. Segunda câmera: terceira pessoa orbital mostrando Teodora inteira. Primeira arena: Instituto de Informática e arredores. Me ajuda a detalhar o protótipo de gameplay, a arquitetura OpenGL e o primeiro mapa, respeitando o SPEC.md e o enunciado.

#### Prompt 03 — Primeiro envio de repositório (posteriormente corrigido)

> esse o repo do professor

**Contexto:** o arquivo inicialmente enviado foi `Computacao-Grafica.zip`; o usuário informou em seguida que era o ZIP errado.

#### Prompt 04 — Correção do repositório de referência

> maqndei o zip errado, era esse

**Contexto:** arquivo correto enviado: `computer-graphics-project.zip`.

### 2. Especificação das mecânicas e requisitos gráficos

#### Prompt 05 — Bézier no drone, não no Chad

> chat, no specs tem este texto, vamos alterar pro chad nao usar isso, pode usar outra movimentação, e o drone usar bezier
>
> **Movimentação com curva Bézier cúbica:** O inimigo especial ("Heterotop da Computação") não andará em linha reta. A trajetória de sua patrulha pelo mapa será definida matematicamente por uma curva de Bézier cúbica suave no espaço.

#### Prompt 06 — Instanciamento de objetos

> quais seriam as instancias de objeto?

#### Prompt 07 — Fórmula para geração de personagens por fase

> qual a tua sugestao de calculo de spawns de chad, beta, drone por fase? lembrando que a missao da teo é salavr um numero de betinhas antes dos chads matarem elas

#### Prompt 08 — Texto para Google Docs

> manda um texto pra colar no google docs?

**Contexto:** pedido de organização do sistema de spawns, progressão de fases e lógica de resgate descritos no prompt anterior.

#### Prompt 09 — Somente o parágrafo dos cálculos

> só o paragrafo do calculo

#### Prompt 10 — Legenda das fórmulas

> manda a legenda desse calculos

#### Prompt 11 — Transformações aplicadas às instâncias

> chat, sobre os objetos, pq alguns só mudam de rotação e outros mudam de de rotação, escala, etc?

#### Prompt 12 — Revisão do requisito de delta time

> isso ta ok?
>
> **Animações baseadas no tempo:**
>
> Todas as taxas de translação e rotação da Teodora e das câmeras serão multiplicadas pelo fator *delta time*, garantindo que a movimentação do jogo ocorra sempre na mesma velocidade, independentemente dos quadros por segundo (FPS) do computador.

#### Prompt 13 — Solicitação de texto revisado sobre delta time

> manda o texto

**Contexto:** reformulação do requisito de animações baseadas no tempo, incluindo outros objetos móveis.

### 3. Inspeção e explicação da primeira versão

#### Prompt 14 — Explicar o protótipo inicial

> Chat, pode explicar o que foi feito nessa primeira versão?

#### Prompt 15 — Origem dos modelos 3D

> Esses modelos tu baixou ou criou?

#### Prompt 16 — Localizar o código de criação dos modelos

> Pode colocar aqui o trecho onde são criados?

### 4. Solicitações diretamente ligadas às versões em código

#### Prompt 17 — Redirecionar a identidade visual para DOOM

> Chat. O jogo precisa parecer doom 😅

**Contexto de implementação:** a resposta de planejamento estabeleceu FPS como câmera principal, orelhinhas e topo da cabeça na parte inferior, patas durante ataques, HUD retrô, cenário mais fechado e câmera orbital secundária.

#### Prompt 18 — Gerar a versão DOOM (V2)

> Vamos gerar essas versão então

**Contexto de implementação:** o pedido retoma o plano imediatamente anterior, referente à transformação do protótipo inicial em um jogo com apresentação e jogabilidade inspiradas em DOOM.

**Artefato associado na conversa:** `Apocaliptic_Kittens_V2_Doom_Prototype.zip`.

#### Prompt 19 — Corrigir a composição da câmera FPS

> Melhorou mto, mas não queremos ver a gata no centro, vamos ver apenas a visão da cabeça e orelhas, acima do avatar do hud… doom não aparece o personagem no centro da tela

**Contexto de implementação:** preservar o corpo completo da Teodora apenas na câmera em terceira pessoa; na FPS mostrar somente as orelhas e uma faixa discreta da cabeça acima do avatar no HUD, com patas durante ataques.

#### Prompt 20 — Aplicar a correção visual (V2.1)

> Pode fazer isso

**Contexto de implementação:** solicitação para executar a correção discutida no prompt 19, mantendo a câmera orbital com Teodora inteira.

**Artefatos associados na conversa:** `Apocaliptic_Kittens_V2_1_Doom_Prototype.zip` e `Apocaliptic_Kittens_V2_para_V2_1.patch`.

---

### Nota para o histórico do Git

Os prompts **18 e 20** estão diretamente associados, no histórico desta conversa, a pedidos de geração/alteração de versões de código. Os prompts **17 e 19** são indispensáveis para compreender o que esses pedidos curtos significavam. Os demais registram decisões e discussões de concepção, mecânicas e requisitos.

Conforme o enunciado da disciplina, commits com código gerado por IA devem começar com `IA:`, e os prompts utilizados devem acompanhar o histórico (por exemplo, neste arquivo, com referências aos commits correspondentes). O registro acima cobre apenas os pedidos acessíveis nesta conversa; deve ser complementado com qualquer solicitação adicional feita em outras ferramentas ou sessões.

> **Importante:** o enunciado restringe o uso de IA para redigir o `SPEC.md` e o `README.md` final. Este `PROMPTS.md` é um registro de interação com IA, não uma substituição desses documentos.

---

## Integração do V1 no repositório (2026-11-09) — commit `3fcfc34`

Ferramenta de IA utilizada: Claude Code, na pasta local do repositório.

O commit `3fcfc34` ("primeira versáo do jogo, somente preview") foi feito sem o
prefixo `IA:`, mas contém código gerado e alterado por IA: o protótipo do ZIP
gerado na conversa acima e as alterações desta sessão. O histórico não foi
reescrito; este registro documenta a origem.

Prompts do usuário (Henrique Knorst):
- `claude, pode integrar no codigo o zip que está no legacy?`
- `ja tem instalador sim..` (sobre o compilador C++ instalado via MSYS2)
- `cria um .bat que compila o codigo`
- duas capturas de tela do erro de DLLs do MinGW ausentes ao abrir o executável
- `ta com zero debounce no giro, entra um loop de virar o lado parecendo um flicker`

Partes criadas/alteradas por IA:
- `src/preview.cpp`, `src/preview_vertex.glsl`, `src/preview_fragment.glsl`, `data/cube.obj`: protótipo do ZIP integrado como o executável `apocaliptic_preview`, com caminhos `../../data/...` e `../../src/...` como no `main`;
- `src/preview.cpp`: correção do giro da gata na câmera fixa (A/D e S usavam a direção da câmera presa à gata, que girava de novo a cada quadro e causava o flicker);
- `CMakeLists.txt`: alvo `apocaliptic_preview` e runtime do MinGW linkado estaticamente (o `.exe` não depende mais de `libgcc_s_seh-1.dll` e `libstdc++-6.dll`);
- `compilar.bat`: script de compilação para Windows (Debug, `release` e `run`);
- `README.md` e `images/preview.png`: seção do protótipo e captura.

## Protótipo V2 — solicitações que o definiram (prompts 17 e 18 da conversa de concepção)

- "Chat. O jogo precisa parecer doom 😅"
- "Vamos gerar essas versão então"

Contexto explicitado na conversa anterior: manter o jogo Apocaliptic Kittens na
arena inspirada no Instituto de Informatica (UFRGS), com Teodora uma gata laranja,
primeira pessoa com orelhas e patas visiveis, camera secundaria em terceira pessoa
orbital, HUD no estilo Doom, corredores mais fechados, visual pixelado PS1/PS2,
Chads em patrulha/perseguicao, Betinhas resgataveis, e drone seguindo Bezier.

## Partes criadas/alteradas por IA nesta entrega

- `src/preview.cpp`: implementacao do FPS, gameplay, arena, entidades, camara e framebuffer.
- `src/overlay.cpp` e `include/overlay.h`: HUD e fonte pixelada procedural.
- `src/collisions.cpp` e `include/collisions.h`: AABB/circulo/deslizamento no mapa.
- `include/cg_math.h`: matrizes Model, View, Projection e rotacoes criadas manualmente.
- `assets/shaders/preview.frag`: iluminacao, nevoa e quantizacao de cores.
- `assets/textures/metal.png`: imagem procedural gerada por script Python.
- `CMakeLists.txt`: inclusao dos novos arquivos-fonte.
- `GUIA_EXECUCAO_V2.txt` e este registro de prompts: documentacao tecnica,
  nao o README final nem o SPEC.md da dupla.

## Exemplo de mensagem de commit (quando for verdadeiro)

`IA: prototipo FPS retro, HUD, cameras, colisoes e resgates`

Atenção: o README final e o SPEC.md devem respeitar as restricoes de autoria
explicitadas no enunciado e no template oficial da disciplina.


## Ajuste V2.1 — ponto de vista do DOOM (2026-11-11)

Prompt do usuario: "Melhorou mto, mas não queremos ver a gata no centro, vamos ver apenas a visão da cabeça e orelhas, acima do avatar do hud… doom não aparece o personagem no centro da tela" seguido de "Pode fazer isso".

Implementacao gerada por IA: em `src/preview.cpp`, o viewmodel FPS
foi isolado na funcao `drawFirstPersonCat()`. A silhueta anteriormente
exagerada foi substituida por duas orelhas pequenas e uma faixa do topo
da cabeca, todas sobre o retrato central TEO do HUD, sem ocupar a mira.
Os ataques ainda mostram a pata apenas durante a animacao. A camera
em terceira pessoa continua a renderizar o corpo inteiro.

Commit sugerido para essa alteracao, quando corresponder ao codigo aplicado:
`IA: reduzir viewmodel FPS para orelhas acima do retrato TEO`

## Integracao no repositorio (2026-11-25)

Prompt do usuario: "Avalia esse zip, vê o que ele mudou e atualiza o repo se já está mais doom anos 90".

Integracao feita por IA (Claude Code) na branch `doom-v2`, a partir da `knorst`:
- a V2.1 do ZIP foi trazida para a estrutura do repositorio, sem a pasta `assets/`:
  shaders em `src/preview_vertex.glsl` e `src/preview_fragment.glsl`, modelos e texturas
  em `data/`, caminhos `../../` como no `main` (executar de `bin/Debug`);
- `CMakeLists.txt`: `collisions.cpp` e `overlay.cpp` no alvo `apocaliptic_preview`;
- README, `data/FONTES.txt` e capturas em `images/preview_v2_*.png`;
- bibliotecas, GLAD, GLM, stb e tinyobj do ZIP conferidas: identicas as do repositorio;
- validado no Windows (MinGW64): compila sem avisos, `--self-test` OK e captura renderizada.

## Correcoes: Blinn-Phong, texturas e SPEC (2026-11-25)

Prompt do usuario: "depois disso vamos resolver teus achados, atualizando a spec conforme tua sugestão. Essas correções mantem na Knorst."

Gerado por IA (Claude Code), na `knorst`:
- `src/preview_fragment.glsl`: volta o termo especular do Blinn-Phong (half-vector,
  expoente 24), que a V2 tinha removido; mantidos nevoa e quantizacao;
- `src/preview_vertex.glsl`, `src/preview_fragment.glsl` e `src/preview.cpp`: nas caixas
  texturizadas o UV passa a ser a coordenada do objeto escalada pelo tamanho real da face,
  e o `tiles` vira repeticoes por metro. Antes, uma unica contagem por objeto esticava a
  imagem nas faces compridas (chao 23x73, paredes 72 m);
- `SPEC.md`: secoes de cameras (primeira pessoa livre + look-at orbital), transformacoes
  controladas pelo usuario (mouse + WASD) e funcionalidade extra (barra de status);
- capturas `images/preview_v2_*.png` refeitas.

## Ajuste de build macOS e remodelagem do personagem Chad em low-poly (2026-12-05)

Prompts do usuário (lauracgrippa):
- `vou mandar 2 fotos para você sugerir um novo chad em um chad.obj`
- `<2 imagens de referência anexadas: rosto masculino de traços marcantes e fisiculturista com regata preta e short branco>`
- `tem como voce me mostrar como ele ficaria?`
- `<conteúdo de src/preview.cpp no momento da escrita do prompt>`

Partes criadas/alteradas por IA:
- `scripts/gerar_chad_obj.py`: gerador procedural das malhas low-poly do Chad;
- `data/chad_skin.obj`, `data/chad_hair.obj`, `data/chad_tank.obj`, `data/chad_short.obj`: malhas `.obj` geradas;
- `src/preview.cpp`: carregamento e renderização das 4 malhas `.obj` do Chad;
- `Makefile.macOS`: ajustes para compilar o alvo `apocaliptic_preview` no macOS.

## Mecânica de fedor do Chad, detecção em 5m e miado sônico condicionado (2026-12-05)

Prompts do usuário (lauracgrippa):
- `leia o texto a seguir e me diga se você entendeu o que deve ser implementado: "FEDOR DO CHAD: O chad é fedorento. O fedor do chad deve aparecer como uma fumaça verde da cintura para cima do corpo e ultrapassa a altura do chad. O fedor do chad também é uma variável a ser considerada pelo jogo: e o gato detectar o cheiro ruim do chad, ele pode fazer o miado sônico para assustar o chad, ou seja, causar dano no chad. O fedor do chad pode ser captado pela Teodora num raio de 5 metros ou menos. Se a gata captar o fedor do chad, o miado sônico pode ser lançado. Se a gata captar o fedor do chad, deve ser imprimido na tela “fedor chad detectado”. Implemente o fedor no chad, a detecção do fedor pela gata Teodora, a ativação do miado sônico a partir da deteccão do fedor e o aparecimento do “fedor chad detectado” na tela quando o fedor for detectado."`
- `sim, mas faça um tópico de cada vez. implemente na ordem que você escreveu.`
- `faça o fedor mais realista. não use esferas. faça uma fumaça que se movimenta.`
- `está ainda muito quadrado. pode deixar a silhueta mais definida, como na imagem anexada. <imagem anexada>`
- `continue a implementação da fumaça.`
- `pode deixar a fumaça mais transparente antes?`
- `Tópico 2: Detecção do Fedor pela gata Teodora`
- `não estão aparecendo as implementações dos tópicos 2 e 3 ( Aparece a faixa verde FEDOR CHAD DETECTADO na tela; O indicador MIAU no rodapé muda de BLOQ para OK)`
- `nao funcionou`
- `<saída de script Python inspecionando struct Game, reset, miau, update, drawHUD e testes em src/preview.cpp para depuração>`
- `eu quero um script que crie uma branch separada para colocar todas as modificações feitas desde o último push que fiz (que foi direto na main)`
- `a mensagem tem que ser em inglês, como na outra que voce fez`
- `escreva texto para a pr dessa branch`

Partes alteradas por IA:
- `src/preview.cpp`: renderização da fumaça verde animada sobre o Chad, detecção de fedor num raio de 5 m (`fedorDetectado`), liberação do miado sônico (`miau`) condicionada à detecção, aviso `FEDOR CHAD DETECTADO` e indicador `MIAU` (`BLOQ`/`OK`) no HUD, e testes no `--self-test`;
- `src/preview_fragment.glsl`: suporte a transparência/efeito visual da fumaça.

## Randomização do início de partida e preservação de vidas na vitória (2026-12-05)

Ferramenta de IA utilizada: Antigravity (Claude Opus 5.5 / Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `agora vamos implementar "| 14 | Randomizar o início do jogo". me faça as perguntas necessárias para tornar todo início de jogo randomizado, mas que salva o último estado da gata em certos cenários. descreva esses cenarios.`
- Respostas às perguntas de definição:
  - Manter estado da gata apenas em: `A. Vitória → próxima partida`;
  - Estado mantido: `Vidas, Hidratação (quando existir)`;
  - Itens randomizados em todo início: `Posições das Betinhas, Posições e rotas de patrulha dos Chads, Ponto de partida do drone na Bézier` (Teodora mantém posição inicial fixa);
  - Geração: `Semente aleatória a cada partida, com opção --seed N para reproduzir/testar`;
  - Restrições de spawn: `Fora de paredes + distâncias mínimas (Chad longe da gata e das Betinhas)`.
- `em todos os cenários Betinhas, Chads e suas rotas de patrulha, posição do drone na curva devem mudar de posição.`
- `agora todas as modificações realizadas devem ser testadas`

Partes alteradas por IA em `src/preview.cpp`:
- `Game`: gerador `std::mt19937` com semente aleatória ou `--seed N`, função `randomSpawn(...)`, `reset(bool carryCat)` preservando vidas e incrementando `round` apenas após vitória (`R PROXIMA`), e garantia de deslocamento mínimo em relação ao layout anterior para Betinhas, Chads e drone em todos os reinícios;
- `--self-test`: novos testes para 200 sementes, reprodutibilidade, manutenção de vidas e 300 reinícios consecutivos.

## Comentários FONTE e documentação de licenças de assets (2026-12-05)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `começar por P0, item 1.` → `1. Opção A / 2. sim / 3. sim` (seguir para P0, item 2: comentários `FONTE` em maiúsculo no código e licenças em `data/FONTES.txt`)
- `1. Crie um commit separado IA: add FONTE attribution comments and asset licenses (já registrando o prompt em PROMPTS.md) numa branch separada a partir da main`

Partes alteradas por IA:
- `src/preview.cpp`, `include/cg_math.h`, `src/collisions.cpp`, `src/overlay.cpp`, `src/preview_fragment.glsl`, `CMakeLists.txt`: adição de comentários `FONTE` em maiúsculo identificando o código-base de INF01047 (INF/UFRGS), bibliotecas e formulações matemáticas utilizadas;
- `data/FONTES.txt`: documentação completa de fontes e licenças (CC0 da Poly Haven, material da disciplina e assets originais gerados por scripts).

## Centralização de colisões, colisões sólidas, escala da Teodora, visão do drone, HUD de hidratação e correções visuais (2026-12-05)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `2. sim` (implementar os itens P1 #8 a #13: centralizar todos os testes de intersecção em `src/collisions.cpp`, colisões sólidas Teodora × Chad/Betinha + dano por contato, transformação de escala da Teodora, visão/dano do Drone + orientação pela tangente da Bézier, barra de hidratação no HUD e correção de paredes invisíveis + colisão da câmera orbital)

Partes alteradas por IA:
- `include/collisions.h` e `src/collisions.cpp`: centralização dos testes círculo × AABB, círculo × círculo com resolução sólida, esfera × esfera, setor angular (patada), segmento × AABB (método slab), linha de visão do drone (`droneSeesTarget`) e recuo da câmera orbital (`clampCameraToWalls`);
- `src/preview.cpp`: uso de `collisions.cpp` em todos os testes de intersecção, colisões sólidas com dano por contato e invulnerabilidade breve, transformação de escala animada (`cg::scale`) na Teodora em dano e interações, orientação do drone pela derivada $B'(u)\cdot du/dt$ da Bézier + marcador de varredura no chão + alerta/dano ao avistar a gata, barra de hidratação `AGUA` e fase dinâmica no HUD, paredes de fundo e frente (`z = -30.85` e `z = +12.85`) desenhadas, recuo da câmera orbital contra paredes e novos testes no `--self-test`.

## Revisão e integração das PRs #6 e #7 na `knorst` (2026-12-06)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (Henrique Knorst):
- `checa os dois PR que a laura abriu e traz pra ca o que o que faz sentido`
- `pode dar push, corrige as PR e fecha elas`
- `atualiza o remote e abre a PR da knorst pra main, anota no arquivo de prompts tb`
- `esse é o commit sem prompt: "Resta apenas confirmar com o Henrique se 3fcfc34 (V1) usou IA e adicionar o prompt dele em PROMPTS.md." pergunta dela, sabe?`
- `aqui, pode colocar eles no arquivo e atualiza o pr` (com o registro exportado da conversa de concepção)

Feito por IA:
- revisão das PRs #6 (comentários `FONTE` e licenças) e #7 (colisões centralizadas, colisões sólidas, escala, visão do drone, hidratação, paredes e câmera) contra o `SPEC.md`; as duas foram aceitas;
- `knorst` atualizada com a `main` e as duas PRs aplicadas por cherry-pick, com a autoria da Laura mantida;
- conflitos com a PR #4 (início aleatório) resolvidos em `src/preview.cpp`: `Game::reset(bool carryCat)` passa a incluir `rescueGoal`, `contactInvuln` e `hydration`, e a hidratação é preservada na vitória e volta a 100 no reinício completo, como decidido na PR #4;
- `--self-test`: testes das duas PRs mantidos (os da PR #7 renumerados para os códigos 58–64) e novo teste da hidratação entre fases (65–66);
- este registro: as entradas das PRs #6 e #7, misturadas na resolução de conflito, foram separadas de novo;
- PRs #6 e #7 comentadas e fechadas, remoto atualizado para `lauracgrippa/apocaliptic-kittens` e PR da `knorst` para a `main` aberta;
- validado no Windows (MinGW64): build limpo, `--self-test` OK e captura renderizada;
- origem do V1 (`3fcfc34`) confirmada pelo histórico da sessão do Claude Code de 2026-11-09; incluídos neste arquivo o registro da conversa de concepção e a entrada da integração do V1.

## P1, item 6: leitura de normais (vn) e UVs (vt) dos .obj (2026-12-06)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (Henrique Knorst):
- `atualiza a knorst com a main e vsamos seguir com a p1`
- `fechei, pode seguir` (o executável estava aberto e bloqueava o link)

Partes alteradas por IA em `src/preview.cpp`:
- `loadObjVertices(...)`: leitura do `.obj` separada do OpenGL. Usa a normal `vn` de cada vértice quando o arquivo a traz (sombreamento suave onde a malha foi modelada assim) e a normal da face só como alternativa (sombreamento facetado); usa a coordenada `vt` quando presente e, na falta dela, projeção planar pelo eixo dominante da normal da face;
- `Mesh::load`: passa a usar `loadObjVertices`;
- `--self-test`: testes 67–74 (normais suaves do `sphere.obj`, normais de face do `cube.obj`, `vn`/`vt` do `chad_skin.obj`).

## P1, itens 5 e 7: malhas CC0 texturizadas e textura em todos os objetos (2026-12-06)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (Henrique Knorst), em respostas às perguntas da IA:
- P1 é do Henrique; malhas baixadas de repositórios CC0 (como prometido no `SPEC.md`), não geradas por script;
- modelos escolhidos entre as opções apresentadas: Teodora = "Cat" (Quaternius); Betinhas = "Woman Casual", "Woman in Dress" e "Animated Woman" (Quaternius); Drone = "Robot Enemy Flying" (Quaternius); Churu = "Sausage" (Kenney).

Partes criadas/alteradas por IA:
- `scripts/converter_glb_obj.py`: conversor GLB → OBJ/MTL/PNG em Python puro (pose de repouso do esqueleto por skinning, escala em metros, frente para −Z, origem nos pés, exportação da textura embutida, troca de cores do atlas e geração de atlas de cores para modelos só com cores de material);
- `data/teodora.*`, `data/betinha_casual.*`, `data/betinha_vestido.*`, `data/betinha_loira.*`, `data/drone.*`, `data/churu.*`: modelos convertidos; `data/FONTES.txt` com fonte, autor e licença de cada um;
- `scripts/gerar_textura_detalhe.py` e `data/detalhe.png`: textura procedural usada como padrão nos objetos sem imagem própria;
- `src/preview.cpp`: Teodora, Betinhas (modelo diferente por Betinha e direção sorteada) e Drone desenhados com as malhas e texturas novas; texturas-atlas carregadas sem mipmap; `Render::draw` sempre aplica uma textura 2D (a própria, o atlas ou `detalhe.png` projetada por metro, sem esticar); opções `--orbit` e `--perto` para capturas de tela; testes 75–78 no `--self-test`;
- `src/preview_fragment.glsl`: o mosqueado procedural calculado no shader foi trocado pela amostragem da textura em todos os objetos.

## Registro completo dos prompts da sessão de revisão, auditoria P0 e ajustes de SPEC/Git (2026-12-05 a 2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `Leia abaixo o enunciado do trabalho que estamos implementando em apocaliptic-kittens e leia pending-items. Agora, faça uma análise como um professor de computação gráfica faria: o que eu devo priorizar na implementação desse trabalho? Revisite a lista de pending-items, adicione outras pendencias e reordene a lista para que eu saiba o que fazer a partir de agora.. <enunciado completo do trabalho final de INF01047>`
- `começar por P0, item 1.`
- `todos foram feitos com IA.`
- `onde vejo sessoes passadas?`
- `sim`
- `<envio dos prompts completos dos commits ee907df e 77d65b4 + 2 imagens de referência do Chad>`
- `1. Opção A / 2. sim / 3. sim`
- `Faça os seguintes comandos: git add PROMPTS.md && git commit --amend -m "IA: adjust the macOS build and remodel the character Chad in low-poly" && git push --force-with-lease origin main`
- `1. Crie um commit separado IA: add FONTE attribution comments and asset licenses (já registrando o prompt em PROMPTS.md) numa branch separada a partir da main / 2. sim`
- `o que eu devo preencher manualmente no P0?`
- `Preencha você os 3 itens de Descrição: * image1.jpg: doom aesthetic: Raw pixel/sprite grit and abstract level geometry plus High-Contrast Color Palettes * image2.jpg: dashboard with Doomguy's reactive face and chunky red block numerals describing ammo, health, and armor * image3.jpg: First-Person Perspective (FPP), where you look directly through the character's eyes in the center of the screen`
- `ja botei as imagens. confira se voce tem acesso. abra branch e pr para isso também.`
- `salve todos os prompts dessa sessão em PROMPTS.md`

Ações realizadas com auxílio de IA nesta sessão:
- Reorganização e priorização de `knowledge-storage/pending-items.md` (P0 a P4) frente à planilha de avaliação de INF01047;
- Auditoria do histórico Git, regularização dos prefixos `IA:` e registro de prompts em `PROMPTS.md` (`main`, `feat/random-start`, `chore/fonte-attributions`, `feat/p1-collisions-and-mechanics`);
- Adição de comentários `FONTE` e licenças em `data/FONTES.txt` (branch `chore/fonte-attributions`);
- Inserção literal das 3 descrições fornecidas pelo usuário e ajuste dos links `.png` em `SPEC.md` na branch `docs/spec-images` (commit `b80acfe`).

## P2, itens 14 (vidas) e 15 (Churus): teto de 9 vidas e coletáveis Churu (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompt do usuário (lauracgrippa):
- `Implementar 14 do P2. Comece pela vida: - contador de vidas (máximo 9): sofre dano de chad e drones. se o contador tiver valor maior que 9, ele permanece 9, e os danos devem ser calculados a partir do valor 9 tambem (life = sdt::min(9, life+1). por exemplo, se a gata encostar em um churu e tiver 9 vidas, ela continua tendo 9 vidas. - churu: coletado pela gata teodora, que ganha uma vida a mais. por exemplo, se teodora encostar em um churu e tiver 8 vidas, ela passa a ter 9 vidas. o numero máximo de churus no mapa é o número de betinhas presentes no mapa no momento do jogo. no HUD, a vida da gata teodora deve aparecer assim: - valor inicial: 9 - valor máximo: 9 - maneira de ser recuperada: churu (incremento de 1 na vida, life++) - maneira de sofrer dano: ataque do chad (decremento de 1 na vida, life--) e desidratação (a hidratação/desidratação vai ser implementada no próximo prompt.`

Partes alteradas por IA em `src/preview.cpp`:
- `Game::MAX_LIFE = 9`, `healCat(int)` (`life = std::min(9, std::max(0, life) + amount)`), `damageCat()` (sempre calcula dano a partir de `std::min(9, life) - 1`, garantindo teto estrito em 9), e preservação clamped em `reset(bool carryCat)`;
- `struct Churu`: renderização da malha texturizada `data/churu.obj`/`data/churu.png` (CC0, já registrada em `data/FONTES.txt`) com rotação contínua em Y baseada em $\Delta t$ e flutuação suave;
- Spawn aleatório de Churus fora das paredes igual ao número de Betinhas vivas no mapa, invariante `enforceChuruLimit()` após resgate ou morte de Betinha para que `activeChurus() <= activeBetas()` em qualquer instante, e coleta por contato via `circlesIntersectXZ` (`src/collisions.cpp`);
- HUD atualizado mostrando `VIDAS` no formato `X/9` e aviso `CHURU! +1 VIDA` na coleta;
- `--self-test`: novos testes 79–87 validando vida inicial 9, spawn fora de paredes em 200 seeds, rotação por `dt`, teto em 9 na coleta e no dano a partir de valores > 9, cura de 8 → 9 e teto dinâmico de Churus conforme Betinhas presentes no mapa.

## P2, itens 14 (hidratação) e 16 (poças d'água): poças, dreno e consequência de desidratação (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompt do usuário (lauracgrippa):
- `Continue na hidratação: * valor tipo float, vai de 0 a 100% * também está presente no rodápe (HUD), ao lado de "vidas", mantendo o estilo do HUD atual no HUD, a hidrataçao da gata teodora deve aparecer assim: * valor inicial: 100% * valor maximo: 100% * valor deve ser arredondado para parecer um inteiro no HUD. por exemplo, se a hidrataçao estiver em 34,2%, no HUD ela aparece com 34% * maneira de ser recuperada: poça d'agua no chão do cenario. ao passar sobre uma poça, a gata teodora bebe e recupera a hidrataçao (enche gradualmente, 20% por segundo, enquanto estiver sobre a poça, até chegar em 100%) * maneira de sofrer dano: a hidrataçao cai com o tempo. se a gata estiver andando, cai 1,5% por segundo. se a gata estiver correndo, cai 3,0%. * consequencia da hidratacao == 0%: enquanto hydration == 0%, a Teodora perde a habilidade de correr (Shift fica bloqueado por cansaço) e sofre -1 vida a cada 8 segundos até beber água (essa ideia foi dada pelo gemini, e ele disse que "assim a hidratação tem peso real no gameplay sem exigir mecânicas complexas")`

Partes alteradas por IA em `src/preview.cpp`:
- `struct Puddle`: 3 poças d'água texturizadas no chão do corredor com anel animado, sorteadas fora das paredes por zona e renovadas a cada reinício;
- Mecânica de hidratação (`float hydration` em `[0, 100]`): dreno de `0,5%/s` parada, `1,5%/s` andando e `3,0%/s` correndo; recuperação gradual de `+20%/s` até `100%` enquanto Teodora estiver sobre uma poça (teste `circlesIntersectXZ` em `src/collisions.cpp`), com partículas azuis de água;
- Consequência de desidratação (`hydration == 0%`): bloqueio da corrida (`Shift`) por cansaço e perda de `-1` vida a cada `8 s` (`damageCat(true)`) até beber água;
- HUD: exibição de `AGUA` arredondada com `std::round` para inteiro (`0%`–`100%`) + barra colorida ao lado de `VIDAS`, e avisos `BEBENDO AGUA...` e `DESIDRATADA! BEBA AGUA!`;
- `--self-test`: novos testes 88–97 validando spawns das poças em 200 seeds, taxas de dreno (1,5%/s e 3,0%/s), recarga (+20%/s limitada a 100%), bloqueio do sprint em 0%, dano de -1 vida exatamente após 8 s e desbloqueio ao beber água.
- Ajuste visual (prompt: `As poças devem ter tamanho variável e cor um pouco mais transparente da cor azul opaca atual.`): raio das poças sorteado em `[0,75 m, 1,75 m]` respeitando paredes; suporte a `uAlpha` no fragment shader (`src/preview_fragment.glsl`) com alpha blending (`0,46` no disco principal e `0,30` no anel interno) em `Puddle::draw`.
- Orçamento de área das poças (prompts: `As poças devem ocorrer em menor quantidade no mapa, ou seja, ocupar um valor máximo na área do mapa. Você poderia sugerir um cálculo para isso?` → `1,5%`): função `walkableMapArea(walls)` e teto `MAX_PUDDLE_AREA_FRAC = 0.015f` (`1,5%` da área caminhável, $\approx 12\text{ m}^2$), gerando poças com raio variável em `[0,65 m, 1,55 m]` respeitando $\sum \pi r_i^2 \le 0{,}015 \cdot A_{\text{mapa}}$ e validado em 200 seeds no `--self-test`.

## P2, item 17 (Aura Chad): unhas afiadas expostas e modo de ataque (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `Agora, analise se a aura chad implementada está de acordo com a descrição de SPEC.md.`
- `patada é sempre clicavel`

Partes alteradas por IA em `src/preview.cpp`:
- `drawFirstPersonCat`: quando Teodora entra no raio de 5 m da Aura Chad (`fedorDetectado`), expõe as duas patas laterais em prontidão acima do HUD com 3 unhas/garras brancas triangulares afiadas (sem bloquear a mira), além de desenhar garras afiadas durante o golpe da patada (`attackVisual > 0`);
- `drawHUD`: retrato central da Teodora muda para expressão de ataque (olhos ferozes, sobrancelhas cerradas e indicador `GARRAS`) e exibe a faixa `MODO ATAQUE: GARRAS EXPOSTAS` abaixo de `FEDOR CHAD DETECTADO`;
- `--self-test`: adicionado teste garantindo que a patada (`pawAttack`) permanece sempre clicável mesmo fora da aura (`!fedorDetectado`), enquanto o miado sônico continua condicionado à Aura Chad.
- Visualização da Aura Chad (prompt: `A aura deve aparecer de alguma forma. Vamos evidenciar a aura chad. A aura chad deve ser representada por um circulo que fica perpendicular ao eixo do chad, na altura da cintura. Deve ser quase transparente, e deve ter efeito visual de um radar, cuja onda nasce no eixo do chad e termina 5 metros desse mesmo eixo. Utilize a imagem anexada para entender como a aura deve parecer.` + imagem de referência): modo `uSmoke == 2` em `src/preview_fragment.glsl` e `Render::auraRadar` em `src/preview.cpp` desenhando um disco horizontal quase transparente a `y = 1,02 m` (cintura do Chad), raio exato de `5,0 m`, com 5 ondas concêntricas verdes expandindo do eixo até a borda de 5 m no passe translúcido (`Game::drawTranslucent`).

## P2, item 19 (Sistema de fases progressivas R(F), B(F), C(F), Cmax(F) e 1→2 drones) (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompt do usuário (lauracgrippa):
- `sim` (seguir para P2 #19 — sistema de fases progressivas conforme as fórmulas do `SPEC.md`)

Partes alteradas por IA em `src/preview.cpp`:
- Funções exatas do `SPEC.md`: `phaseRescueGoal(F) = min(2 + floor(F/2), 5)`, `phaseTotalBetas(F) = R(F) + 1`, `phaseTotalChads(F) = 3 + 2(F - 1)`, `phaseMaxActiveChads(F) = min(2 + floor((F - 1)/2), 5)` e `phaseDroneCount(F) = (F >= 4 ? 2 : 1)`;
- Suporte a múltiplos drones (`std::vector<Drone> drones`): 1 drone nas fases 1–3 e 2 drones em curvas de Bézier cúbicas distintas a partir da fase 4;
- Geração controlada de reforços de Chads (`spawnChad`, `chadSpawnTimer = 3,5 s`) respeitando `Cmax(F)`, `C(F)` e distâncias mínimas em relação à Teodora, Betinhas e demais Chads;
- HUD atualizado com contador total de Chads restantes da fase (`remainingChads()`), mensagem inicial dinâmica (`FASE X: SALVE Y BETINHAS!`) e alerta de detecção para qualquer drone ativo (`anyDroneSpotting()`);
- Nova flag `--phase N` na linha de comando para iniciar diretamente em qualquer fase (útil para testes e demonstração da fase 4 com 2 drones);
- `--self-test`: novos testes 98–105 validando todas as fórmulas de `F = 1` a `F = 7`, avanço até a fase 4 com 2 drones e spawn controlado de reforço de Chads.

## P2, item 18 (Redpill dos Chads e resgate de Betinha por contato + E) (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `pronto para abrir o PR e seguir para o próximo item do P2`
- Respostas às decisões de design:
  - Resgate da Betinha (`Teodora × Betinha`): `Resgata ao encostar fisicamente OU apertando E de perto (< 1,9 m)`
  - Dano do Chad na Betinha (`Chad × Betinha`): `Manter 3 HP com alerta 'BETINHA SOB ATAQUE!' (mais justo no gameplay)`

Partes alteradas por IA em `src/preview.cpp`:
- `struct Redpill`: projétil 3D em formato de cápsula vermelha/branca giratória lançada pelo Chad contra a Teodora quando dentro do alcance (`1,6 m` a `9,5 m`, cooldown `2,8 s`);
- Colisões da Redpill conforme o `SPEC.md`: atravessa paredes sem colidir (`Redpill × paredes`), e ao atingir Teodora (teste `spheresIntersect` em `src/collisions.cpp`) causa `-1` vida (`damageCat`), partículas vermelhas e desaparece;
- `Teodora × Betinha`: contato físico na colisão sólida (`resolveCircleCircleXZ`) resgata imediatamente a Betinha sem entrar nela (atualizando `enforceChuruLimit()`), mantendo também a tecla `E` funcionando de perto (`E / ENCOSTE  RESGATAR` no HUD);
- `--self-test`: novos testes 106–109 validando resgate por contato físico, disparo de Redpill pelo Chad, passagem livre da Redpill através de parede/barricada e dano de `-1` vida ao atingir Teodora.

## Registro de testes, resolução de conflitos (PRs #12/#13) e levantamento de pendências de playtest (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `atualize as duas branches restantes`
- `primeiro, rode o jogo considerando essas modificações`
- `resolva o conflito de https://github.com/lauracgrippa/apocaliptic-kittens/pull/12`
- `sincronizar repo local com o repo remoto`
- `primeiro, vamos adicionar no pending-items alguns itens que eu percebi ao jogar. Me explique cada tópico abaixo para eu julgar se você entendeu o que eu relatei em cada um. Os Betinhas são atacados muito rapidamente pelos Chads. Os chads têm que ir aparecendo paulatinamente no mapa, como uma surpresa (igual ao doom). Eles podem estar escondidos atrás de elementos dos mapas (exemplo: estar escondido atrás de um pilar). Melhorar os movimentos das figuras humanas (chads e betinhas): faça-os caminhar ao invés de deslizar. Gata consegue cruzar os bancos. Aumentar o mapa. Modelar uma parte do instituto de Informática no Campus do Vale. Sombra do drone muito opaca. Deixar mais transparente o preenchimento da sombra.`
- `entendeu. pode atualizar o pending-items.md e registrar essa parte da conversa em PROMPTS.md`

Ações realizadas com auxílio de IA:
- Resolução dos conflitos de merge de `origin/main` nas branches `feat/progressive-phases` (PR #13) e `feat/redpill-and-betinha-contact` (PR #12), com validação completa de compilação macOS e `--self-test` (109/109 testes);
- Sincronização da branch local `main` com `origin/main` (`7c01d0f`);
- Análise técnica no código (`src/preview.cpp` e `src/collisions.cpp`) das 6 observações de playtest relatadas pela usuária e registro no backlog interno (`pending-items.md`, itens #31–#35 e atualização do item #26).

## P2, item 20 (Máquina de estados explícita dos Chads: PATRULHA, PERSEGUICAO, ATAQUE + múltiplos waypoints + desvio de obstáculos) (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompt do usuário (lauracgrippa):
- `agora, continuar com o ponto 20 do P2`

Partes alteradas por IA em `src/preview.cpp`:
- `enum class ChadState { PATRULHA, PERSEGUICAO, ATAQUE }` com transições explícitas, histerese de percepção (`BETA_DETECT_RANGE`/`BETA_LOSE_RANGE`, `CAT_DETECT_RANGE`/`CAT_LOSE_RANGE`) e retomada suave da patrulha pelo waypoint mais próximo ao perder o alvo;
- Patrulha multi-waypoint (`std::vector<glm::vec3> waypoints`): cada Chad gerado em `spawnChad` recebe um circuito fechado com 4 pontos caminháveis fora das paredes, percorrendo-os em ciclo em `PATRULHA`;
- Desvio explícito de obstáculos (`moveChadToward`): quando o progresso na direção do objetivo é bloqueado por barricada/pilar, escolhe a direção tangente livre (preferindo contornar pelo centro do corredor) e mantém o contorno até o caminho à frente desobstruir;
- Indicador visual do estado da FSM no orbe sobre o Chad (`PATRULHA` âmbar, `PERSEGUICAO` vermelho vivo, `ATAQUE` magenta-vermelho pulsante);
- `--self-test`: novos testes 110–115 validando estado inicial `PATRULHA` com ≥3 waypoints válidos, ciclo completo de múltiplos waypoints, transições `PATRULHA -> PERSEGUICAO -> ATAQUE -> PATRULHA` e desvio ativo de barricada sem travamento.

## P2, itens 31, 32 e 33 (Colisão dos bancos/caixas, sombra translúcida do drone e balanceamento Chad × Betinha) (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- Seleção de `Ajustes rápidos de playtest (#31 colisão dos bancos + #32 sombra do drone transparente + #33 balancear ataque nas Betinhas)` baseada nos relatos anteriores de playtest (`Gata consegue cruzar os bancos`, `Sombra do drone muito opaca. Deixar mais transparente o preenchimento da sombra`, `Os Betinhas são atacados muito rapidamente pelos Chads`).

Partes alteradas por IA em `src/preview.cpp`:
- **#31 (Colisões de móveis e objetos de chão):** ampliado o AABB dos bancos de madeira (`x = ±4,5, z = -2,1`) em `makeWalls()` para `{x - 0,90, x + 0,90, -2,42, -1,78}` cobrindo todo o assento/encosto, e adicionados AABBs sólidos para as 4 caixas laterais no chão (`x = ±8,0, z = -12,0 / -23,5`);
- **#32 (Sombra/marcador translúcido do drone):** movida a projeção de vigilância do chão de `Drone::draw` para `Drone::drawShadow` no passe translúcido (`Game::drawTranslucent`) com `GL_BLEND`, `glDepthMask(GL_FALSE)` e `uAlpha` reduzido (`0,18` em patrulha / `0,28` ao avistar Teodora), deixando o piso e as poças visíveis por baixo;
- **#33 (Balanceamento Chad × Betinha):** em `spawnChad`, aumento da distância mínima de spawn dos Chads em relação às Betinhas (priorizando `≥ 7,5 m`, fallback `5,5 m`), carência inicial elevada para `6,5 s`, exigência de linha de visão (`hasLineOfSightXZ`) na detecção inicial de Betinhas com alcance reduzido (`6,8 m` / perda em `8,5 m`), maior prioridade da Teodora para atrair o Chad para longe das Betinhas (`1,15×`) e intervalo de ataque contra Betinhas ampliado para `3,2 s`;
- `--self-test`: novos testes 116–119 validando colisão sólida nos bancos e caixas laterais, distância de spawn `≥ 5,0 m` entre Chads e Betinhas em 100 seeds, bloqueio de aggro através de barricada sem linha de visão e intervalo de ataque `≥ 3,0 s` contra Betinhas.

## Correção de near-plane clipping na câmera FPS (visão atrás de paredes/obstáculos) (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `A gata não consegue ultrapassar os obstáculos (o que está correto), mas o que ela vê no momento em que ela colide com o obstáculo já é a visão atrás além do obstáculo. Por exemplo, se a gata bate numa parede, ela já consegue ver o que está atrás da parede. Você entendeu o que eu quis dizer? Se sim, me dê outro exemplo semelhante ao exemplo que dei.`
- `sincronize com o remoto, e aí sim abra uma nova branch para esse fix.`

Partes alteradas por IA em `src/preview.cpp`:
- Adicionada função `computeFpsCamera(catPos, yaw, walls)` reduzindo o deslocamento frontal do olho FPS de `0,56 m` (que ultrapassava o raio de colisão de `0,35 m` da Teodora em `21 cm`) para `0,12 m` e aplicando `clampCameraToWalls(head, desiredCam, 0.22f, walls)`, mantendo sempre margem superior ao raio do canto do *near plane* (`~0,134 m`) para impedir recorte/visão de raio-X através de paredes, pilares, barricadas, bancos e caixas;
- `--self-test`: adicionado teste 120 validando a folga da câmera FPS em 8 direções (cardeais e diagonais) quando a Teodora está encostada em parede, barricada, pilar, banco e caixa lateral.

## Planejamento da funcionalidade extra obrigatória: Minimapa em tempo real (P2 #36) (2026-12-06)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompts do usuário (lauracgrippa):
- `Listar requisito extra em pendências: vamos criar a feature em que temos um pequeno mapa no canto esquerdo da tela que diz onde estamos no mapa real. Veja imagens attached-image-03 e attached-image-04 para exemplos. Confirme se é obrigatório na spec.md. se for, coloque esse requisito na ordem de importância que voce julga a correta no pending-items.md`
- `queremos (eu e knorst) trocar a funcionalidade extra obrigatória de barra de status retrô no rodapé para o minimap, pois a ideia de a funcionalidade extra ser um barra de status não foi bem aceita pelo professor. botei outra sugestão de minimap em attached-image-06. registrar essa decisão em decision-log e modificar o item 36 da lista. se a funcionalidade extra é obrigatória, então ele deve ter uma importancia maior nos itens pendentes, correto?`
- `usar sua ideia "Em vez de um minimapa apenas 2D com retângulos desenhados na mão, podemos renderizá-lo usando uma 3ª câmera com projeção ortográfica top-down" no item 36. registrar em decision-log e trocar o lugar do item 36 para a sessão P2, porque é um item obrigatório.`
- `revise pending-items. certamente teremos que trocar itens de sessões. por exemplo, é importante aumentar o mapa (item 26) antes para que possamos rederiza-lo com uma vista ortogonal no minimap (item 36) depois.`

Ações realizadas com auxílio de IA:
- Verificação das imagens de referência (`images/attached-image-04.jpeg`, `attached-image-05.jpeg`, `attached-image-06.jpeg` para o minimapa e `attached-image-03.png` para a placa do INF/UFRGS) e conferência da seção *"Funcionalidade extra obrigatória"* de `SPEC.md`;
- Registro das decisões #24 (troca da funcionalidade extra obrigatória para o minimapa) e #25 (renderização via 3ª câmera com projeção ortográfica top-down `cg::ortho` + viewport/FBO secundário e alocação na seção P2) em `.agent/workflows/pre-implementation/decision-logs.md`;
- Revisão completa das dependências e reordenação de `.agent/workflows/pre-implementation/pending-items.md`: promoção de `#26` (mapa do INF) para P2 antes de `#36` (minimapa ortográfico) e `#34` (emboscadas estilo DOOM), ordenação `#29 -> #35 -> #28` em P4 e atualização das referências ao minimapa em `#3`, `#22` e `#23`.

## P2, item 26 (Mapa 3D expandido do INF / Campus do Vale da UFRGS com céu e paleta apocalíptica DOOM) (2026-12-07)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon) e diretriz arquitetural gerada previamente com Gemini (Hydrogen).

Prompts do usuário (lauracgrippa):
- `me diga qual é o seu plano para o item #26`
- `o céu tem que ser apocalíptico. a paleta dos elementos, em geral, deve ser a mesma paleta de doom. em outra sessão, conversei com o gemini na opção hydrogen. mostrei a ele a arquitetura atual do jogo, e ele sugeriu o seguinte prompt para lhe guiar na implementação do mapa: <prompt completo especificando 4 blocos centrais penetráveis do Campus do Vale / INF com galerias de pilotis, passarelas elevadas, painel .inf UFRGS/CEI, 6-8 blocos vizinhos fechados de entorno, gerador Python tools/generate_campus_map.py gerando data/campus_*.obj por material + src/campus_walls.inc sincronizado, vegetação cross-quad RGBA com alpha discard e preservação do sistema aleatório de spawns>`

Partes criadas/alteradas por IA:
- `tools/generate_campus_map.py`: gerador Python procedural que cria as 6 malhas `.obj` com normais (`vn`) e UVs proporcionais (`vt`) em `data/` (`campus_tijolo.obj`, `campus_concreto.obj`, `campus_piso.obj`, `campus_metal.obj`, `campus_vegetacao.obj`, `campus_placa_inf.obj`), 6 texturas procedurais originais em paleta DOOM (`campus_tijolo.png`, `campus_concreto.png`, `campus_asfalto.png`, `campus_metal.png`, `campus_mato.png` RGBA e `placa_inf.png` com o painel `.inf / INSTITUTO DE INFORMÁTICA UFRGS / CEI / BLOCO IV - 43412`) e `src/campus_walls.inc` com 71 caixas `WallAABB` sincronizadas 1:1 com a geometria sólida;
- `src/preview_fragment.glsl`: modo `uSmoke == 4` (skybox apocalíptico estilo DOOM com horizonte sangue-ferrugem, nuvens tempestuosas em movimento e halo solar baixo), modo `uSmoke == 3` (alpha cutout `texel.a < 0.5` para vegetação cross-quad dupla face) e iluminação/neblina quente em paleta DOOM;
- `src/preview.cpp`: carregamento dos 6 `Mesh` do Campus em `Render`, `makeWalls()` incluindo `src/campus_walls.inc`, `drawEnvironment` renderizando céu + 4 blocos penetráveis + 7 blocos de entorno + vegetação em 7 draw calls, atualização dos limites de `randomSpawn` (`44 m × 48 m`), curvas de Bézier dos drones, orçamento de `1,5%` para até 5 poças d'água e `--self-test` atualizado e ampliado para 122 verificações (novos testes 121–122 validando `vn`/`vt` das malhas do Campus e passagem livre pelas portas dos 4 blocos centrais);
- `data/FONTES.txt`: documentação de origem e licença livre das novas texturas e malhas procedurais.

## P2, item 36 (Funcionalidade extra obrigatória: Minimapa 3D em tempo real via 3ª câmera ortográfica top-down) (2026-12-07)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon).

Prompt do usuário (lauracgrippa):
- `Abrir PR e fazer #36` (implementando as decisões #24 e #25: minimapa 3D em tempo real no canto superior esquerdo da tela usando 3ª câmera com projeção ortográfica top-down `cg::ortho` + viewport secundário)

Partes alteradas por IA:
- `include/cg_math.h`: implementação manual da matriz de projeção ortográfica paralela `cg::ortho(l, r, b, t, n, f)` (NDC `[-1, 1]`, sem usar `glm::ortho`) e de `cg::viewUp(eye, focus, up)` (evitando singularidade quando a câmera aponta verticalmente para baixo com `up = (0, 0, -1)` orientado ao Norte);
- `src/preview_fragment.glsl`: desativação da neblina de distância na câmera ortográfica elevada (`uCameraPosition.y > 20.0`) para manter a planta do Campus do Vale nítida no minimapa;
- `src/preview.cpp`: estrutura `MinimapView` e passe de renderização `drawMinimap3D` usando `glViewport` + `glScissor` no canto superior esquerdo (`10, 30, 112×120` no FBO 640×360), renderizando o mapa 3D real do INF visto de cima em tempo real (com Teodora sempre visível, auras verdes dos Chads e sombras dos drones), moldura metálica retrô + bússola `N` + marcadores sincronizados via `projMatrix() * viewMatrix()` (seta direcional da Teodora, Betinhas piscando em alerta, Chads, Churus e drones), tecla `M` alternando entre visão geral da arena (`INF MAPA`) e zoom seguindo a Teodora (`INF ZOOM`);
- `--self-test`: novos testes 123–125 validando a matriz `cg::ortho`, a matriz `cg::viewUp` sem singularidade e a projeção da Teodora dentro do retângulo do minimapa nos modos completo e zoom.

## P3, item 21 (build padronizado em Linux, Windows e macOS) e P4, item 27 (materiais Blinn-Phong por objeto) (2026-12-07)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (knorst):
- `claude, checa o que a laura fez no pr que ela abriu, se nao tiver no pr ta na branch dela`
- `pode atualizar a knorst e marcar os itens`
- `vamos seguir com o item 21, 26 e 27 conseguimos? sobre a teodora nao ter movimento, pensamos em criar ela com modelo 3d e adicionar movimento de cauda e etc`

Partes criadas/alteradas por IA:
- `CMakeLists.txt`: o jogo (`apocaliptic_preview`) passa a ser o alvo padrão; o `main` do laboratório fica fora do `all` (`--target main`); alvos `run` (jogo), `run_preview` e `run_main` em todas as plataformas; ramo `APPLE` com GLFW do Homebrew e frameworks do macOS, saída em `bin/macOS`; `cmake_minimum_required` 3.10;
- `Makefile` (Linux): `make` compila o jogo, `make run` executa; `make main` / `make run-main` para o main do laboratório;
- `Makefile.macOS`: SDK descoberto com `xcrun --show-sdk-path` (sem o caminho fixo `MacOSX26.5.sdk`); jogo como alvo padrão; `run`, `main` e `run-main`;
- `compilar.bat`: mensagens atualizadas (compila só o jogo);
- `COMPILACAO.md`: tabela-resumo dos comandos por plataforma, macOS com CMake e Windows com `compilar.bat`;
- `src/preview.cpp`: `Render::destroy` sem os avisos `-Wmisleading-indentation` do GCC no Linux; `struct Material { ks, shininess }` com presets (`mat::TIJOLO`, `CONCRETO`, `ASFALTO`, `METAL`, `PLACA`, `PELO`, `PELE`, `TECIDO`, `PLASTICO`, `VERNIZ`, `AGUA`) aplicados ao campus, Teodora, Betinhas, Chads, Drone, Churu, Redpill e poças; teste 126 no `--self-test`;
- `src/preview_fragment.glsl`: uniforms `uKs` e `uShininess` no termo especular Blinn-Phong (antes expoente fixo 24 e intensidade fixa).

Testes: build limpo no Windows (MSYS2 MinGW64) e no Linux (Ubuntu 24.04 em Docker, `make` e `make main`), `--self-test` OK nos dois (Linux com Mesa/llvmpipe via `xvfb-run`). macOS não testado.

## Teodora em partes com animação hierárquica (cauda, cabeça e patas) (2026-12-07)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompt do usuário (knorst):
- `vamos seguir com o item 21, 26 e 27 conseguimos? sobre a teodora nao ter movimento, pensamos em criar ela com modelo 3d e adicionar movimento de cauda e etc`

Partes criadas/alteradas por IA:
- `scripts/separar_partes_glb.py` (novo): separa o modelo CC0 "Cat" (Quaternius) em 7 partes rígidas (`corpo`, `cabeca`, `cauda`, `pata_de`, `pata_dd`, `pata_te`, `pata_td`) pela junta de maior peso de skinning de cada vértice, com a mesma pose, escala e orientação do `converter_glb_obj.py`; grava `data/teodora_<parte>.obj` e os pivôs (posição de cada junta) em `data/teodora_partes.txt`;
- `data/`: `teodora.obj` substituído pelas 7 partes (mesmos 2448 triângulos; `teodora.mtl` e `teodora.png` mantidos); `data/FONTES.txt` atualizado;
- `src/preview.cpp`: `loadPivots`, `Render::teodora[7]` e `teodoraPivo`; `Cat::partMatrices` monta a hierarquia raiz → corpo → cabeça, cauda e patas, cada parte girando em torno do pivô da sua junta (`T(pivô) · R · T(−pivô)`): trote em pares diagonais ao andar, respiração e olhar em volta parada, cauda balançando sempre (rápida e eriçada no modo ataque da Aura Chad) e pata dianteira direita levantada na patada; flag `--pose N` para capturas; testes 127–130 no `--self-test`.

## Registro da PR #19 e P4, item 26 (placas dos prédios 43412/43424 e árvores do Campus do Vale) (2026-12-07)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (knorst):
- `pode dar push e abrir a PR` (push da `knorst` e abertura da PR #19 com os itens 21 e 27 e a Teodora animada)
- `anota no prompts e segue com o item 26`

Partes criadas/alteradas por IA:
- `tools/generate_campus_map.py`:
  - grava `.obj` e `src/campus_walls.inc` sempre com fim de linha LF (no Windows saía CRLF e mudava todos os arquivos);
  - `add_sign_panel` aceita a faixa `v0..v1` do atlas;
  - fonte bitmap 5×7 própria para as placas, sem depender das fontes do sistema;
  - texturas novas com semente própria, para não alterar as já existentes: `placas_predios.png` (atlas "PREDIO 43412" / "PREDIO 43424"), `campus_casca.png` e `campus_copa.png`;
  - placas numeradas de 2,4 m × 0,6 m sobre as portas norte e sul dos 4 blocos (`campus_placas.obj`);
  - 32 árvores low-poly (tronco, 2 galhos e copa em 3 blocos escalonados; `campus_tronco.obj` e `campus_copa.obj`): 4 nos cantos dos corredores externos, com colisão no tronco (4 novos `WallAABB`), e 28 fora da arena, entre o muro e os prédios vizinhos.
  - Como consequência, `campus_vegetacao.obj` perdeu 4 tufos que caíam sobre as árvores novas. `placa_inf.png` não foi regravada, porque a fonte da Laura (macOS) não existe no Windows.
- `src/preview.cpp`:
  - carrega e desenha as 3 malhas e as 3 texturas novas, com materiais `mat::CASCA` e `mat::FOLHAGEM`;
  - teste 121 estendido às novas malhas;
  - flag `--olhar ex ey ez fx fy fz` (câmera livre para capturas do cenário).
- `data/FONTES.txt`: novas texturas e malhas procedurais.

## Fases alternando entre o Campus do Vale (externo) e o corredor do INF (interno) (2026-12-07)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompt do usuário (knorst):
- `podemos manter a fase externa e a aniga fase interna, alternando entre elas conforme a dificuldade aumenta?`

Partes criadas/alteradas por IA (`src/preview.cpp`):
- `enum class Mapa { CAMPUS, CORREDOR }` e `MapaInfo` para cada mapa: limites, região de sorteio, ponto de partida da Teodora e pontos de controle das 2 curvas de Bézier dos drones;
- `mapaDaFase(F)`: fases ímpares no campus e pares no corredor;
- `makeWalls(Mapa)` recupera as paredes do corredor original (de antes da PR #17);
- `drawCorredor` recupera a geometria do corredor original, agora com materiais Blinn-Phong por superfície;
- `drawEnvironment` recebe o mapa;
- `Game::reset` troca o mapa, as paredes, a posição inicial e as curvas dos drones a cada fase;
- `randomSpawn`, `spawnChad`, waypoints e poças usam a região do mapa atual;
- o minimapa enquadra o mapa da fase mantendo a proporção da janela;
- o HUD mostra o nome do mapa (`UFRGS // FASE N // CAMPUS DO VALE` ou `CORREDOR DO INF`);
- testes 131–139 no `--self-test`: alternância, perímetro e ponto de partida de cada mapa, entidades dentro do mapa e fora das paredes em 60 sementes × 4 fases, curvas dos drones, minimapa e troca de mapa na vitória.

## Pacote portátil do jogo (2026-12-07)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (knorst):
- `Claude, trouxe o .exe isolado mas não abriu, no terminal falava algo de shaders`
- `Pode dar push, pode fazer o empacotamento tb`

Partes criadas/alteradas por IA:
- `src/preview.cpp`:
  - caminhos de assets agora relativos à raiz do jogo (`data/...`, `src/preview_*.glsl`), sem o prefixo `../../`;
  - `entrarNaRaizDoJogo` procura a pasta com `data/` e os shaders no diretório atual, na pasta do executável e dois níveis acima de cada um, e entra nela; se não achar, mostra uma mensagem clara e sai com código 2;
  - `--capture` continua relativo ao diretório de onde o jogo foi chamado.
- `CMakeLists.txt`: alvo `pacote`, que monta `bin/pacote/ApocalipticKittens` (executável + `data/` + shaders) e o `.zip`.
- `Makefile` (`make pacote`), `Makefile.macOS` (`make -f Makefile.macOS pacote`) e `compilar.bat` (`compilar.bat pacote`, em Release).
- `COMPILACAO.md`: seção "Pacote portátil" e texto sobre onde o jogo procura os assets.

## Apresentação final: capturas do jogo (2026-12-07)

Ferramenta de IA utilizada: Claude Code (Claude Opus 5.5).

Prompts do usuário (knorst):
- `Ok, pode fazer uma apresentação clean, até 5 págs explicando o desenvolvimento, motivação, o que foi feito, features e o que "faltou". Pode colocar prints. O que tu achar interessante de features (tipo Teodora modelada) por falar tb`
- `Pode aumentar até 10 págs p ter conforto`
- `Pode dar push e abrir o pr`

Partes criadas/alteradas por IA:
- `src/preview.cpp`: a flag de captura `--perto 4` põe a Teodora a 3,2 m do primeiro Chad, olhando para ele (dentro da Aura Chad), para mostrar o modo ataque e o miau liberado. `--perto 0-2` continua valendo só para as Betinhas.
- Apresentação de 10 slides (fora do repositório), montada com prints gerados pelo próprio jogo (`--frames`, `--capture`, `--orbit`, `--pose`, `--perto` e `--olhar`).

## Gotas 3D de água e sangue — P4 #37 e #38 (2026-12-07)

Ferramenta de IA utilizada: Antigravity (Gemini 4 Neon / Claude Opus 5.5).

Prompts do usuário (lauracgrippa):
- `quero colocar na lista de pending-items alguns itens. porém, antes de eu permitir colocá-los na lista, quero que você explique cada item: Funcionalidades extras: 1 Gotas d’água ao invés de esferas azuis quando a gata toma agua; 2 Gotas de sangue ao invés de esferas vermelhas quando a gata é atacada; ...`
- `"Quer que eu registre assim?" sim, registre assim. "Pergunta: o grito também deve tocar quando o Miau Sônico acerta o Chad?" sim. "Pergunta: o sangue é só na gata, ou também nas Betinhas e no impacto da Redpill?" em todas as personagens`
- `começar por 37 e 38`

Partes criadas/alteradas por IA:
- `tools/generate_droplet_mesh.py` e `data/droplet.obj`: malha 3D procedural em formato de gota (superfície de revolução com 119 vértices, 216 triângulos, normais analíticas `vn` e UVs `vt`).
- `src/preview.cpp`: carregamento/instanciação de `Mesh droplet`, orientação vetorial pela velocidade (`Render::dropletModelMatrix` usando apenas `cg::translate`/`rotate_y`/`rotate_x`/`scale`), separação de partículas em `ParticleKind` (`SPARK`, `WATER`, `BLOOD`), gotas d'água translúcidas no passe `drawTranslucent` (`mat::AGUA` com `GL_BLEND` + `glDepthMask(GL_FALSE)`), gotas de sangue em todas as personagens (`mat::VERNIZ` em dano na Teodora, Betinhas, Chads e impacto de Redpill) e testes 140–143 no `--self-test`.
- `data/FONTES.txt`: registro da fonte e licença do asset procedural `data/droplet.obj`.
