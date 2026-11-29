# MEDIEVAL MONSTERS SOUNDS: plano do firmware

O M-VAVE FM-1 vira **um livro de horas cujos monstros das margens tocam a banda**. A tela é um fólio iluminado. O
padrão é a página, e cada track é uma **criatura da margem** com o seu instrumento. A criatura só se mexe quando a
track dela soa. Sequenciador fundo com locks por passo, uma voz que canta e um jogo como tela, com a Idade Média como
mundo.

Firmware em **inglês**: tela, nomes, manual e site. Este plano fica em PT, como os outros.

Seis feras para a 1.0:

| Fera | Instrumento (engine) | Na tela, quando toca |
| --- | --- | --- |
| The Cynocephalus (cabeça de cão, das raças monstruosas) | SHAWM: palheta dupla com um leve escorregão de afinação no ataque | sopra a trompa e saem notas da campânula |
| The Monk-Bird (rosto de monge num corpo de ave) | VOX: canto com formantes, latim lido como se escreve | abre a boca e a sílaba aparece em rubrica vermelha |
| The Wyvern (o dragão das vidas de santos) | HURDY: bordão contínuo de sanfona e o "cão" (buzz) nos golpes | cospe fogo nos acentos |
| The Blemmy (sem cabeça, rosto no peito) | BELLS: sinos com parciais inarmônicos | toca o sino e saem ondas |
| The Snail Knight (o cavaleiro contra o caracol) | TABOR: tambor com bordão de tripa e nakers | estoca a lança |
| The Hare (a lebre valente das margens) | PSALTERY: corda pinçada (Karplus-Strong) | dedilha o saltério |

Na 1.x podem entrar ORGANETTO (órgão portátil), BAGPIPE, LUTE, além de feras do livro como o ciápode, o grifo e o
basilisco.

**Mood board:** [`site/index.html`](site/index.html) (a página inicial do site). Abra no navegador e aperte Play. Tem a tela
do FM-1 (120×120 dobrada para 240) com as seis feras tocando uma estampie original em ré dórico, a cena reagindo a
cada nota, o bestiário (clique para ouvir cada uma), os 16 pigmentos e as regras de desenho.

Criado em 2026-11-27. Pasta: `projetos-git/medieval-monsters-sounds-fm1`.

## Referências

- **Damien Kempf e Maria L. Gilbert, *Medieval Monsters*** (British Library, 2015, 96 p., ~100 imagens): o tema e o
  visual. Raças monstruosas (blêmios, cinocéfalos, ciclopes), híbridos das margens, sátiros, grifos, dragões dos
  santos, demônios e o inferno das visões de Tondal. As imagens nas fotos que você mandou são isso: drôleries isoladas
  sobre o pergaminho, de perfil, em cores minerais chapadas.
- **A base** (MPL-2.0, código de Michael P Jones sobre o FIZZ; créditos em `LICENSING.md`): o formato do
  instrumento.
  - FIZZ (sequenciador e controles), fm1-base e felucca-bsp (porte e instalador), SID de `fm1-sid`
    (BSD-2-Clause), fala pelo SAM, desenho com plutovg.
  - Arte em `art-mm/sprites.txt`: sprites em texto, um caractere por pixel, paleta de 16 cores. Uma tela indexada de
    120×120 salva a 2× (240×240). `tools/mm/gen_art.py` gera os headers do firmware a partir dos mesmos arquivos.
  - THE ROOM (`core/ui/ui_room.c`): nota = plataforma na altura da nota, agente = playhead, robô = passo com lock,
    plataforma pontilhada = chance. É exatamente o que o fólio vai traduzir.
  - Torre de 8 efeitos com um send por track, 6 tracks, 8 vozes nos dois núcleos, 95 sons de fábrica, 4 projetos e
    128 presets, MIDI por USB e Bluetooth, áudio USB, USB host.
- **GandalfHardcore** (x.com/GandaIfHardcore, 76 mil seguidores): pixel art de fantasia sombria. A referência é o
  movimento: loops curtos, respiração parada, a roupa e o cabelo andando um quadro atrás, cenários com pontilhado.
  É só referência de movimento: não copiar personagens nem cenas.
