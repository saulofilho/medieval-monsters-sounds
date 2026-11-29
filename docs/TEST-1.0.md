# Teste no FM-1 antes da 1.0

O que precisa ser visto num FM-1 de verdade antes de chamar de 1.0. Tudo o que dá para testar no computador já passa
(`test_app`, `test_mm`, `test_bulk`, os testes do site). Anote o resultado de cada item; o que não for feito fica em
branco, não marcado.

Antes de tudo: **faça backup** do que o firmware atual guarda (o MEDIEVAL MONSTERS SOUNDS escreve em 0x97000..0xAEFFF,
onde outros firmwares guardam projetos, presets e samples).

## Instalar e sair

- [ ] Instalar a versão mais nova pela página INSTALL do site, **a partir do V15 oficial** da M-VAVE.
- [ ] Instalar **a partir de outro firmware da comunidade** (qual: ______).
- [ ] O FM-1 responde `FM-1_941XXYYZZ` (a página INSTALL mostra a identidade em "CHECK MY FM-1").
- [ ] **Voltar ao V15** pela mesma página, com o `FM-1.fwsc` da M-VAVE. Depois, instalar o MM SOUNDS de novo.
- [ ] Desligar o cabo no meio de uma instalação, religar e apertar Install de novo: ela continua.

## Som e CPU

- [ ] A música de demonstração (A01 .. A04) toca do começo ao fim sem estalos, engasgos ou notas perdidas.
- [ ] Página **METERS** do Geek Out (HOME segurado → GEEK) com a música tocando: anotar a carga do core 1 (CORE):
      ____ %. Com seis tracks de instrumentos ao mesmo tempo (copiar a A04 e pôr notas em todas): ____ %.
- [ ] Cada instrumento (CHIP: SHAWM, HURDY, PSALTERY, BELLS, TABOR) em acordes de quatro notas: sem estalos.
- [ ] O canto: uma track com WORD (KYRIE, ALLELUIA, BASILISCUS, QUATTUOR) canta a palavra, inteligível o bastante;
      palavras longas não cortam no meio. Anotar como soa: ______.
- [ ] Notas iguais seguidas soam um pouco diferentes (afinação, força), sem soar desafinado.
- [ ] As oito salas da abadia (FX): cada uma muda o som com o send aberto.

## Tela

- [ ] O título (o fólio) anima sem engasgar; com PLAY, as feras golpeiam no tempo.
- [ ] O FÓLIO (EDIT parado): folhas, passarinho, demônios nos passos com lock; a barra das tracks.
- [ ] As cores (pigmentos) ficam como no site: sem faixas ou cores trocadas no quadro de 8 bits.

## Salvar

- [ ] Salvar um projeto e um preset, desligar, ligar: voltam iguais.
- [ ] O manager do site (conectado ao FM-1 por USB) lê a biblioteca, faz backup e restaura.

## Resultado

Versão testada: ______ · data: ______ · o que ficou faltando: ______
