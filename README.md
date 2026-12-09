# Pokémon Battle 3D

Jogo de batalha por turnos desenvolvido para a disciplina de Computação Gráfica, em C++17 com OpenGL 2.1, GLU e GLUT. O jogador e o computador comandam equipes de seis Pokémon, com um de cada lado em campo. A arena circular tem piso e arquibancada texturizados, céu panorâmico e um holofote que acompanha o atacante. A partida termina quando uma equipe perde seu último Pokémon.

<div align="center">
  <a href="https://youtu.be/-UPu259hvQc?si=D1YNA5g8VoRrL9Vk">
    <img src="assets/images/pokemon_battle.png" alt="Pokemon Champions 3D" width="800">
  </a>
</div>

<p align="center">
   <img src="assets/images/battle1.gif" alt="Charizard vs Altaria" width="400"/>
   <img src="assets/images/battle2.gif" alt="Snorlax vs Gengar" width="400"/>
</p>

## Compilar e executar

Em Ubuntu ou Debian, instale o compilador, o Make e as bibliotecas de desenvolvimento:

```bash
sudo apt install build-essential freeglut3-dev libglu1-mesa-dev
```

Em uma sessão gráfica, execute os comandos na raiz do repositório. O programa carrega os modelos e as imagens por caminhos relativos a essa pasta.

```bash
make
./pokemon_2
```

`make run` compila e abre o jogo. Para recompilar do zero, execute `make clean` e depois `make`. A arena e o combate usam o pipeline fixo do OpenGL.

Por padrão, Charizard enfrenta Altaria no primeiro turno. Os dois argumentos opcionais escolhem quem entra primeiro de cada lado. Os demais membros são preenchidos conforme a ordem do cadastro de espécies.

```bash
./pokemon_2 lucario gengar
./pokemon_2 assets/models/team_1/lucario.glb assets/models/team_2/gengar.glb
```

## Como jogar

| Controle | Ação |
| --- | --- |
| `1` a `4` no menu de golpes | Usar o golpe da posição indicada. O HUD mostra nome, tipo e dano. |
| `T` | Abrir ou fechar o menu de troca durante a escolha, se houver reserva disponível. |
| `1` a `6` no menu de troca | Escolher um companheiro disponível. Essas mesmas teclas selecionam o substituto após um desmaio. |
| Arrastar com o botão esquerdo | Orbitar a câmera ao redor da arena. |
| Roda do mouse | Aproximar ou afastar a câmera. |
| `Espaço` | Pausar ou retomar. |
| `R` | Reiniciar a batalha com as equipes recuperadas. |
| `Esc` | Sair. |

O jogador escolhe primeiro. Cada espécie cadastrada tem quatro golpes. No instante do impacto, a batalha desconta o dano base uma única vez e aciona a reação do alvo. Se ele continuar em campo, o computador sorteia seu golpe de resposta. Uma troca voluntária consome a ação do jogador. Após um desmaio, o jogador escolhe uma reserva ou o computador envia o próximo membro disponível da equipe dele.

Para experimentar as quatro famílias visuais, use Lucario para ver um projétil em arco com Esfera de Aura e o ataque Combate Corpo a Corpo. Charizard tem Terremoto, que produz ondas no piso. Pikachu tem Trovão, desenhado como um raio em zigue-zague. O menu mostra os nomes dos golpes disponíveis para cada espécie.

## Do comando ao quadro desenhado

1. `main` lê as escolhas de entrada. `Application::init` verifica o cadastro de golpes, monta as equipes, cria o contexto OpenGL e carrega a arena e os modelos. Cada Pokémon ganha escala e pivô próprios para apoiar os pés no mesmo chão.

2. A GLUT encaminha o teclado a `Application::onKeyboard`. `Battle` interpreta a escolha de acordo com o estado da partida. A troca tem uma animação de saída e entrada, e o membro que vai para a reserva mantém seu HP.

3. A cada atualização, `Application::onIdle` calcula o tempo decorrido. `Pokemon::update` avança a animação dos dois membros em campo. `Battle::update` atualiza o ataque, a troca ou o desmaio e decide quem age em seguida.