- **Behance (enviados em 2026-11-27)**, para aprender a fazer, não para copiar:
  - *Miệt Thương Mến* (Lê Hoàng Quốc Anh, jogo de fazenda no delta do Mekong): painéis de UI em papel creme com borda
    de pixel, folhas de personagem com andar em 3 direções e quadros de ação (enxada, regador), paisagem com poucos
    tons por material. Lição: **a interface é papel**; e cada fera precisa de uma folha de poses antes de ir ao código.
  - *Nivalis Nights* (Kenze Wee): cartazes de duas tintas (vermelho e ciano claro), escrita inventada, máquinas com
    chamadas de diagrama. Lição: **rubrica e diagrama**: duas tintas bastam, e a escrita inventada vira a "letra"
    ilegível do bloco de texto do fólio.
  - *A Little Bit Of Evil*: personagens grotescos e fofos de contorno grosso, rostos expressivos com 2 ou 3 pixels,
    faixas de pontilhado xadrez entre áreas, dioramas isométricos. Lição: **silhueta gorda e legível** no tamanho
    pequeno, e o xadrez de pontilhado como transição entre a página e a margem.

## A decidir antes da Fase 0

| Código | O quê | Proposta |
| --- | --- | --- |
| D1 | Base | **Decidido:** fork da base MPL-2.0. Fica: sequenciador do FIZZ, locks, condições, MIDI FX, o kit de pixel (sprites em texto, 120×120 a 2×), a estrutura da ROOM e da torre. Sai: o SID e o SAM |
| D2 | Nome | **MEDIEVAL MONSTERS SOUNDS**, escolhido por você em 2026-11-27 (era MARGINALIA). Livre no Hub. Na tela e onde o espaço é curto: **MM SOUNDS**. Pacote `mmsounds.fwsc` |
| D3 | Identidade | **`FM-1_941`**: livre no catálogo e não usado pelos seus projetos (932 a 936 e 939). 942, 944 e 945 também estão livres |
| D4 | Idioma | **Inglês** em tudo que o usuário vê (pedido seu). READMEs em EN e PT, como nos outros projetos |
| D5 | O SAM | **Fora.** O port do SAM não tem licença e os direitos são da SoftVoice; a base o mantém por decisão do autor. O VOX daqui é código próprio: formantes e um leitor de latim simples (latim se lê como se escreve) |
| D6 | Arte | Toda **original**: feras desenhadas no espírito das iluminuras, nunca decalcadas do livro nem do GandalfHardcore. O livro é uma compilação com direitos; os manuscritos são de domínio público, mas a regra é desenhar do zero |
| D7 | A base no repositório | **Decidido (2026-11-27):** sem o histórico da base e sem o nome dela em lugar nenhum do repositório. Os créditos de autoria e licença ficam em `LICENSING.md` e nos cabeçalhos MPL-2.0 dos arquivos, como a licença exige |

### A base, depois da Fase 0 (2026-11-27)

- **Repositório limpo.** O repositório começa num único commit, sem o histórico da base. Saíram o site, o app de
  iOS, os planos e pesquisas, o changelog, o guia, as imagens de referência e as ferramentas de release dela. O nome
  da base foi trocado em código, ferramentas e nomes de arquivo (`art-mm/`, `tools/mm/`, prefixos `mm_`); a tela de
  título diz MM SOUNDS. Submódulos: fm1-base 934e40d, felucca-bsp 2cd696a.
- **Os testes host passam no Mac** sem container: `make -C tools build/test_app && tools/build/test_app` dá 117
  checks e 0 falhas, em ~20 s. O `tour` desenha as 196 telas em PNG
  (`tools/tour tools/mm/tour.txt <pasta>`). O `make -C tools test` completo **não compila** (já vinha assim da base): o `test_quad.c`
  é um teste antigo do FIZZ (FM TONE) que não acompanha o código. Não é problema nosso, mas fica anotado.
- **Compila no Mac:** `PATH=$PWD/.venv/bin:$PATH AC79_SDK=$PWD/../fm1-rede/sdk DYLD_LIBRARY_PATH=/opt/homebrew/lib
  python firmware/build.py`, com o Docker aberto. Leva 23 s. Precisa de `.venv` com Pillow 11.1.0 e do `libraqm`
  (instalado via Homebrew em 2026-11-27). Sai `firmware/app/build/mmsounds-ble.fwsc` (1.042.154 B, identidade
  `FM-1_4500`).
