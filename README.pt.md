# MEDIEVAL MONSTERS SOUNDS

[![Disponível no FM-1 Firmware Hub](https://img.shields.io/badge/FM--1%20Firmware%20Hub-dispon%C3%ADvel-2ea44f)](https://thefirmwarehub.com/firmware/medievalmonsterssounds/)

*[Read in English](README.md)*

**Uma groovebox de bestiário medieval para o M-VAVE FM-1.** Os monstros das margens de um livro iluminado tocam a
banda: charamela, sanfona de roda, saltério, sinos, tabor e um canto em latim, com locks de som por passo e uma abadia
de oito efeitos. Livre e de código aberto (MPL-2.0). O FM-1 continua com o hardware dele; isto troca o que roda nele, e
dá para voltar ao firmware da M-VAVE quando quiser. O firmware, o site e o guia são em inglês.

**Site:** <https://saulofilho.github.io/medieval-monsters-sounds/> ·
**[Experimentar no navegador](https://saulofilho.github.io/medieval-monsters-sounds/try/)** ·
**[Instalar](https://saulofilho.github.io/medieval-monsters-sounds/install/)** ·
**[Manager](https://saulofilho.github.io/medieval-monsters-sounds/manager/)** ·
**[Guia](PLAYING.md)** · **[Mudanças](CHANGELOG.md)**

<p>
<img src="site/img/title.png" width="240" alt="A tela de título: um fólio, a capitular iluminada, as feras na vinha">
<img src="site/img/folio.png" width="240" alt="O FÓLIO: notas como folhas, o passarinho, demônios nos passos com lock">
<img src="site/img/chant.png" width="240" alt="Uma palavra cantada no aparelho: KYRIE">
<img src="site/img/abbey.png" width="240" alt="SENDS: a fachada da abadia">
<img src="site/img/candle.png" width="240" alt="CANDLE: uma chama num nicho de pedra">
<img src="site/img/gargoyle.png" width="240" alt="CLEAR? A gárgula mira">
</p>

## O que faz

### Cinco instrumentos

O **CHIP** de um som escolhe quem toca: **6581** e **8580** são o SID; os outros são os instrumentos medievais,
tocados no lugar do SID, com o resto do som igual (envelope, velocity, LFOs, modulação, CRUSH, LEVEL, sends).

| CHIP | O instrumento | TONE (PW 1) | AIR (PW 2) | BODY (PW 3) |
| --- | --- | --- | --- | --- |
| **SHAWM** | charamela, palheta dupla: a nota entra de baixo, o vibrato chega depois | a aspereza da palheta | o sopro | o vibrato |
| **HURDY** | sanfona de roda: a roda, um bordão uma oitava abaixo, o "cão" zumbindo no golpe | o brilho | o breu e o cão | o bordão |
| **PSALTERY** | saltério, cordas dedilhadas | onde se dedilha | o estalo da palheta | quanto ressoa |
| **BELLS** | sinos, com parciais desafinados entre si | os parciais agudos | a batida | quanto ressoam |
| **TABOR** | o tambor e o bordão de tripa; notas agudas são os nakers | a pele | o bordão | a profundidade |

**Tocado, não maquinado:** cada nota sai um pouco diferente em afinação, volume, ataque e timbre, e uma nota mais forte
é mais brilhante, não só mais alta. Catorze sons de fábrica usam os instrumentos (SHAWM, BOMBARDE, HURDY-GURDY, HURDY
DRONE, PSALTERY, HARP, BELLS, CHIME, CARILLON, TABOR, NAKERS, FRAME DRUM, REED DRONE, SNARE TABOR).

### O canto

A VOX canta: um canto masculino com formantes, vogais longas, vibrato que chega depois. Cinquenta e quatro palavras em
latim em seis bancos, lidas como se lê latim na igreja: **MASS** (Kyrie, Eleison, Christe, Gloria, Sanctus,
Benedictus, Agnus Dei, Credo, Amen), **HOURS** (Alleluia, Hosanna, Domine, Deus, Pater, Ave, Maria, Laudate, Oremus),
**HELL** (Dies irae, Mors, Infernum, Diabolus, Ignis, Tenebrae, Lacrimosa, Requiem, Miserere), **BEASTS** (Draco, Leo,
Basiliscus, Gryphus, Sirena, Centaurus, Unicornis, Serpens, Phoenix), **SAINTS** e **COUNT** (Unus .. Novem). O SAY
canta palavras aleatórias do mesmo jeito. SPEED, PITCH, THROAT e MOUTH moldam a voz; com uma palavra travada em cada
passo, uma track canta uma frase. Cada palavra começa e termina limpa, sem estalo.

### O manuscrito na tela

- **O título**: um fólio de pergaminho onde MEDIEVAL, MONSTERS e SOUNDS caem uma palavra de cada vez, as seis feras
  entram na vinha uma a uma, depois a tinta escorre e elas saem, em loop (tocando, o título fica inteiro e cada fera
  golpeia na sua vez).
- **O FÓLIO**, a página de edição em repouso: os 16 passos como uma vinha no pé da página. Uma nota é uma folha na haste
  (tão alta quanto a nota, tão longa quanto o gate), o playhead é um passarinho vermelho, um passo com locks tem um
  demônio embaixo, chance é tinta desbotada. As tracks são uma barra de ouro e azurita.
- **A ABADIA**, os efeitos: oito salas, com um send por track: **CHOIR** (chorus), **CRYPT** (eco), **NAVE**
  (reverb), **MOTH** (crush), **BRAZEN** (ring mod), **WYRM** (warp), **PALIMPSEST** (glitch), **CANDLE** (uma chama
  num nicho: tom, zumbido, drive).
- **Um elenco medieval** nas confirmações: um monge, diabinhos vermelhos, gárgulas de pedra, um homem verde.
- As dezesseis cores da tela são pigmentos de iluminura: tinta ferrogálica, branco de chumbo, vermelhão, azurita, ouro,
  verdete, ocre e os outros.

### O sequenciador e o resto

Seis tracks, oito vozes nos dois núcleos do FM-1. Locks por passo (som, palavra, nível, pan, sends), chance, condições,
ratchets, micro-timing, slides e funções de passo; efeitos MIDI por track (arpejador, chance, harmonização, escala);
TOOLS para páginas e padrões inteiros. MIDI por USB e Bluetooth, áudio USB para o computador, USB host para um teclado
MIDI. Quatro projetos e 128 presets seus no aparelho.

### A música de demonstração

Um FM-1 zerado começa com uma estampie a 108 BPM em ré dórico: **A01 INTRO** (o bordão da sanfona, o saltério, os
sinos, o canto: Kyrie .. eleison), **A02 ESTAMPIE** (+ tabor, nakers e a melodia na charamela), **A03 DUCTIA** (a
segunda parte), **A04 FULL** (tudo: Alleluia .. amen). Dá para ouvir, e cada instrumento, no
[site](https://saulofilho.github.io/medieval-monsters-sounds/#hear).

## Instalar e voltar

Pela [página de instalação](https://saulofilho.github.io/medieval-monsters-sounds/install/), no **Chrome ou Edge num
computador** (Web MIDI), com um cabo USB **de dados** direto no computador. Funciona a partir do firmware de fábrica da
M-VAVE e de outros firmwares da comunidade.

- **Faça backup antes.** O firmware guarda parte de si na flash em 0x97000..0xAEFFF, onde outros firmwares guardam
  projetos, presets ou samples: instalar apaga isso.
- Não desplugue enquanto grava. Se for interrompido, plugue de novo e aperte Install: ele continua.
- **Para voltar**, instale o `FM-1.fwsc` da M-VAVE pela mesma página. Projetos e presets salvos aqui ficam na flash,
  mas o firmware da M-VAVE não os lê: faça backup pelo
  [manager](https://saulofilho.github.io/medieval-monsters-sounds/manager/) antes.
- O [manager](https://saulofilho.github.io/medieval-monsters-sounds/manager/) edita sons, padrões e projetos e faz
  backup do aparelho; também roda um FM-1 virtual no navegador.

## Situação

**1.0.0 (2026-11-30).** Testado num FM-1 de verdade antes da release (a beta 0.6.0 e o código da 1.0): instalado a partir do V15 da M-VAVE e de outro
firmware da comunidade, de volta ao V15 e de novo; a música de demonstração toca sem falhas de áudio (núcleo principal
~57 % ocupado, o segundo ~25 %). Conhecido: as falas por cima da mixagem estão mudas, e muitos sons de fábrica ainda são
do SID. O plano e o histórico estão no [PLAN.md](PLAN.md); a lista de teste no aparelho em
[docs/TEST-1.0.md](docs/TEST-1.0.md).

## Compilar e testar

O núcleo é C99 puro, sem chamadas de sistema; os testes e as telas só precisam de um compilador C:

```sh
make -C tools build/test_app && tools/build/test_app     # os testes do app
make -C tools build/test_mm && tools/build/test_mm OUT     # os instrumentos e o canto; OUT/mm-*.wav
make -C tools tour && tools/tour tools/mm/tour.txt OUT     # todas as telas em PNG em OUT/
node tools/make-film.mjs                                   # o filme promocional de 30 s a partir da build web: build/film/*.mp4 (precisa do ffmpeg)
```

O pacote do FM-1 (Docker, toolchain da JieLi, SDK AC79, Pillow 11.1.0 com Raqm):

```sh
git submodule update --init --recursive
python3 firmware/build.py                                  # firmware/app/build/mmsounds-ble.fwsc
```

O resto (as versões para navegador, o site, a release assinada no GitHub para o Firmware Hub) está no
[BUILDING.md](BUILDING.md) e no [docs/RELEASE.md](docs/RELEASE.md).

| Onde | O quê |
| --- | --- |
| `core/` | o núcleo do firmware: sequenciador, telas, vozes (`core/voice/quad/mm_engines.c`: os instrumentos; `core/voice/say/say.c`: o canto) |
| `firmware/` | o porte para o FM-1, o build, o carregador de atualização, as ferramentas de release |
| `art-mm/` | a pixel art (sprites em texto, as fontes); `tools/mm/` leva para o firmware |
| `site/` | o site no GitHub Pages: início, try, install, manager |
| `PLAYING.md` | o guia, botão por botão |

## Licença e créditos

MPL-2.0 ([LICENSE](LICENSE)). O firmware é um fork de uma groovebox MPL-2.0 para o FM-1 de Michael P Jones
(Quixotic7), feita sobre o FIZZ dele, sobre o fm1-base (Charles Vestal) e o felucca-bsp (Leo Kuroshita, Hügelton
Instruments); o modelo do SID vem do fm1-sid (Joakim Eriksson, BSD-2-Clause). Cada parte, seus autores e sua licença:
[LICENSING.md](LICENSING.md).

Os instrumentos e o canto são sintetizados no firmware: nenhum sample. A arte é original, desenhada no espírito das
margens dos manuscritos medievais (a partir de *Medieval Monsters*, de Damien Kempf e Maria L. Gilbert), sem tirar
nada de livro nenhum. Sem vínculo com a M-VAVE.