4. Em `Application::onDisplay`, a câmera e o céu abrem o quadro. Seguem a arena iluminada, as partes opacas dos modelos e dos golpes, os feixes e as partes translúcidas. O HUD é sobreposto em coordenadas de tela. Ao fim da partida, `ResultScreen` apresenta a animação do treinador correspondente à vitória ou à derrota.

   <p align="center">
      <img src="assets/images/fluxo_maquina.png" alt="Fluxograma" width="1000"/>
   </p>

## Estrutura do repositório

| Arquivos | Responsabilidade |
| --- | --- |
| [Makefile](Makefile), [src/main.cpp](src/main.cpp) | O Makefile descobre os fontes e gera os objetos em `build/` e o executável `pokemon_2`. O ponto de entrada interpreta os argumentos e inicia o laço da GLUT. |
| [src/app](src/app) | `Application` integra equipes, batalha, câmera, iluminação e telas. `Input` acompanha o arraste e interpreta os eventos da roda do mouse. |
| [src/game/Battle.cpp](src/game/Battle.cpp), [Team.cpp](src/game/Team.cpp), [Pokemon.cpp](src/game/Pokemon.cpp) | `Battle` controla turnos, impacto, trocas e resultado. `Team` guarda os membros, o índice ativo e a disponibilidade das reservas. `Pokemon` reúne atributos de combate, transformação, modelo e reprodução dos clipes de animação. |
| [src/game/Species.cpp](src/game/Species.cpp), [MoveData.cpp](src/game/MoveData.cpp), [Move.hpp](src/game/Move.hpp), [Type.cpp](src/game/Type.cpp) | `Species` associa cada modelo a equipe, tipos, altura, HP e quatro golpes. `MoveData` define dano, família visual, cor, trajetória e tempos. `Move` liga o golpe do Pokémon à definição utilizada no ataque. `Type` fornece os nomes dos tipos para exibição. |
| [src/game/Arena.cpp](src/game/Arena.cpp) | Carrega as quatro imagens do cenário e constrói o piso, o emblema, os anéis da arquibancada, a parede, a base e a esfera do céu. Também desenha a grade roxa e o cone visível do holofote. |
| [src/gfx](src/gfx) | `Camera` calcula projeção e vista orbital. `Lighting` configura as fontes e aponta o holofote. `Model` carrega malhas e texturas e aplica skinning na CPU. `Skeleton` amostra os canais de animação. `Hud` desenha HP, equipes, menus e mensagens. `ResultScreen` carrega, enquadra e anima o treinador no encerramento. `Shapes.hpp` declara a interface proposta para primitivas texturizadas. |
| [src/fx](src/fx) | `MoveVisuals` desenha contato, projétil, raio, onda de choque e clarões de troca a partir do tempo e dos parâmetros recebidos de `Battle`. `Effect.hpp` e `EffectManager.hpp` registram as interfaces previstas para efeitos individuais e seu gerenciamento. |
| [src/math](src/math) | `Math3D.hpp` reúne vetores, matrizes, quaternions e interpolação. `Transform.hpp` compõe posição, rotação e escala. `Bezier.hpp` avalia a curva cúbica usada pelos projéteis. |
| [external](external), [src/external_impl.cpp](src/external_impl.cpp) | `cgltf` lê os dados glTF/GLB e `stb_image` decodifica imagens. As implementações dessas bibliotecas são compiladas em uma única unidade. |
| [assets/models](assets/models), [assets/textures](assets/textures) | `team_1/` e `team_2/` guardam os modelos dos Pokémon e `trainers/` os do treinador. As imagens externas do cenário são `piso.png`, `emblema.png`, `concreto.jpg` e `ceu.png`. |

## Computação gráfica na cena