- **Igual ao release da base no tamanho, não no byte.** Os blobs de dados diferem em 51 e 48 bytes, provavelmente
  pela fonte desenhada com outra versão do FreeType/raqm. Não impede nada.
- **Não sobra espaço:**

  | Região | Usado | Livre |
  | --- | --- | --- |
  | App (flash) | 579.736 de 581.564 B | **1.828 B** |
  | RAM (.data + .bss) | 97.952 de 98.304 B | **352 B** |
  | Pool | 335.068 de 344.064 B | 8.996 B (o fm1-base exige 8.192) |
  | Região de código em RAM | | 4.092 B |
  | NOINIT | | 740 B |
  | Blob de dados 1 | 51.288 de 86.004 B | 34.716 B |
  | Blob de dados 2 | 95.072 de 98.292 B | 3.220 B |

  O MM SOUNDS só cabe **trocando**: tirar o SID e o SAM libera, pela tabela de objetos, ~7 KB de pool do `sam.o`,
  ~12,7 KB da região de código em RAM do `say.o` (tabelas do SAM), o código do SID e as 54 palavras pré-gravadas do
  VOX no blob 2. Os motores novos entram nesse espaço. A Fase 1 já começa medindo quanto voltou.
- **Falta (no aparelho, com você):** instalar o release 0.1.4 da base pela página oficial dela (é o mesmo código), abrir a
  página METERS do Geek Out para ver a carga do core 1 com as 6 tracks tocando, e voltar ao V15 pelo mesmo
  instalador com o `FM-1.fwsc` da M-VAVE. Faça backup antes: ele escreve em 0x97000..0xAEFFF.

## Vizinhos

Busca no catálogo do Hub em 2026-11-27 (340 firmwares) por medieval, monge, canto, sanfona, órgão, dragão e bardo:

| Vizinho | O que faz | Onde o MM SOUNDS é diferente |
| --- | --- | --- |
| **ESTAMPIE** (Drew Robinson) | Groovebox de dança medieval: sanfona, alaúde, charamela, tambores, 4 tracks de 64 passos, modos | O mais próximo no som. O MM SOUNDS tem 6 tracks com locks e condições, o canto com palavras e o fólio vivo |
| **Evander's Music Box** | Instrumento de bardo para LARP: flauta, sanfona, harpa, kit de taverna | Lá é para a mesa de RPG; aqui é para compor |
| **GHOULBOX** | Dungeon synth: reverb de catedral, sanfona, coros, órgãos, saltério gravado, tela de RPG antigo | Lá a estética é o RPG sombrio; aqui é o manuscrito iluminado, e tudo é sintetizado |
| **MONK-1** (Charles Vestal) | 12 cantores com vozes de formantes | Só voz; o VOX daqui é uma track entre seis, com palavras em latim e nos passos |
| AISLING, Castletunia | Ambient irlandês generativo; luta de chefe de JRPG | Temas próximos, outra proposta |

Frase para o Hub: "a medieval bestiary groovebox: the monsters in the margins of an illuminated book play the band.
Six tracks, six beasts, shawm, chant, hurdy-gurdy, bells, tabor and psaltery, per-step locks, and an abbey of eight
effects".

## Decisões (propostas)

