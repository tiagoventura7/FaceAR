# Face AR — plugin FFGL para Resolume Arena / Avenue

![Face AR](docs/banner.png)

🇬🇧 [English version](README.en.md)

Efeito que deteta rostos no vídeo (câmara, NDI, clip…) e coloca acessórios que seguem a cara: orelhas, óculos, boné, coroa, máscara, nariz de palhaço, bigode, ou os teus próprios PNG.

**Natal e Ano Novo:** gorro de Pai Natal, gorro de duende, chifres e nariz de rena, barba de Pai Natal, tiara de azevinho, laço de presente, chapéu de festa, óculos 2027, cartola dourada e tiara de estrelas.

Todos os acessórios incluídos (os de fundo verde são de Natal e Ano Novo):

![Acessórios](docs/accessories_pt.png)

- Windows (`FaceAR.dll`, 64 bits) e macOS (`FaceAR.bundle`, universal Apple Silicon + Intel)
- Sem dependências externas: deteção com [libfacedetection](https://github.com/ShiqiYu/libfacedetection) (CNN em CPU, 5 pontos faciais), compilada dentro do plugin
- A deteção corre numa thread própria e não bloqueia o render; o Resolume continua a correr à velocidade normal
- Vários rostos em simultâneo; segue a inclinação da cabeça e, com a perspetiva 3D, também a rotação para os lados e para cima/baixo

## Instalar

| Sistema | Copiar para |
|---|---|
| Windows | `Documentos\Resolume Arena\Extra Effects\FaceAR.dll` |
| macOS | `~/Documents/Resolume Arena/Extra Effects/FaceAR.bundle` |

Reinicia o Arena. O efeito aparece como **Face AR** em *Effects*. Aplica-o à layer ou ao clip da câmara.

**macOS:** o bundle não está notarizado. Se o Resolume não o carregar, corre uma vez:
`xattr -dr com.apple.quarantine ~/Documents/Resolume\ Arena/Extra\ Effects/FaceAR.bundle`

## Parâmetros

A interface está em português e inglês. Em **Idioma = Auto** usa o idioma do sistema operativo. Os nomes abaixo são os da versão portuguesa.

| Parâmetro | O que faz |
|---|---|
| Acessorio | Escolhe o acessório (incluídos + os da tua pasta) |
| Tamanho | 0.25x – 4x (centro = 1x) |
| Posicao X / Y | Desloca o acessório, em distâncias entre olhos (±2) |
| Rotacao | Rotação extra, ±90° |
| Opacidade | Transparência do acessório |
| Max. rostos | Quantas caras recebem acessório (1–8), as maiores primeiro |
| Sensibilidade | Mais alto deteta caras mais difíceis, mas com mais falsos positivos |
| Suavizacao | Mais alto = menos tremido, mais atraso |
| Resolucao detecao | 256–640 px. Mais alto apanha caras pequenas/longe, gasta mais CPU |
| Mostrar pontos | Mostra os 5 pontos detetados (útil para afinar) |
| So acessorios | Saída só com os acessórios em fundo transparente, para usar noutra layer |
| Perspetiva 3D | 0% = acessório colado à imagem (2D). 100% = acompanha a rotação da cabeça para os lados e para cima/baixo, com perspetiva (o lado mais afastado encolhe, os chapéus deslocam-se com a cabeça). Omissão 80% |
| Idioma | Auto (segue o idioma do sistema), Português ou English |
| Pre-visualizacao | **Ao selecionar** (omissão): ao escolher um acessório aparece a miniatura no canto inferior esquerdo durante 2,5 s. **Galeria**: mostra todos os acessórios numa grelha, pela ordem da lista, com o escolhido destacado. **Desligada**: nada |

⚠️ A pré-visualização é desenhada na saída do efeito, por isso também aparece no ecrã do público. Num espetáculo ao vivo põe **Pre-visualizacao = Desligada** (ou usa a galeria só para preparar). O FFGL não permite mostrar imagens dentro da lista de parâmetros do Resolume.

### Perspetiva 3D

Com a cabeça virada, o acessório inclina-se em perspetiva e os chapéus acompanham o centro da cabeça:

![Perspetiva 3D](docs/perspective_pt.png)

### Pré-visualização

| Ao selecionar | Galeria |
|---|---|
| ![Miniatura ao selecionar](docs/preview_card.png) | ![Galeria](docs/preview_gallery.png) |

*Imagens geradas pelo próprio plugin (as caras são ilustrações).*

## Acessórios personalizados

Cria a pasta **`Documentos/FaceAR`** (Windows) ou **`~/Documents/FaceAR`** (macOS) e põe lá PNG com transparência. Aparecem no fim da lista *Acessorio*, depois dos de Natal/Ano Novo, depois de reiniciar o Arena (ou de voltar a adicionar o efeito).

Por omissão, o centro da imagem fica entre os olhos, com 2,5× a distância entre olhos de largura. Para afinar, cria um `.txt` com o mesmo nome do PNG (ex. `chapeu.png` + `chapeu.txt`):

```
ancora  = olhos      # olhos | nariz | boca
ponto   = 0.5 1.0    # ponto da imagem (0-1, a partir do canto superior esquerdo) que fica na âncora
posicao = 0 -1.1     # deslocamento em distâncias entre olhos (Y negativo = para cima)
largura = 3.0        # largura da imagem em distâncias entre olhos
profundidade = 0.8   # opcional: ponto de rotação atrás da cara (0 = no plano da cara, ~0.8 = centro da cabeça)
```

Se não indicares `profundidade`, os acessórios colocados acima das sobrancelhas (chapéus, orelhas, tiaras) rodam à volta do centro da cabeça e os restantes à volta do plano da cara.

Exemplo para um chapéu: `ponto = 0.5 1.0` (base da imagem) e `posicao = 0 -1.1` (um pouco acima das sobrancelhas).

## Compilar

Requer CMake ≥ 3.20 e git. As dependências (SDK FFGL da Resolume e libfacedetection) são descarregadas automaticamente.

**Windows** (Visual Studio 2022):
```
cmake -S . -B build -A x64
cmake --build build --config Release
```
→ `build/Release/FaceAR.dll`

**macOS** (Xcode Command Line Tools):
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
codesign --force --deep --sign - build/FaceAR.bundle
```
→ `build/FaceAR.bundle` (universal)

**GitHub Actions:** o workflow em `.github/workflows/build.yml` compila as duas versões a cada push. Com uma tag `v*` cria uma release com o `.dll` e o `.bundle`.

Opção `-DFACEAR_AVX2=OFF`: em x86_64 a deteção usa AVX2 por omissão (≈3,5× mais rápida). CPUs sem AVX2 (Intel anteriores à 4.ª geração/Haswell, como a série i7-2xxx) precisam da versão sem AVX2, senão o Resolume fecha ao carregar o efeito. O workflow gera as duas versões de Windows; instala só uma (o nome do ficheiro tem de ficar `FaceAR.dll`).

Para mudar ou acrescentar acessórios incluídos: edita `tools/make_assets.py` (precisa de `pillow`) e corre `python tools/make_assets.py`. Isto regenera `assets/*.png` e `src/BuiltinAssets.h`.

## Desempenho (CPU, uma thread, 16:9)

| Resolução de deteção | com AVX2 | sem SIMD |
|---|---|---|
| 256 px | ~6 ms | ~19 ms |
| 384 px (omissão) | ~11 ms | ~40 ms |
| 512 px | ~18 ms | ~65 ms |
| 640 px | ~30 ms | ~117 ms |

Medido num CPU x86 de servidor; noutras máquinas os valores variam. O tempo de deteção não abranda o render: só define quantas vezes por segundo a posição dos rostos é atualizada (a 11 ms, cerca de 90 vezes).

Em Apple Silicon a deteção usa NEON.

## Limitações

- A rotação da cabeça é estimada só a partir de 5 pontos (olhos, nariz e boca). Funciona bem até cerca de 45° para os lados e 30° para cima/baixo; os acessórios são imagens planas inclinadas em perspetiva, não modelos 3D.
- Os acessórios ficam por cima de tudo, sem oclusão (o cabelo não tapa as orelhas, por exemplo).
- Deteta rostos razoavelmente de frente, até ±60° aproximadamente.

## Licenças

Código deste plugin: livre para usar e modificar. Inclui libfacedetection (BSD 3-Clause), FFGL SDK (BSD) e stb_image (domínio público). Ver `third_party/licenses`. Os acessórios incluídos são desenhos originais gerados por `tools/make_assets.py`.