| Prática | Onde observar |
| --- | --- |
| **02 · Transformações e projeções** | `Camera::reshape` define a perspectiva com `gluPerspective` e `Camera::apply` posiciona o observador com `gluLookAt`. `Arena::draw` orienta os discos com a pilha de matrizes. Nos efeitos, `groundRing` combina translação e rotação de um toroide. `Hud::draw` usa `glOrtho` para manter os painéis em tela durante a órbita. [Camera](src/gfx/Camera.cpp) · [Arena](src/game/Arena.cpp) · [Efeitos](src/fx/MoveVisuals.cpp) · [HUD](src/gfx/Hud.cpp) |
| **03 · Profundidade e transparência** | `Application::initGL` habilita o teste de profundidade. `onDisplay` desenha os opacos antes dos efeitos translúcidos. `Model::drawTranslucent` usa mistura aditiva e `glDepthMask(GL_FALSE)` no fogo. `Arena::draw` usa `glPolygonOffset` para o emblema coplanar. [Application](src/app/Application.cpp) · [Model](src/gfx/Model.cpp) · [Arena](src/game/Arena.cpp) |
| **04 · Iluminação e materiais** | `Lighting::init` e `apply` configuram luz ambiente, duas direcionais, material com brilho especular e fontes roxas. `applyTurnSpotlight` direciona o holofote ao combatente durante a escolha ou a execução. `Arena::drawTurnSpotlightBeam` representa o cone visível com geometria translúcida. [Lighting](src/gfx/Lighting.cpp) · [Arena](src/game/Arena.cpp) |
| **05 · Texturas e filtragem** | `Arena::init` e `Model::loadTextures` geram mipmaps. Em `Arena::draw`, a matriz de textura alinha cada repetição do piso a uma célula da grade, enquanto o emblema recebe uma cópia inteira da imagem. `Model::drawPrimitive` aplica as transformações de UV do material glTF quando presentes. [Arena](src/game/Arena.cpp) · [Model](src/gfx/Model.cpp) |
| **06 · Curvas de Bézier** | `Battle::startAttack` posiciona os quatro pontos de controle com base no atacante, no alvo e na altura do arco. `projectileState` avalia `bezier` durante o voo. `projectileTranslucent` amostra pontos anteriores para desenhar o rastro dos golpes configurados com esse efeito. [Battle](src/game/Battle.cpp) · [Bezier](src/math/Bezier.hpp) · [MoveVisuals](src/fx/MoveVisuals.cpp) |

## Contribuições 

| Integrante | Contribuições  |
| --- | --- |
| Alysson Martim | Implementação da lógica inicial de batalha, movimentação e animação dos ataques, utilização de curvas de Bézier nas trajetórias dos projéteis e desenvolvimento da tela animada de vitória e derrota. |
| Gabriel Lucena | Criação do ambiente do jogo: arena circular, incluindo o piso texturizado, o emblema central, a arquibancada e o céu panorâmico. Desenvolvimento da iluminação da cena, implementando os feixes roxos da grade, o holofote que acompanha o Pokémon ativo e a projeção de sua sombra animada sobre o piso. |
| Vitor Araújo | Adaptação dos arquivos `.glb` dos Pokémon para OpenGL com FreeGLUT, incluindo malhas, texturas e animações esqueléticas com skinning na CPU. Implementação dos tipos dos Pokémon, das mecânicas de ataque (tipo, efeitos e dano sincronizados) e dos times 3×3 com trocas. Desenvolvimento da abertura da batalha com curvas de Bézier cúbicas na câmera. |

## Dificuldades encontradas

### Adaptação dos modelos e animações `.glb`

Uma das principais dificuldades foi adaptar modelos originalmente produzidos para motores de jogo modernas ao pipeline fixo do OpenGL 2.1, utilizando GLU e FreeGLUT. Como esse ambiente não oferece um sistema pronto para reprodução de animações esqueléticas, foi necessário implementar a leitura e o processamento desses dados.

O carregamento com `cgltf` envolveu a interpretação da hierarquia de nós, dos ossos, das matrizes inversas de ligação e dos canais de animação. As posições e escalas são interpoladas linearmente, enquanto as rotações utilizam quaternions com interpolação esférica. Depois disso, as matrizes das juntas são calculadas e aplicadas aos vértices por meio de **skinning na CPU**, considerando a influência de até quatro ossos por vértice.

Também foi necessário tratar diferenças entre os modelos, como escalas, pivôs, orientações e nomes de animações. A normalização da altura e do apoio dos pés permitiu que Pokémon com proporções distintas ocupassem corretamente a mesma arena. A seleção de clipes como `Battle Idle`, `Attack 1`, `Attack 2`, `Damage 1` e `Down` exigiu alternativas para modelos que não possuíam todas essas animações.

### Sincronização entre animação, ataque e batalha