| Tema | Proposta |
| --- | --- |
| THE FOLIO (a ROOM daqui) | A página editada é um fólio. O bloco de texto no meio é a página de edição: a capitular iluminada mostra a track, a rubrica vermelha os parâmetros, o canto a palavra atual. O pé da página (bas-de-page) é uma vinha com os 16 passos: a folha sobe com a altura da nota, um passarinho vermelho é o playhead |
| Marcas nos passos | Passo com locks: um demoninho sentado nele. Chance: tinta desbotada. Condição: a manícula ☞ dos escribas. Ratchet: uma fila de passarinhos. Slide: a vinha faz uma volta |
| As feras | Seis nas margens, uma por track. Cada uma tem idle de 4 a 8 quadros e uma animação de golpe; nada se mexe fora do áudio, só a respiração. Track muda = fera esmaecida; track solo = as outras esmaecem |
| THE ABBEY (a torre daqui) | 8 efeitos como salas de uma abadia, com um send por track: NAVE (reverb), CRYPT (echo), CHOIR (chorus), MOTH (crush: o pergaminho roído), BRAZEN HEAD (ring mod: a cabeça de bronze falante), WYRM (warp), PALIMPSEST (glitch), CANDLE (tremolo e corrente de ar) |
| VOX | Canto masculino de formantes com vibrato que chega devagar e consoantes de sopro. 54 palavras de fábrica (Kyrie, Alleluia, Amen, Dies irae, Sanctus, os nomes das feras) ou digitadas pelo usuário |
| Som natural | Mesma regra do RIDDIM: nada de robótico. Cada nota tem variação de tempo, de volume e de afinação, e a força muda o timbre. Medido por teste host |
| Modos | Escalas e modos medievais (dórico, frígio, lídio, mixolídio, hipo-), bordões por projeto, temperamento pitagórico opcional |
| Pigmentos | 16 cores: pergaminho, sombra, tinta ferrogálica, sépia, úmbria, vermelhão, laca de garança, rosa, azurita, azul claro, verdete, verde seiva, ocre, ouro em concha, branco de chumbo, aguada cinza. A página é pergaminho, nunca branca; a sombra é a mesma cor mais escura, nunca cinza |
| Fontes | Pixel 3×5 nas telas pequenas e uma textura (gótica) em pixel 5×7 para títulos e capitulares. Original |
| Boot | O livro abre, a capitular é pintada em dois quadros (azul, depois ouro) e um monge-pássaro canta "AMEN" |
| Repositório | git local; trabalho no `main`; você faz push, merge e tags |
| READMEs | EN e PT no mesmo commit de cada melhoria |

## Fases

0. **A base.** Compilar com os submódulos (`python3 firmware/build.py`, toolchain em `~/.jieli/toolchain`, SDK AC79
   do `fm1-rede/sdk`). Rodar `tools/build/test_app` e o `tour`. Instalar no FM-1, voltar ao V15 e medir a CPU e a
   flash livre.
1. **Identidade.** `FM-1_941`, nome MEDIEVAL MONSTERS SOUNDS (MM SOUNDS na tela), pacote `mmsounds.fwsc`, magics próprios (inclusive a assinatura de SysEx, hoje `45 47`), versão 0.1. Tirar o SAM. `fmhub.json`.
2. **A arte.** Paleta de 16 pigmentos no lugar da do C64, `sprites.txt` novo com as seis feras e as animações,
   fontes, o FÓLIO no lugar da ROOM, a ABADIA no lugar da torre, a tela de título. O `tour` gera todas as telas em
   PNG para revisar.
3. **Os motores.** SHAWM, HURDY (bordão e cão), PSALTERY, BELLS, TABOR/NAKERS no lugar do SID. Testes host de timbre e
   de variação natural. Conferir a CPU com 6 tracks no aparelho.
4. **VOX.** Formantes, leitor de latim, as 54 palavras, a palavra digitada e a palavra por passo (lock).
5. **A abadia.** Os 8 efeitos: reusar CHORUS, ECHO e ROOM do FIZZ (viram CHOIR, CRYPT e NAVE) e escrever os outros.
6. **Sons e padrões de fábrica.** ~90 sons, estampie, saltarello, ductia, lamento, canto, procissão. Modos e
   bordões.
7. **Web e release.** Site em inglês com galeria animada das feras, try (emulador), install e manager
   próprios, guia em PDF. Teste no FM-1 (instalar a partir do V15 e de outro firmware, voltar, update
   interrompido, uma hora tocando), envio ao Hub.

## Riscos

| Risco | O que fazer |
| --- | --- |
| CPU: modelos físicos custam mais que o SID | Karplus-Strong e formantes são baratos; o bordão da sanfona é um oscilador só. Medir na Fase 0 e na Fase 3; se apertar, 6 tracks com 6 vozes em vez de 8 |
| Licença do SAM | Fora desde a Fase 1; VOX próprio |
| A arte é a parte mais lenta | A 1.0 sai com as 6 feras em 2 animações cada (idle e golpe); as outras poses entram na 1.x |
| Parecer o ESTAMPIE | O argumento é o fólio vivo e o sequenciador fundo, não a lista de instrumentos |
| Ler a tela | Pixel a 2× em 240×240 é pequeno: testar no aparelho se as feras de 18 px se leem; se não, uma fera grande por vez na tela de edição |
| Copiar imagem do livro | Desenhar do zero; revisar cada sprite contra as referências antes da release |

