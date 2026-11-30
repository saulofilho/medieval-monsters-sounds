# Formulário do FM-1 Firmware Hub

<https://thefirmwarehub.com/submit/>, regras em <https://thefirmwarehub.com/fmhub.md>. Quem preenche e envia é o
autor. Regras relidas em 2026-11-30.

## Antes de enviar

- [x] **Identidade:** `FM-1_941` no código (`firmware/app/fm1.toml`), livre no catálogo em 2026-11-27.
- [x] **`fmhub.json`** na raiz (descrição, play, editor, imagem, cor, `sounds`).
- [x] **Release assinada** no GitHub: v1.0.0, 2026-11-30 (`docs/RELEASE.md`).
- [x] **No FM-1** (`docs/TEST-1.0.md`): a 1.0.0 instalada a partir do **V15 oficial**, de volta ao V15 e de novo
      (2026-11-30); a partir de **outro firmware** (BAILE) com a 0.6.0.
- [x] **`sounds`**: `"none – all synthesised"` (o formato do Hub para quem não traz samples; o repositório não tem
      .wav/.aif/.flac/.mp3/.ogg/.syx/.sf2). É a declaração do autor: conferir antes de marcar a caixa dos sons.
- [x] **Imagem do card**: quadrada, 240..1024 px, até 300 KB: `site/img/title.png` (240×240, a tela de título).
- [x] **Flash UC25HQ80** (JEDEC 0xB36014, FM-1s novos): o app aceita os dois (`firmware/build.py`, patch de
      `device/main_fm1.c`); o carregador de atualização não confere o chip.
- [x] **Depois de enviar** (2026-11-30, código `hub-1f796971`): abrir o link de confirmação no e-mail do Hub; pôr o código curto em `fmhub.json` como
      `"verify": "hub-…"`, push, e **Check again** na página de status.

## Os campos

**For which device?**

    M-VAVE FM-1

**Repository**

    https://github.com/saulofilho/medieval-monsters-sounds

**Name of the firmware**

    MEDIEVAL MONSTERS SOUNDS

**Your name, as it should appear**

    saulofilho

**Your address:** o e-mail do autor, digitado por ele.

**What it is, in one line** (até 160)

    A medieval bestiary groovebox: shawm, hurdy-gurdy, psaltery, bells, tabor and a Latin chant, played by the monsters in an illuminated book's margins

**How you tested it** (até 600): preencher com o que foi feito de verdade, apagando o que não foi.

    On a real FM-1, with the signed 1.0.0 release (mmsounds-1.0.0.fwsc): installed from the official V15, left to V15 and installed again; it answered FM-1_941010000 each time. Earlier builds were also installed from another community firmware (BAILE, FM-1_808130). On the 0.6.0 beta the demo song played through with no overruns, the main core about 57 % busy.

**Anything Sven should know** (até 2000)

    MEDIEVAL MONSTERS SOUNDS is an MPL-2.0 fork of a FIZZ-based FM-1 groovebox by Michael P Jones (Quixotic7), on fm1-base and felucca-bsp; credits and licences are in LICENSING.md. It has its own identity (FM-1_941), store and SysEx, and keeps the base's update loader. Its five instruments (shawm, hurdy-gurdy, psaltery, bells, tabor) and its Latin chant are synthesised in the firmware: no samples. The SID model (fm1-sid, BSD-2-Clause) is still there for the remaining SID sounds. The audio on the site is rendered by the firmware's own code. Releases are built and signed on GitHub with zvenson/fm1-build@v1. The screen, site and guide are in English.

**As duas caixas** (testado; direitos dos sons): marcar só quando forem verdade.
