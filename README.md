# Street Fighter X Tekken (PS Vita) para Android

Porte por recompilação estática da versão de PS Vita (PCSE00005, 1.00), feito sobre o Project Nativ (`nativ/`). O código do jogo é
traduzido para C e compilado para arm64; o vídeo passa por Vulkan. Este repositório não contém o jogo: é preciso ter a sua própria cópia.

- Pacote: `io.github.belmantegu.sfxtvita`

## Montar

Requisitos: Linux x86_64, `clang`, Python 3 (com Pillow e fontTools), ffmpeg e o SDK, o NDK e o JDK do Android já instalados;
`tools/setup-android-toolchain.sh` liga o projeto a eles e compila SDL3, zlib e FFmpeg.

1. Coloque o dump descriptografado em `dump-original/app/PCSE00005`.
2. `cd nativ && ./vitarecomp add ../dump-original/app/PCSE00005`: importa, analisa e recompila.
3. Extraia a arte, as fontes e o som para `work/` com `tools/eaf.py`, `tools/gfx_ttf.py` e `tools/awb.py`.
4. Fotografe os fundos do menu para `private/scenes/` (quadros 888 = `title`, 1380 = `menu`, 1968 = `options`):
   `tools/pc_run.sh 2060 12 "700-706:4000,800-806:8,900-906:4000,1000-1006:8,1100-1106:4000,1520-1526:80,1560-1566:4000,1700-1706:4000,1800-1805:10,1840-1845:10,1880-1886:4000"`
5. `tools/port_assets.py .` gera o launcher com a arte, as fontes e o som do jogo.
6. `tools/build-apk.sh`: monta o APK e instala no aparelho ligado por USB.

O jogo vira 490 MB de C, divididos em 64 partes. `tools/lim.sh` roda a compilação com no máximo 3 GB de memória (`LIM_MEM` muda o valor).

## Pastas

| Pasta | O que tem |
|---|---|
| `nativ/packs/PCSE00005` | o que é só deste jogo: launcher, conquistas, botões da tela |
| `nativ/runtime` | o runtime (vídeo, som, controles, arquivos) |
| `tools` | montagem, extração dos arquivos e medição |
| `dump-original`, `private`, `work` | cópia do jogo e o que sai dela; ficam fora do git |

## Medir no aparelho

`tools/phone.sh start`, `press`, `fps`, `shot` e `stop` controlam o jogo pelo adb (porta em `ANDROID_ADB_SERVER_PORT`, padrão 5038).