## Mood

As margens de um livro de horas do século XIV ou XV: pergaminho cor de creme com manchas, uma barra de ouro e
azurita ao lado do texto, uma vinha de acanto que corre pela página e, nela, criaturas que não deviam estar ali. Um
cão de túnica tocando trompa, um rosto de monge num corpo de pato, um cavaleiro num caracol. Cores minerais chapadas,
contorno na sombra da mesma cor, um toque de branco de chumbo. No som: pedra, vela e reed, o bordão que não para, e
as vozes graves de uma abadia ao longe. Ver o mood board.

## Andamento

**2026-11-27:** plano e mood board criados. Código da base lido (README, LICENSING, BUILDING, BUDGET, sprites,
ROOM). Catálogo do Hub conferido: nome e ID livres, vizinhos listados.

**2026-11-27, Fase 0 (no Mac):** fork da base em `medieval-monsters-sounds-fm1`, submódulos baixados, 117 testes host
passando, 196 telas desenhadas pelo `tour`, pacote compilado com o mesmo tamanho do release. Achados: 1.828 B de
flash e 352 B de RAM livres, então o SID e o SAM precisam sair antes de qualquer motor novo. Três referências de pixel
art do Behance anotadas. Faltam a instalação no FM-1, a medida de CPU e a volta ao V15.

**2026-11-27, repositório limpo:** a pedido, o repositório recomeça num commit só, sem o histórico da base e sem o
nome dela: site, iOS, planos, changelog e ferramentas de release removidos; nomes trocados no código e nos arquivos;
README (EN e PT), LICENSING e BUILDING reescritos. 117 testes passando, firmware compilando, título MM SOUNDS.

**2026-11-27, site:** GitHub Pages pelo workflow `.github/workflows/pages.yml`, publicando `docs/moodboard/` em https://saulofilho.github.io/medieval-monsters-sounds/. Falta você pôr Settings > Pages > Source em "GitHub Actions" uma vez.

**2026-11-27, pixel art (1ª rodada):** Wyvern e Snail Knight redesenhados no mood board (silhueta maior, sombra da mesma cor, branco de chumbo, a wyvern virada para a página, flâmula na lança) e um quadro de preparação: a fera abaixa 1 px nos 80 ms antes da nota. Falta, na próxima: Cynocephalus (cabeça de cão mais clara, braço segurando a trompa), Monk-Bird (corpo de ave com asa e penas), Blemmy (braço até o sino, pernas mais firmes), Hare (orelhas e patas no saltério); folha de poses de cada uma (parada, respiração, preparação, golpe, volta) e a faixa de pontilhado xadrez entre margem e página.

**2026-11-28, site completo:** o Pages agora tem tudo o que a referência tinha: página inicial com o mood board (som corrigido para celular: sessão "playback" e áudio destravado dentro do toque), TRY (o firmware compilado para WebAssembly), INSTALL (instalador web com o pacote 0.0.1 beta, identidade `FM-1_941000001`), MANAGER (editor com FM-1 virtual), GUIDE (`PLAYING.md`) e links para o código e issues. Páginas recoloridas com os pigmentos, fontes servidas pelo próprio site, ícone e miniatura. Identidade `FM-1_941` e magic do store `MMB2` já trocados (itens da Fase 1). Pixel art: as seis feras redesenhadas, faixa de pontilhado xadrez e folhas de poses. Ainda herdado da base e a trocar nas fases seguintes: os sons e a arte de C64 dentro do firmware (vilão, robôs, padrões de demonstração como "EVIL"), o SAM e a assinatura de SysEx `45 47`.

**2026-11-28, Fase 1 concluída (versão 0.1.0 beta):**
- Identidade `FM-1_941` (pacote 0.1.0 = `FM-1_941000100`), nome MEDIEVAL MONSTERS SOUNDS / MM SOUNDS, pacote
  `mmsounds.fwsc`, magic do store `MMB2`, **assinatura de SysEx própria `7D 4D 4D`** ("MM") no firmware, no manager e
  nos testes, `fmhub.json`, tagline e créditos no `fm1.toml`.
