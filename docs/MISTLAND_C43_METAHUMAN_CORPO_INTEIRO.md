# MistLand — C43 | MetaHuman corpo inteiro, personalização e escalabilidade

**Direção visual definida pelo usuário:** duas pranchas base "Auriel" masculina e feminina, mais variações visuais de idade, estilos de rosto e tonalidades de pele. Estas imagens são **referências artísticas**, não arquivos 3D, esqueletos, topologia ou morphs exportáveis.

## Decisão técnica

- Usar **MetaHuman no corpo inteiro**: rosto, cabeça, torso, braços, pernas, mãos e pés; manter padrão de detalhes anatômicos das pranchas. Não usar apenas cabeça MetaHuman sobre corpo genérico.
- Criar **famílias de bases compatíveis** no MetaHuman Creator: masculino/feminino (ou outras bases futuramente), mais presets de rosto, idade aparente e proporções corporais.
- Reaproveitar topologia/rig somente **quando a origem realmente for compatível**. A imagem "mesma topologia" não prova que quaisquer dois MetaHuman exportados aceitem os mesmos morph targets; validar nome/ordem de vértices, rig e materiais no asset real.
- Evitar importar um MetaHuman cinematográfico separado para cada combinação. Os presets serão definições de dados, com variantes mescladas apenas quando os morph targets e materiais realmente suportarem.
- Ligar personalização facial **e corporal** a morph targets exportados ou sistema de montagem de assets compatíveis. O MetaHuman Creator possui controles paramétricos no EDITOR; não supor que sliders internos do Creator existam no jogo empacotado.
- Utilizar o novo pipeline MetaHuman **Collection + Instance** da UE 5.8 como opção modular para roupas, cabelo e presets; assembly runtime de Collections pré-cozidas é possível na documentação oficial, porém **Experimental**. Não tornar o build do MistLand dependente desse recurso antes de validar estabilidade/cook.
- Rota de fallback: **UE Optimized** assembled Blueprint (High para menu close-up; Medium/Low e LODSync no mundo), sem necessidade de API experimental. Não manter duas copies pesadas ao mesmo tempo no mundo.

## Implementação C43 no repositório

1. `MistLandAppearanceTypes.h`: estrutura `FMistLandAppearanceProfile` serializável por Unreal com SchemaVersion, BaseBodyId, FacePresetId, BodyPresetId, aparência de idade, sliders normalizados de rosto e corpo, pele/olhos/cabelo, IDs de cabelo, sobrancelhas, traje e acessórios.
2. `MistLandAppearanceComponent.h/.cpp`: componente nativo `UMistLandAppearanceComponent` adicionável a Blueprint de um MetaHuman real, sem dependência de plugin experimental. Recebe `FaceMesh`/`BodyMesh` importadas, arrays de `FMistLandMorphBinding` (key de slider -> morph asset nomeado, curva mínima/máxima) e `FMistLandColorBinding` (parâmetro real do material). Aplica `SetMorphTarget` e `UMaterialInstanceDynamic::SetVectorParameterValue`; reutiliza MID nas atualizações.
3. Valores inválidos/NaN ficam limitados no cliente, mas **servidor deverá validar novamente** versões de schema, ranges, chaves permitidas, identidade da conta, IDs de assets e slots. Armazenar dados compactos da aparência na base de gameplay associada ao character_id, **nunca no mistland_auth**.
4. O evento Blueprint `OnAppearanceAssetChoicesChanged` permite integrar Collection/Instance, roupas, hair/grooms e acessórios quando as bases reais estiverem no projeto. **Não há assets MetaHuman importados ou ligados neste commit; o código não cria a malha nem promete deformações sem morphs**.
5. Sem criação de mapas, ramificações, testes isolados ou instâncias extras. Não modificar mundo, servidor, autenticação, VIP, nem telas C41.

## Estratégia de performance para MMORPG

| Contexto | Pipeline alvo | Decisões |
| --- | --- | --- |
| Criação/seleção: 1 personagem | UE Optimized High, visual de close-up; testar UE Cine só como referência | Corpo completo, materiais de alta qualidade, cabelo de qualidade; LOD 0 conforme orçamento |
| Mundo: próprio personagem/companheiros próximos | UE Optimized Medium ou otimização equivalente | LODSync por distância, anim facial somente perto, body/neck correctives restritos |
| Outros jogadores: média distância | Medium/Low | Hair cards, minimizar simulation, poucas variações de material, não avaliar RigLogic completo sem necessidade |
| Multidões/cidade | Low, impostores/Mass/instancing conforme projeto | Skeletal Meshes simplificadas e animação reduzida; MetaHuman Crowd 5.8 é experimental, não ligar globalmente sem medições |

- Cabelo full groom é caro: cards em distância, strands apenas perto quando justificado.
- Parametric clothing da UE pode adaptar trajes a diferentes corpos; para MMORPG validar clipping e performance de armaduras com extremos dos sliders.
- Pele/texturas e shaders: usar LOD material e streaming; medir **GPU time, VRAM, draw calls e memória de cada variante** na GPU alvo antes de fixar os limites.
- Detalhes musculares, idade e proporções em A-pose são referência de aparência, **não são morph targets entregues**. Modelos/morphs de produção são uma etapa separada de arte técnica.

## Próximo passo no Editor Unreal 5.8

1. Ativar `MetaHuman Creator` em **Edit > Plugins**.
2. Criar duas bases com **MetaHuman > MetaHuman Character**: `MH_Auriel_Female_Base` e `MH_Auriel_Male_Base`. Usar as pranchas de vista frontal/lateral/costas como referência artística — não assumindo que imagens podem virar meshes sozinhas.
3. Em Head & Body, começar com Body Params e Blend; criar estilos de rosto e idade e salvar presets. Para a pele mais escura, usar a MESMA base de mesh/rig com ajuste de cor e aparência, quando materiais permitirem.
4. Fazer rig e assembly **UE Optimized High** para uma amostra, criar Blueprint do ator de criação, adicionar `MistLandAppearanceComponent` e atribuir explicitamente FaceMesh/BodyMesh. Conferir os nomes reais dos morph targets e dos parâmetros do material antes de configurar bindings.
5. No Editor, preparar coleção e instância experimental separadamente somente se a rota 5.8 Collection mostrar vantagem; não mudar a main para um plugin experimental sem confirmar compatibilidade.
6. Com assets versionados e bindings reais, ligar os sliders da UI C41 e o cenário 3D ao ator. Só então avançar para serialização completa e reconstrução de personagens via servidor.

## Documentação Epic consultada

- UE 5.8 MetaHuman Release Notes: https://dev.epicgames.com/documentation/metahuman/metahuman-5-8-release-notes-in-unreal-engine
- Head/Body, Blend e Body Params: https://dev.epicgames.com/documentation/en-us/metahuman/head-controls
- Collections e Instances (Experimental): https://dev.epicgames.com/documentation/metahuman/metahuman-instances-in-unreal-engine
- Assembly (UE Cine vs UE Optimized): https://dev.epicgames.com/documentation/metahuman/assembly
- LODSync e MetaHuman Component: https://dev.epicgames.com/documentation/metahuman/lodsync-component-for-unreal-engine

**Verificação:** código e checkout GitHub verificados neste checkpoint; não foi possível compilar UE5.8 ou criar uassets MetaHuman dentro do GitHub. A compilação e a montagem visual precisam ser realizadas no Editor local.
