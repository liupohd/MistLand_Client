# MistLand - Base / Mundo Construível (Referências Visuais)

**Data:** 22/12/2026  
**Status:** Ideias de referência para a base pessoal e mundos

---

## Referências analisadas

### 1. Shadows URP (etheriondesigns)
- Reel: https://www.instagram.com/reel/DhFSAD3z9z2/
- Mostra sombras de longa distância (até ~150 km) sem destruir o framerate.
- Transição limpa entre grama e penhascos em terreno grande.
- **Aplicação no MistLand:**
  - Virtual Shadow Maps + Lumen no Unreal conseguem o mesmo (ou melhor).
  - A base começa como ilha pequena e o resto do mundo permanece visível com sombras longas.
  - World Partition + Nanite + Landscape + Runtime Virtual Texturing para blending suave de materiais (grama, terra, pedra, penhasco).

### 2. Enshrouded (exploração + construção)
- Reel: https://www.instagram.com/reel/DgsC5EJuOp5/
- Foco: a jornada até achar o lugar pra reformar/construir é tão divertida quanto a construção em si.
- Terreno montanhoso, estética nórdica/cozinha, pontes de madeira, estruturas abandonadas.
- **Aplicação no MistLand:**
  - Mundos culturais têm ruínas e pontos abandonados que o jogador encontra, restaura ao coletar páginas e desbloqueia projetos/materiais pra base.
  - Construção principal concentrada na base pessoal (não livre em todo o mundo).
  - Loop: explorar → achar ruína/PoI → restaurar (páginas) → desbloquear construção/tecnologia na base.

---

## Proposta de integração

| Aspecto | Como fica no MistLand |
|---------|-----------------------|
| Escala visual | Mundo grande com sombras de longa distância (VSM/Lumen). Base começa como ilha pequena. |
| Construção | Principalmente na base pessoal. Estruturas nos mundos culturais são mais restritas (restauração de PoIs). |
| Loop de gameplay | Explorar mundos culturais → coletar páginas e materiais → desbloquear projetos e tecnologias → expandir a base. |
| Estética | Cada mundo cultural tem sua própria (Brasil rústico no início, depois influências dos outros mundos). Base mistura estilos conforme o jogador progride. |
| Não-quadrado | Construção estilizada (não voxel/Minecraft). Máquinas e estruturas no tamanho de móveis. |

---

## Próximos passos sugeridos

1. Definir o tamanho inicial da ilha da base e o raio visível ao redor.
2. Prototipar o sistema de restauração de PoIs (páginas → habitável/restaurado).
3. Listar os primeiros projetos de construção que vêm do mundo Brasil.
4. Validar performance de sombras de longa distância no Unreal 5.8 com o hardware alvo.

---

**Documento de referências visuais para a base/mundo construível.**