A reprodução isolada das animações não foi suficiente: foi preciso sincronizar o clipe do Pokémon, o deslocamento do atacante, o nascimento e o trajeto do golpe, o instante do impacto, a reação do adversário e a aplicação do dano.

Para isso, a execução do ataque utiliza um tempo normalizado, com momentos configuráveis de lançamento e impacto. Esse controle evita que o dano seja aplicado antes de o golpe alcançar visualmente o alvo ou mais de uma vez durante o mesmo ataque. As animações de ataque e reação são executadas uma única vez e, ao terminarem, retornam ao repouso. O mesmo cuidado foi necessário para coordenar desmaios, trocas e a entrada do próximo Pokémon.

### Modelagem e animação dos ataques

Os efeitos dos golpes foram construídos proceduralmente, sem depender de animações prontas para cada ataque. Foram utilizadas primitivas geométricas do OpenGL, GLU e FreeGLUT, como esferas, toroides, cubos e linhas, combinadas com transformações, interpolação e curvas de Bézier.

Essa abordagem permitiu criar quatro famílias visuais:

- **Projéteis:** esferas que podem crescer durante a carga, percorrer curvas de Bézier, pulsar e deixar rastros;
- **Investidas:** deslocamento do atacante, aproximação do alvo, impacto e retorno à posição inicial;
- **Raios:** trajetos em zigue-zague com ramificações, núcleo luminoso e variação visual ao longo do tempo;
- **Ondas de choque:** anéis que se expandem pelo piso e fragmentos arremessados durante o impacto.

A principal dificuldade foi fazer com que golpes construídos com formas relativamente simples apresentassem identidade, movimento e impacto visual satisfatórios. Além da geometria, foi necessário ajustar cores, brilho, escala, duração, trajetória, transparência e sincronização para cada situação.

### Transparência, iluminação e desempenho

Os brilhos e efeitos translúcidos exigiram cuidado com a ordem de desenho, a mistura aditiva e a escrita no buffer de profundidade. Os objetos opacos são desenhados antes das partes translúcidas, evitando que elementos posteriores ocultem indevidamente os efeitos.

Também foi necessário preservar e restaurar corretamente os estados do OpenGL entre os diferentes passes de desenho. Como o skinning é realizado na CPU, o custo de atualizar todos os vértices dos modelos animados se tornou outra limitação importante, especialmente em cenas com modelos mais detalhados.

## Melhorias futuras

- **Animações dos Pokémon:** ampliar o repertório de clipes de ataque, reação e desmaio; implementar transições suaves entre animações; sincronizar melhor os movimentos corporais com cada golpe; e aprimorar o desaparecimento dos Pokémon derrotados.

- **Ataques e efeitos visuais:** criar efeitos mais específicos para cada golpe, em vez de reutilizar a mesma aparência com diferentes cores; aplicar texturas animadas às esferas e demais geometrias; adicionar partículas, rastros, fragmentos, ondas de energia e impactos mais detalhados; e melhorar as etapas de preparação, lançamento, colisão e dissipação.

- **Modelagem dos golpes:** substituir gradualmente algumas primitivas por malhas próprias e mais expressivas, como chamas, rochas, lâminas de energia e barreiras, mantendo a construção procedural para o movimento e a variação dos efeitos.

- **Arena e ambientação:** adicionar pilares, torcida, elementos decorativos e maior detalhamento à arquibancada; criar novas arenas e variações de horário, clima e iluminação; e incorporar sombras e efeitos de impacto no piso.

- **Câmera:** implementar movimentos cinematográficos entre os turnos, enquadramentos específicos para golpes, aproximação durante ataques especiais, tremor de câmera no impacto e uma apresentação especial para o golpe final.

- **Mecânicas de batalha:** implementar efetividade entre tipos, ordem de ação baseada em velocidade, precisão dos golpes, PP, efeitos de status e outras regras clássicas da franquia, aumentando o peso estratégico das escolhas.

- **Áudio e apresentação:** adicionar músicas, efeitos sonoros de golpes, reações dos Pokémon e sons de interface, sincronizando o áudio com os momentos de lançamento e impacto.

- **Desempenho e arquitetura:** concluir o gerenciamento dos efeitos por meio das interfaces já previstas, melhorar o reuso de recursos e estudar a migração do skinning para a GPU, reduzindo o custo de processamento por quadro.

