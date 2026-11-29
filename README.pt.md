# MEDIEVAL MONSTERS SOUNDS

*[Read in English](README.md)*

Uma groovebox para o M-VAVE FM-1 em que os monstros das margens de um livro medieval tocam a banda. A tela é um fólio
iluminado: o padrão é a página, e cada track é uma fera da margem com o seu instrumento. A fera só se mexe quando a
track dela soa.

| Fera | Instrumento | Na tela, quando toca |
| --- | --- | --- |
| The Cynocephalus (o povo de cabeça de cão) | SHAWM: palheta dupla com um leve escorregão de afinação em cada nota | sopra a trompa e saem notas da campânula |
| The Monk-Bird (rosto de monge num corpo de ave) | VOX: canto com formantes, latim lido como se escreve | abre o bico e a sílaba aparece em vermelho |
| The Wyvern (o dragão das vidas de santos) | HURDY: o bordão da sanfona e o "cão" que zumbe | cospe fogo nos acentos |
| The Blemmy (rosto no peito) | BELLS: sinos inarmônicos | toca o sino e saem ondas |
| The Snail Knight (o cavaleiro no caracol) | TABOR: tambor com bordão de tripa e nakers | estoca a lança |
| The Hare (a lebre) | PSALTERY: corda pinçada | dedilha o saltério |

- **THE FOLIO**: a página de edição. A capitular iluminada mostra a track, a rubrica vermelha os parâmetros, o canto
  a palavra atual. A vinha do pé da página tem os 16 passos; a folha sobe com a nota, um passarinho vermelho é o
  playhead. Passo com locks ganha um demoninho, chance é tinta desbotada, condição é a mãozinha dos escribas.
- **THE ABBEY**: oito efeitos como salas, com um send por track: NAVE, CRYPT, CHOIR, MOTH, BRAZEN, WYRM,
  PALIMPSEST, CANDLE.
- **Toque natural**: cada nota varia um pouco no tempo, no volume e na afinação, como num músico.
- Locks por passo, chance, condições, ratchets, micro-timing e efeitos MIDI por track; MIDI por USB e Bluetooth,
  áudio USB.

**Site e mood board:** <https://saulofilho.github.io/medieval-monsters-sounds/> (aperte Play), também em [`site/`](site/index.html).

## Situação

**Beta 0.6.0.** O sequenciador, os controles, a plataforma, o instalador e o manager funcionam, com identidade
(FM-1_941), store e SysEx próprios. As telas já são medievais: os pigmentos do manuscrito, o fólio de título, o FÓLIO como página de edição e um
elenco medieval. Os cinco instrumentos já entraram: o CHIP de um som escolhe SHAWM, HURDY, PSALTERY, BELLS ou TABOR (num
instrumento os knobs de PW são TONE, AIR e BODY), com catorze sons de fábrica. O canto em latim canta as cinquenta e
quatro palavras da VOX (Kyrie, Alleluia, Dies irae, Draco ..). A música de demonstração é uma estampie medieval tocada por eles. Os efeitos são as salas da abadia. O que falta está no [PLAN.md](PLAN.md).

## Compilar e testar

O núcleo é C99 puro, sem chamadas de sistema. Os testes e as telas só precisam de um compilador C:

```sh
make -C tools build/test_app && tools/build/test_app   # os testes do app
make -C tools tour && tools/tour tools/mm/tour.txt OUT  # todas as telas em PNG em OUT/
make -C tools build/test_mm && tools/build/test_mm OUT   # os instrumentos: afinação, variação, custo; OUT/mm-*.wav
```

O pacote do FM-1 (Docker, toolchain da JieLi e SDK AC79): ver o [BUILDING.md](BUILDING.md).

```sh
git submodule update --init --recursive
python3 firmware/build.py          # firmware/app/build/mmsounds-ble.fwsc
```

## Licença

MPL-2.0 (ver [LICENSE](LICENSE)). De onde vem cada parte, autores e licenças: [LICENSING.md](LICENSING.md).

A arte é original, desenhada no espírito das margens dos manuscritos medievais. Sem vínculo com a M-VAVE.