- **SAM removido** (código, tabelas e as 54 palavras pré-gravadas). O SAY mantém a interface e os nomes das palavras,
  mas não renderiza nada: VOX e as falas ficam em silêncio até a Fase 4. `core/voice/say/` no lugar de
  `core/voice/sam/`.
- **Espaço liberado:**

  | Região | Antes | Agora livre |
  | --- | --- | --- |
  | App (flash) | 1.828 B | **19.476 B** |
  | RAM (.data + .bss) | 352 B | 704 B |
  | Pool | 8.996 B | **16.224 B** |
  | Região de código em RAM | 4.092 B | **16.844 B** |
  | NOINIT | 740 B | 3.044 B |
  | Blob 2 | 3.220 B | 3.220 B (o que está nele é da base; ver na Fase 3) |

- Testes: `test_app` 113 checks (os 4 da palavra pelo filtro voltam com o canto), `test_bulk` 20.697, site e
  instalador ok. O `test_sysex` tem 52 falhas que **já vinham da base** (teste antigo do FIZZ, como o `test_quad`).
- Site: release 0.1.0 no instalador, emuladores do TRY e do manager recompilados; o manager voltou a ler a biblioteca
  da unidade virtual com a assinatura nova.
- Próximo: Fase 2 (a arte no firmware: paleta de pigmentos, sprites das feras, o FÓLIO no lugar da ROOM, a ABADIA no
  lugar da torre, título).

**2026-11-29, Fase 2 concluída (versão 0.2.0 beta, `FM-1_941000200`):**
- **Paleta de pigmentos** no firmware (`tools/mm/pigments.py`, a lista única): cada uma das 16 cores da base virou um
  pigmento de luminosidade parecida, então todas as telas mantêm o contraste. Fundo de tinta ferrogálica, branco de
  chumbo, vermelhão, azurita, ouro, verdete etc. A paleta de 8 bits do quadro foi reajustada com rampas presas nos
  pigmentos (`tools/gen_fb_palette.py`): cada pigmento a menos de 6 passos RGB.
- **Feras no firmware**: `tools/mm/beasts.py` leva as seis feras (e o demônio e o passarinho) do `site/index.html`
  para `art-mm/sprites.txt`, com o quadro de golpe de cada uma. A arte fica num lugar só.
- **Tela de título**: fólio de pergaminho com capitular iluminada, MM SOUNDS caindo letra a letra e a tinta escorrendo
  quando o título some, as seis feras respirando na vinha (tocando, cada uma golpeia na sua vez), rubrica rolando.
- **THE FOLIO** no lugar da ROOM: página de pergaminho, vinha no lugar do piso, notas como folhas em hastes, o
  passarinho como playhead, demônios nos passos com lock, a barra de ouro e azurita no lugar do elevador.
- **Elenco medieval** com os mesmos tamanhos (`tools/mm/cast.py`, os nomes antigos ficam no código): o agente virou um
  monge, os robôs diabinhos vermelhos, as sentinelas gárgulas de pedra, o vilão um homem verde, pisos de pedra,
  elevador de madeira, terminal um atril, e a máquina do vilão a fachada de uma abadia com rosácea que acende.
- Site: TRY e manager com o firmware novo, release 0.2.0 no instalador, `pxart.js` gerado da arte do firmware.
- Falta para a Fase 5 (a abadia de efeitos): renomear os efeitos (CHOIR, CRYPT, NAVE, MOTH, BRAZEN HEAD, WYRM,
  PALIMPSEST, CANDLE) e redesenhar as salas da torre; a tela SENDS ainda tem dois retângulos escuros da arte antiga.
- Próximo: Fase 3, os motores (SHAWM, HURDY, PSALTERY, BELLS, TABOR/NAKERS) no lugar do SID.

