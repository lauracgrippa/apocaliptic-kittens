# Registro de prompts de IA - prototipo V2

**Codigo V2 gerado com assistencia de IA.** Ao incorporar estas alteracoes num
repositorio Git da disciplina, o commit correspondente deve iniciar por `IA: `,
conforme as regras do professor. Nao fazer um unico commit para simular um
historico de desenvolvimento incremental; o processo e as contribuicoes da dupla
precisam ser documentados fielmente.

## Solicitações do usuario que definiram este prototipo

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

Feito por IA:
- revisão das PRs #6 (comentários `FONTE` e licenças) e #7 (colisões centralizadas, colisões sólidas, escala, visão do drone, hidratação, paredes e câmera) contra o `SPEC.md`; as duas foram aceitas;
- `knorst` atualizada com a `main` e as duas PRs aplicadas por cherry-pick, com a autoria da Laura mantida;
- conflitos com a PR #4 (início aleatório) resolvidos em `src/preview.cpp`: `Game::reset(bool carryCat)` passa a incluir `rescueGoal`, `contactInvuln` e `hydration`, e a hidratação é preservada na vitória e volta a 100 no reinício completo, como decidido na PR #4;
- `--self-test`: testes das duas PRs mantidos (os da PR #7 renumerados para os códigos 58–64) e novo teste da hidratação entre fases (65–66);
- este registro: as entradas das PRs #6 e #7, misturadas na resolução de conflito, foram separadas de novo;
- PRs #6 e #7 comentadas e fechadas, remoto atualizado para `lauracgrippa/apocaliptic-kittens` e PR da `knorst` para a `main` aberta;
- validado no Windows (MinGW64): build limpo, `--self-test` OK e captura renderizada.
