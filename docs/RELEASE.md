# Fazer uma release (a 1.0 e as próximas)

O Hub (<https://thefirmwarehub.com>) lê a **release mais nova do GitHub**, e só mostra "Built from source on GitHub"
quando os arquivos foram compilados e assinados pelo workflow compartilhado `zvenson/fm1-build@v1`. O
`.github/workflows/release.yml` faz isso a cada tag `vX.Y.Z`: cria um rascunho, recompila com `firmware/hub_build.sh`,
**confere que os bytes são os mesmos que estão em `site/firmware/X.Y.Z/`** e só então publica.

## O cuidado: os bytes

O pacote compilado no Mac não é igual byte a byte ao do GitHub (as fontes da interface são desenhadas pelo Pillow com
o Raqm, e a versão do Raqm do Homebrew não é a do Ubuntu). Se os arquivos de `site/firmware/X.Y.Z/` vierem do Mac, a
tag falha na conferência. Por isso os arquivos da release vêm **do próprio GitHub**:

1. Escrever as notas em `CHANGELOG.md`, na seção `## Unreleased`.
2. Commit e push do `main`.
3. No GitHub, **Actions → Release → Run workflow**, com a versão (por exemplo `1.0.0`). Isso só compila e assina, sem
   release. No fim, baixar o artefato **packages** (os três arquivos e o `SHA256SUMS`).
4. Pôr os três arquivos em `site/firmware/X.Y.Z/` com os nomes do site (`mmsounds.fwsc`, `mmsounds-xdata.bin`,
   `mmsounds-xdata2.bin`), o `SHA256SUMS` com esses nomes, e a entrada da versão em `site/firmware/releases.json` (a
   primeira da lista, com as notas do `CHANGELOG.md`). `bash firmware/hub_build.sh --check site/firmware/X.Y.Z X.Y.Z`
   confere tudo; `node site/tools/test_install.mjs` também.
5. Mover as notas do `CHANGELOG.md` de `## Unreleased` para `## X.Y.Z (data)`.
6. Commit, **tag `vX.Y.Z`**, push do `main` e da tag. O workflow compila de novo, confere os bytes, assina e publica.

`python3 firmware/release.py X.Y.Z` faz os passos 4 e 5 a partir de uma compilação local: serve para uma beta do site
(não assinada), não para a release que vai ao Hub, pelo motivo acima.

## Depois

- Na página de status do Hub, **Check again** (a identidade `FM-1_941` e o pacote são lidos da release).
- Preencher o formulário (`docs/HUB-SUBMIT.md`).