**2026-11-29, Fase 3 concluída (versão 0.3.0 beta, `FM-1_941000300`):**
- **Cinco instrumentos** em `core/voice/quad/mm_engines.c`, escolhidos pelo CHIP do som (0 e 1 continuam o SID):
  SHAWM (palheta dupla: escorregão de afinação no ataque, vibrato que chega devagar, formante da campânula, sopro),
  HURDY (serra da roda com breu, bordão uma oitava abaixo, o "cão" zumbindo forte no golpe), PSALTERY (8 parciais
  ressonantes de corda rígida, o ponto do dedilhado), BELLS (parciais inarmônicos), TABOR (pele com queda de afinação e
  bordão de tripa que chocalha). Sem linhas de atraso (o pool não tem espaço): osciladores, ressoadores de dois polos
  e filtros de estado variável. O resto da voz (envelope, velocity, LFOs, CRUSH, LEVEL, sends) continua igual.
- **Toque natural** (regra do RIDDIM): cada nota varia afinação (±5 a ±10 cents), volume, ataque e timbre a partir
  de uma semente; a força muda o timbre (nota forte mais brilhante), não só o volume.
- Num instrumento os knobs PW 1, 2, 3 se chamam TONE, AIR e BODY no editor.
- **14 sons de fábrica** novos no lugar dos sons de espião e das palavras mudas: SHAWM, BOMBARDE, HURDY-GURDY, HURDY
  DRONE, PSALTERY, HARP, BELLS, CHIME, CARILLON, TABOR, NAKERS, FRAME DRUM, REED DRONE, SNARE TABOR.
- **Teste host** `core/tests/test_mm.c` (36 checks): nível próximo do SID, para depois de soltar, afinado (menos de
  25 cents), duas notas iguais diferentes, mesma semente igual, nota forte mais brilhante, custo. **Custo medido:
  cerca de metade de uma voz SID** em cada instrumento. Falta medir no aparelho.
- Memória: o motor custa ~5,8 KB de flash e 1,6 KB de pool. Livres agora: flash 12.968 B, pool 14.624 B.
- Site: seção "The firmware's instruments" com uma frase de cada instrumento tocada pelo código do firmware
  (`site/sounds/*.m4a`), release 0.3.0, emuladores recompilados.
- Próximo: Fase 4 (o canto de formantes e o leitor de latim) ou Fase 6 (padrões de fábrica medievais: o demo ainda é o
  da base). O SID ainda está no firmware; sai quando os sons e padrões de fábrica forem todos medievais.

**2026-11-29, Fase 4 concluída (versão 0.4.0 beta, `FM-1_941000400`):**
- **O canto** em `core/voice/say/say.c`, no lugar do SAM e com a mesma interface e o mesmo cache: voz masculina com
  pulso glotal, vibrato que chega tarde e uma leve instabilidade, três ressoadores de formante que deslizam de som em
  som, consoantes como ruído e oclusões, vogais longas como no cantochão. Renderiza no tempo livre do app em duas
  passadas (a primeira mede, a segunda escreve 4 bits direto no cache, sem buffer: a RAM não tem espaço). Determinístico.
- **Leitor de latim eclesiástico**: c antes de e/i como "tch", g antes de e/i brando, qu = kw, ae/oe = e, ph = f, th = t,
  ch = k, x = ks, gn = nh, ti + vogal = tsi, h mudo, consoantes dobradas mais longas. As palavras aleatórias do SAY são
  lidas do mesmo jeito.
- SPEED (maior = mais lento), PITCH, THROAT e MOUTH moldam a voz; a palavra segue o ROOT (canta uma oitava abaixo dele).
- **54 palavras em latim** em seis bancos: MASS, HOURS, HELL, BEASTS, SAINTS, COUNT (`core/voice/sid/mm_vox_data.h`).
- Testes: os de fala e da palavra pelo filtro voltaram (`test_app` 117), e o `test_mm` confere que as 54 palavras são
  cantadas dentro do limite (37 checks); grava uma frase cantada.
- As falas da tela (THE VOICE) continuam mudas.
- Memória: o cache voltou à região de código em RAM (3,9 KB livres nela); flash livre 8.648 B.
- Site: o canto na seção "The firmware's instruments", release 0.4.0, emuladores recompilados.
- Próximo: Fase 6 (padrões de fábrica medievais) e Fase 5 (a abadia de efeitos).

