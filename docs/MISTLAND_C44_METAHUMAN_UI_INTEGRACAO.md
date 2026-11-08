# MistLand — C44: ligar editor de personagem ao contrato MetaHuman C43

## Motivo

O C43 (commit `46b91f5`) já entrou na main com `FMistLandAppearanceProfile` e `UMistLandAppearanceComponent`, para corpo inteiro MetaHuman, rosto/corpo, cores reais e morph bindings. Este commit **reaproveita exatamente essa estrutura** e conecta a UI C41 ao componente, sem declarar outro formato de aparência, sem renomear assets e sem branches.

## Implementado

- `SMistLandCharacterFrontEnd` possui uma instância de `FMistLandAppearanceProfile` e um delegate `FMistLandAppearanceEdited`. Sempre que o jogador mexe em presets faciais e corporais, tons de pele/cabelo ou sliders, emite os dados atuais. Sexo/corpo seleciona `BaseBodyId=Auriel_Male` ou `Auriel_Female` como **ID lógico**, não como path de asset pronto.
- Controles de rosto e corpo usam IDs duráveis `C00_00` até `C07_NN`, independentes de texto na interface. A categoria Corpo (C05) vai para `BodySliders`; as demais categorias mapeáveis vão para `FaceSliders`. O ajuste `C00_07` é `AgeAppearance`.
- `GameInstance` recebe eventos apenas no frontend local, encontra um ator com `MistLandAppearanceComponent` no mundo e chama `ApplyAppearance` nele. Guarda ponteiro fraco do componente para não varrer o nível após o primeiro encontro. **Não cria um ator fictício** quando não encontra nenhum.
- `MistLandAppearanceComponent.cpp` passou a confirmar a existência do morph target na malha antes de aplicar `SetMorphTarget`. Continua sendo responsabilidade do editor configurar `MorphBindings` e `ColorBindings` para os assets reais; nada é criado em memória para disfarçar a ausência.
- `FMistLandAppearanceProfile` e o componente são os mesmos do C43. Não afetamos LoginServer, banco de autenticação, atualizações, slots VIP, regras de criação, jogo em mundo nem Dedicated Server.

## Como preparar a personalização verdadeira no UE 5.8

1. Instalar/ativar MetaHuman Creator e criar `MH_Auriel_Female_Base` e `MH_Auriel_Male_Base` como modelos **de corpo inteiro**, preservando o estilo anatômico das folhas aprovadas.
2. No Editor MetaHuman, definir os detalhes pelo Head & Body / Body Params / Blender ou DCC quando necessário; criar variações faciais com mesmos requisitos topológicos/rig. Escolher `UE Optimized` no Assembly.
3. Criar um Blueprint derivado do personagem montado e adicionar `MistLandAppearanceComponent` (ou versão BP dele com `OnAppearanceAssetChoicesChanged` implementado). Atribuir `FaceMesh` e `BodyMesh` reais, names dos morph targets, curvas min/max e parâmetros do material de skin/eyes/hair.
4. Construir e salvar um mapa frontend do MistLand com câmera e cenário 3D. O mapa `/Engine/Maps/Entry` que usamos agora é da própria Engine e não contém avatar — portanto, **não há como exibir a geometria das referências hoje apenas com estes commits**. Quando o mapa novo existir, apontaremos a sequência do boot para ele.
5. A partir da cena real, testar slider por slider com `SkeletalMesh` e `RigLogic` em execução; se RigLogic sobrescrever valores, fazer integração apropriada no Animation Blueprint/Control Rig sem declarar o morph aplicado. A UI ainda mostra parâmetros que dependem de morph/asset real.
6. Não salvar um novo personagem no banco até a API autoritativa estar pronta; persistir perfil validado em banco de gameplay, nunca no `mistland_auth`.

## Otimização

- Primeiro personagem isolado: `UE Optimized High`, com materiais/texturas apropriados e LODSync.
- Mundo: `UE Optimized Medium/Low` e redução de facial animation/correctives por distância; cabelos com cards, limitações de física para outros jogadores.
- Para muitos jogadores, estudar MetaHuman Crowd 5.8 **experimental**, sem obrigar o projeto a depender dele.
- Evitar MetaHuman Cine como padrão em todos os avatares do MMORPG; medir CPU, GPU, VRAM e draw calls em uma cena de cidade real.

## Status

Publicação do C++ de integração apenas; não foi compilado nesta sessão e não importa os MetaHumans. A criação de assets `.uasset` e o mapa real serão feitas e verificadas com o Unreal Editor local. Não foram feitos testes paralelos nem criadas ramificações.
