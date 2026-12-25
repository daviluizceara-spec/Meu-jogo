# Tecnologias para o protagonista em repouso

**Decisão no commit de referência 07eb085.** Manter o desenho aprovado, a geração dos quadros em C++ fora do jogo, a compactação LZ4 e a reprodução SDL2. Nenhuma biblioteca adicional tem ganho demonstrado para este ciclo. Não há nova dependência de execução ou mudança no PKG.

## Evidência e limites

- O [teste Linux](teste-linux.txt) registrou 450 comparações RGB sem diferença. Para 150 poses em 2,5 segundos, a versão otimizada usa 23,69 MiB de dados e buffers. O custo médio de decodificação foi 0,179 ms por apresentação nessa execução. O orçamento total a 60 Hz é 16,67 ms.
- O [ensaio de atlas](Metricas.md) mediu 1,11 ms por apresentação com quatro atlas e 1,48 ms com textura dinâmica. O ganho de 0,37 ms custou 160,47 MiB de texturas contra 1,07 MiB e elevou a preparação de 0,48 para 109,83 ms. Esses valores de textura são separados dos dados e buffers de CPU. O ensaio usou OpenGL via llvmpipe em Linux. Não mede a GPU do console nem o desempenho do TexturePacker.
- O [jogo](../main.cpp) tenta aceleração em Windows e usa superfície por software no PS4. O [Makefile](../Makefile) usa C++14 e OpenOrbis v0.5.4. A presença de uma API no SDK comercial da Sony não comprova disponibilidade no OpenOrbis.
- Teste novo de cabeçalhos com C++14 e compilação sem gerar binário. O trecho abaixo passou no LLVM-MinGW x64 com SDL 2.32.4. O Clang 19 para x86_64-pc-freebsd12-elf com os headers do OpenOrbis e SDL 2.0.9 acusou os dois identificadores como ausentes. A inspeção de libSDL2.a com nm também não encontrou essas funções. O SDL2 documenta [RenderGeometry](https://wiki.libsdl.org/SDL2/SDL_RenderGeometry) e [RenderGeometryRaw](https://wiki.libsdl.org/SDL2/SDL_RenderGeometryRaw) desde 2.0.18.

```cpp
#include <SDL2/SDL.h>
auto triangles = &SDL_RenderGeometry;
auto raw = &SDL_RenderGeometryRaw;
```

Foi verificada a disponibilidade dessas APIs. Não foram compilados os pacotes candidatos completos. As estimativas de esforço e custo abaixo são qualitativas. A execução física no PS4 permanece pendente.

## Animação e ferramentas gráficas

| Opção e licença | Windows e dependências | PS4 com OpenOrbis | Custo e decisão |
|---|---|---|---|
| [Spine C++ e SDL 4.3](https://github.com/EsotericSoftware/spine-runtimes/tree/4.3/spine-sdl) | Núcleo C++, dados exportados na versão correspondente e adaptador SDL2. Os headers locais oferecem a API usada. O CMake de exemplo baixa outra SDL por padrão. | O [adaptador](https://github.com/EsotericSoftware/spine-runtimes/blob/4.3/spine-sdl/src/spine-sdl-cpp.cpp) chama SDL_RenderGeometry. O núcleo isolado exigiria outro renderizador. | Alto. Seria preciso refazer o esqueleto e validar a fidelidade. Pode poupar texturas entre muitos clipes, mas adiciona cálculo de poses, malhas e composição. A [licença própria](https://github.com/EsotericSoftware/spine-runtimes/blob/4.3/LICENSE) condiciona distribuição e uso ao licenciamento do editor e exige avisos. Descartado. |
| [DragonBonesCPP](https://github.com/DragonBones/DragonBonesCPP) · MIT para o runtime | Biblioteca comum C++ com exemplos para SFML e Cocos2d-x. Não encontrei adaptador SDL2 oficial no repositório. Verificar à parte os termos e disponibilidade do editor. | Exigiria portar o núcleo, ler dados e atlas, implementar mistura, recorte e desenho de malhas. Mesma lacuna de geometria para malhas livres. | Alto. A composição de muitas peças em software tem custo incerto. O sprite atual precisaria de nova preparação. Não migrar. |
| [TexturePacker](https://www.codeandweb.com/texturepacker/licenses-comparison) · proprietário | Ferramenta externa no Windows. Essential é gratuita para uso não comercial e limita recursos. Para uso comercial, prever licença adequada. | Os dois alvos podem consumir as páginas PNG e metadados convertidos previamente. Não se instala o editor no PS4. | Médio. Um único sprite já requer uma chamada de desenho. Agrupar poses uniformes pouco ajuda e não reduz por si só o volume dos pixels residentes. |
| [rectpack2D](https://github.com/TeamHypersomnia/rectpack2D) · MIT | Alternativa gratuita em C++ para empacotar retângulos na preparação dos dados. Requer código próprio para montar as páginas e gravar pivôs, margens e metadados. | Funciona como ferramenta externa. Apenas o resultado precisa ser consumido pelo SDL2 de cada alvo. | Baixo a médio. Preferível para imagens de tamanhos variados se houver desperdício medido. Para o idle de recorte uniforme, manter [pack.cpp](../tools/pack.cpp). |
| [Effekseer](https://github.com/effekseer/Effekseer) · MIT | Editor e runtime com renderizadores como Direct3D ou OpenGL. Uma janela SDL2 pode hospedar o contexto, mas a superfície atual não disponibiliza essa integração. | Não foi identificado um backend público pronto para esta via OpenOrbis. Seria preciso integrar dispositivo gráfico, recursos e shaders ou pré-renderizar. | Alto. Partículas sobrepostas aumentam o trabalho por pixel. Sem efeitos no escopo aprovado. |
| [Dear ImGui](https://github.com/ocornut/imgui) · MIT | C++ com integração de eventos SDL2 e [renderizador SDL2](https://github.com/ocornut/imgui/blob/master/backends/imgui_impl_sdlrenderer2.cpp). Adequado para um painel interno em Windows com a SDL atual. | O renderizador usa SDL_RenderGeometryRaw, ausente. O adaptador de eventos sozinho não desenha a interface. | Médio no PC, alto no console. Fontes e listas de desenho custam mais que o contador existente. Reservar ao PC se houver necessidade de inspecionar várias propriedades. |

## Demais subsistemas

| Opção e licença | Windows e dependências | PS4 com OpenOrbis | Custo e decisão |
|---|---|---|---|
| [LDtk](https://github.com/deepnight/ldtk) · MIT | Editor Windows independente da SDL. O [formato JSON](https://ldtk.io/json/) permite converter níveis e referências a imagens no computador de desenvolvimento. | Consumir dados já convertidos evita levar editor ou parser JSON para o console. Seria necessário definir carregamento e desenho próprios nos dois alvos. | Médio. Boa opção aberta para avaliar quando mapas forem autorizados. Medir memória por sala e tempo de transição nessa etapa. |
| [Box2D 3.1.1](https://github.com/erincatto/box2d/tree/v3.1.1) · MIT | Biblioteca [C17](https://github.com/erincatto/box2d/blob/v3.1.1/src/CMakeLists.txt) com API C utilizável pelo C++14. Independente da SDL2. | Compilar separadamente para o alvo e verificar atomics, SIMD, alocação e ligação. Não presumir compatibilidade com o SDK. | Médio a alto. O custo depende dos corpos, contatos e subpassos. Sem controlador personalizado no repositório, não há base para declarar superioridade. Só decidir após comparar precisão, estabilidade e pior tempo por passo em cenários equivalentes autorizados. |
| [miniaudio](https://github.com/mackron/miniaudio) · [MIT-0 ou domínio público](https://github.com/mackron/miniaudio/blob/master/LICENSE) | C com implementação em uma unidade de compilação. Suporta WASAPI no Windows. Pode operar sem gerenciar o dispositivo. | Não foi identificado backend OpenOrbis pronto. Se necessário, testar decodificação e mixagem com saída por SDL_OpenAudioDevice, presente no arquivo estático. A saída real não foi validada. | Médio. Usar um único dono do dispositivo. Comparar latência, uso da CPU e falhas de buffer com SDL2 puro antes de adotar. O idle é silencioso. |
| [EnTT](https://github.com/skypjack/entt) · MIT | Biblioteca de cabeçalhos independente da SDL. O ramo main consultado pede C++20. O projeto usa C++14 nos dois alvos. | Validar a biblioteca padrão e o compilador antes de trocar o padrão ou fixar uma versão anterior compatível. | Médio a alto. Iteração sobre muitos componentes pode melhorar a localidade dos dados. Uma única entidade não justifica a migração de arquitetura. |

## Critério de revisão

Manter este resultado até a avaliação no console. Se houver queda de cadência, medir primeiro a decodificação, a cópia da superfície e a apresentação separadamente no PS4. Um gargalo de apresentação não justifica trocar a animação. Preservar os avisos de licença das versões adotadas e revisar dependências de terceiros antes de qualquer distribuição.