**2026-11-29, Fase 6 (padrões) concluída (versão 0.5.0 beta, `FM-1_941000500`):**
- **Música de demonstração medieval** em `core/seq/demo.c`: uma estampie a 108 BPM em ré dórico, dois compassos por
  padrão. A01 INTRO (bordão da sanfona, saltério esparso, sinos, canto KYRIE .. ELEISON), A02 ESTAMPIE (+ tabor e
  nakers, saltério cheio, a melodia na charamela, parte A), A03 DUCTIA (parte B, acordes invertidos, rufo em ratchets
  no último tempo), A04 FULL (tudo, ALLELUIA .. AMEN, a quinta dos sinos).
- **Músicos, não máquina**: cada parte com micro-timing próprio (tabela fixa, nunca igual duas vezes no compasso) e
  força variando de nota a nota, além da variação de cada instrumento.
- O tabor é o som da track 1 (os nakers são notas mais agudas com BODY travado); nenhum som do pool é travado
  (`QD_DEMO_DRUMS` zerado). Mix: sala de pedra em tudo, canto e sinos mais ao fundo. Volume igualado ao da música
  antiga (pico −8 dBFS, sem clipping, medido no `render_audio`).
- Testes do `test_app` ajustados ao andamento (108) e ao som da track 1; 117 passando.
- Site: trecho de 22 s da música (`site/sounds/estampie.m4a`), release 0.5.0, emuladores recompilados.
- Ainda da base: a maior parte dos sons de fábrica (SID), o SID, e a abadia de efeitos (Fase 5).

**2026-11-29, Fase 5 concluída (versão 0.6.0 beta, `FM-1_941000600`):**
- **A abadia de efeitos**: os oito efeitos com os nomes das salas no aparelho, nos rótulos dos knobs, no MIX e no
  manager: CHOIR (chorus), CRYPT (echo), NAVE (reverb), MOTH (crush), BRAZEN (ring mod; "BRAZEN HEAD" não cabe nos
  rótulos), WYRM (warp), PALIMPSEST (glitch), CANDLE (o antigo TV).
- **CANDLE** virou uma vela num nicho de pedra: acesa com o send, TONE muda a cor da chama, HUM a faz tremular, DRIVE a
  altura e o brilho. As outras salas já usam o elenco medieval (gárgula, monge, diabinho); a SENDS mostra a fachada sem
  os retângulos escuros.
- O som dos efeitos não mudou (só nomes e desenhos). Ajustes de caráter (nave mais longa, vela com tremolo) ficam
  para depois de ouvir no aparelho.
- O guia `PLAYING.md` ainda usa os nomes antigos dos efeitos e dos personagens: revisar na Fase 7.
- Próximo: Fase 7 (site e guia em inglês, testes no FM-1, release 1.0 e envio ao Hub) e trocar os sons SID de fábrica
  que sobraram.

**2026-11-29, Fase 7 (parte no computador):**
- O guia `PLAYING.md` agora é o do MEDIEVAL MONSTERS SOUNDS: as telas (o título, o FÓLIO, a ABADIA, as cenas com o
  elenco medieval), novas seções sobre os instrumentos (CHIP, TONE/AIR/BODY), o canto (as 54 palavras, a leitura em
  latim) e a música de demonstração; os efeitos com os nomes novos em todo o guia.
- **Release assinada para o Hub**: `release.yml`, `firmware/hub_build.sh` e `firmware/release.py` da base de volta,
  com os nomes, a identidade `FM-1_941` e as URLs daqui, sem a parte do RemoteFM1. `CHANGELOG.md` com as versões até
  aqui. Conferido: `hub_build.sh --check` bate com o `site/firmware/0.6.0` e `release.py --notes` imprime as notas.
- **Cuidado anotado** em `docs/RELEASE.md`: o Mac não gera os mesmos bytes que o GitHub (Raqm do Homebrew), então os
  arquivos da release vêm do artefato do próprio workflow.
- `docs/TEST-1.0.md` (o que testar no FM-1) e `docs/HUB-SUBMIT.md` (o formulário do Hub, em rascunho).
- **Falta, com você e o aparelho:** a lista do `docs/TEST-1.0.md`; depois a release 1.0 pelo `docs/RELEASE.md` e o
  envio ao Hub. Também ficam para depois: trocar os sons SID de fábrica que sobraram e tirar o SID.
