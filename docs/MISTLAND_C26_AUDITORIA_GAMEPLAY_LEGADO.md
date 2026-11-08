# MistLand — C26: auditoria do cliente Unity original para continuar a gameplay na Unreal 5.8

**Natureza:** inventário técnico da migração, não implementação de funcionalidades. Inspeção do cliente original disponível em Google Drive em `MistLand_client/u3d_xmad/Assets/Game` (especialmente `Lua/game`, `Lua/gamenet`, `Lua/gameui`, `Scripts/Actor`, `Scripts/Scene`, `Scripts/UI`, `UIs/Views`) e comparação com a árvore `main` do `liupohd/MistLand_Client` até o C25. Não criar gameplays provisórias nem traduzir Lua diretamente como se Unreal interpretasse Lua do Unity.

**Restrições do criador:** continuar na gameplay; servidores/heartbeat C25 + C07 compilaram, mas o trabalho de infraestrutura está pausado. Sem branches, suítes paralelas, protótipos soltos, sistemas duplicados, assets inventados ou mudanças na física da esquiva já aprovada. Checkpoints na `main`.

## Estado confirmado no cliente Unreal atual

- `MistLandExplorerCharacter`: movimentação nativa por `CharacterMovement`, salto/corrida, stamina, esquiva C18/C21, câmera/zoom C20, aquisição local de alvo marcada por tag e strafe. Agachamento está intencionalmente desativado.
- `MistLandPlayerController`: Enhanced Input para andar, olhar, zoom, salto, sprint, esquiva, target lock, Q/E, clique esquerdo, 1–4 e R.
- `PreviewCombatSlotInput()` chama **somente** `OnLocalCombatSlotPreview`; não executa dano, cura, custo de skill, combo, hit, morte ou animação de ataque real.
- `MistLandLocomotionAnimInstance`: fornece estado de locomoção/strafe/dodge e tenta quatro Montages opcionais, mas clipes `.uasset` não constam do repositório e exigem configuração local. Não afirmar que foram instalados ou vistos em jogo.
- `MistLandWorldGameMode`: mapa de teste atual `MistLand_World`, lógica de registro da instância dedicada. Não existe implementação de catálogo de NPCs/monstros do legado, cena por ID, drops, missões ou persistência jogável no cliente.
- `Content` versionado contém o mapa `MistLand_World.umap`; assets temporários do Manny podem existir **localmente** no editor do desenvolvedor, mas não estão publicados nessa árvore Git.

## Matriz de porte (origem confirmada -> falta na Unreal)

| Sistema | Fontes originais inspecionadas | Estado da Unreal | Prioridade |
| --- | --- | --- | --- |
| **Entidades do mundo** | `Lua/game/scene/scene.lua`, `scene_protocal.lua`, `sceneobj/main_role.lua`, `monster.lua`, `npc.lua`, `role.lua`, `fall_item.lua`, `gather_obj.lua`; `Scripts/Scene/SceneNPC.cs`, `SceneMonsterPoint.cs`, `SceneGatherPoint.cs` | Só personagem local/target tagged; falta identidade de `obj_id`, spawn/despawn e tipos de ator visíveis no mundo | P0 |
| **Combate jogável** | `Lua/game/scene/sceneobj/main_role.lua::DoAttack/CanAttack`, `Lua/game/player/skill/skill_data.lua::CanUseSkill/UseSkill`, `skill_ctrl.lua`, `Lua/game/mainui/mainui_view_skill.lua` | Inputs cosméticos sem execução de skill, validação, cooldown, recursos, dano/cura, VFX de impacto, morte | P0 |
| **Interação e loot físico** | `scene_protocal.lua` (`SCStartGather`, `SCStopGather`, `SCPickItem`, `SCSceneMonsterDie`), `sceneobj/fall_item.lua`, `gather_obj.lua`, `door.lua`, `jump_point.lua`; `SceneGatherPoint.cs` | Sem coleta, itens no chão, NPC acionável, portas/interações com contexto ou pick-up real | P1 |
| **Locomoção especial** | `sceneobj/main_role.lua::OnJumpStart/JumpTo/DoMoveOperate`, `Scripts/Actor/ActorQingGong.cs`, `Scripts/Scene/SceneDriver.cs` | Salto convencional/esquiva prontos; faltam QingGong/voo, saltos de pontos, movimento guiado, trajetória cinematográfica, restrições de estado | P1 |
| **Montaria/voo e acompanhantes** | `sceneobj/main_role.lua` usa `SceneObjPart.Mount` e `FightMount`; `sceneobj/fight_mount_obj.lua`, `pet_obj.lua`, `flypet_obj.lua`, `Lua/game/player/wing` | Sem montaria, montaria de combate, pet, asas/voo ou equipamentos visuais ligados ao avatar | P1/P2 |
| **Status, buffs e morte** | `scene_protocal.lua` (`hp`, `max_hp`, efeitos, `SCSceneMonsterDie`), `Lua/game/revive/*`, `SceneObj/character.lua`, `SceneObj/monster.lua::EnterStateDead/OnDie` | Sem HP/MP visíveis autoritativos, buffs/debuffs, dano mostrado, morte/renascimento real | P1 |
| **Missões e diálogos** | `Lua/game/task/task_ctrl.lua`, `task_data.lua`, `task_dialog_view.lua`, `Scripts/Scene/SceneNPC.cs` | Sem rastreamento, aceite, progresso, entrega, diálogos e objetivos no mundo | P1/P2 |
| **Inventário e equipamento** | `Lua/game/player/package/package_ctrl.lua`, `package_data.lua`, `equip_data.lua`, `item_data.lua`, `warehouse_view.lua`, `package_recycle_view.lua`, `player_equip_view.lua` | Nenhum estado replicado de bag/equipment nem operações reais em UI UE; lógica de domínio no repositório **servidor** não equivale a sistema jogável no cliente | P1/P2 |
| **Mapa, navegação e viagens** | `Lua/game/map/*`, `Lua/game/mapfind/*`, `sceneobj/jump_point.lua`, `Scripts/Scene/GridFindWay.cs` | Sem minimapa original, destinos, navegação por rota, portais ou troca de cena por ID; manter instâncias na arquitetura nova | P2 |
| **HUD e controles móveis** | `Lua/game/mainui/mainui_view_skill.lua`, `mainui_view_target.lua`, `mainui_view_joystick.lua`, `mainui_view_task.lua`, `mainui_view_map.lua`, `mainui_view_chat.lua`; `Scripts/UI/UIJoystick.cs` | Input C++ existe; faltam painéis UMG completos, vida de alvo, cooldown de skill, HP/MP/XP, joystick visual e botões de ação | P2; integrar ao final de cada subsistema |
| **Criação/seleção de personagem** | `Lua/game/login/*`, `Lua/gamenet/gamenet.lua`, `Scripts/Network/MistLandNetworkBridge.cs` | Sem fluxo de identidade autenticada e seleção no jogo UE | Dependência backend, deixada em pausa por decisão atual |
| **Guilda, comércio, mercado e grupo** | `Lua/game/trade/*`, `market/*`, pastas `Lua/game` de guilda/equipe, prefabs `UIs/Views/TradeView`, `Market` | Não portados; não iniciar antes de gameplay básica e itens executáveis | P3 |
| **Atividades/eventos/PvP/dungeons** | muitos `Lua/game/scene/scene_logic/*`, incluindo instâncias, arenas, boss, guilda | Não portados; escolher modos com design aprovado, não copiar monetização/cross-server | P3+ |

## Evidências de comportamento do legado (arquivo e função)

- `scene_protocal.lua::RegisterAllProtocols` registra `SCEnterScene`, `SCVisibleObjEnterRole`, `SCVisibleObjEnterMonster`, `SCVisibleObjEnterGather`, `SCObjMove`, `SCVisibleObjLeave`, `SCSceneMonsterDie`, `SCPickItem` e vários eventos visuais. `OnEnterScene` recebe `scene_id`, `scene_key`, `obj_id`, `pos_x/y`, `hp`, `max_hp`. O equivalente UE precisa representar os dados sem assumir que pacotes/IDs Unity possam ser reutilizados byte a byte.
- `main_role.lua::CanAttack` bloqueia ataque em estados como morte, salto, ação de cena, stun/imobilização/congelamento e outras restrições; `DoAttack` cancela coleta automática e delega a `Role.DoAttack`. Esta lista depende das regras reais do servidor. Não transformar essas verificações em autorização local de dano.
- `skill_data.lua` possui `GetSkillCDEndTime`, `GetGlobalCDEndTime`, `IsSkillCD`, `CanUseSkill`, `UseSkill`, `GetSkillCanMove`, `GetSkillBloodDelay`, `IsAoeSkill`, listas de skills ativas/passivas e talentos; `skill_ctrl.lua` recebe lista/atualização e envia solicitações de aprendizado. A Unreal só tem seis índices de input (básico+4+ultimate).
- `main_role.lua` contém `DoMoveOperate`, `OnJumpStart`, `JumpTo`, `SendMoveReq`, `DoJump/DoJump2` e remoção/recriação de partes de montaria; `ActorQingGong.cs` contém `AddJumpForce`, `ForceLanding`, física e estados de ar/solo. Isso é gameplay além do salto nativo implementado.
- `Scripts/Scene/SceneLogic.cs` serializa dados de NPC, monster points, portas e gather points; `SceneGatherPoint.cs` define `ID`, `Index`, `Interval`, `GatherTime`, `DisappearAfterGather`, `EvilAdd`. O componente Unity é referência de dados e interação, não uma classe diretamente portável.
- `Lua/game/player/package/package_ctrl.lua` registra `SCKnapsackInfoAck`, `SCKnapsackItemChange`, `SCUseItemSuc`, `SCStorageMaxGridNum` e envia operações de uso/remoção/organização. O repositorio servidor contém domínios de inventário/equipamento, mas o cliente UE não exibe ou confirma transações.
- `Lua/game/mainui/mainui_view_skill.lua` reúne seleção de alvos, clique/pressionamento de ataques, apresentação de skills, atualização e botões relacionados ao salto; o Input UE cobre só parte desse comportamento.
- `Scripts/UI/UIJoystick.cs` implementa modos fixo/dinâmico, callbacks de arraste e controle de toque; `mainui_view_joystick.lua` aplica regras relacionadas a voo e entrada no mundo. Enhanced Input não equivale sozinho ao joystick visual final.

## Ordem concreta de implementação, focada em gameplay

### Bloco C27 — Entidades e contexto do mundo (primeiro)

Fazer a camada de atores Unreal representar jogadores, monstros, NPCs, objetos de coleta e loot **com identidade/tipo próprios**, respeitando origem do legado. A câmera/lock-on e a seleção devem reconhecer alvos reais em vez de exigir marcação manual arbitrária. A existência e o estado de monstros/jogadores virão do mundo dedicado autoritativo; nada de persistência falsa ou lista estática de monstros. Sem desviar para Login/Gateway agora.

### Bloco C28 — Combate e ações

Portar pipeline de `CanAttack` e status, escolha de skill, direção do ataque, animação, começo/impacto/fim, cooldown/recursos provenientes de autoridade real. Conectar os índices 0..5 que já existem. Não declarar dano/HP ativo enquanto não houver executor autenticado do lado dedicado/servidor.

### Bloco C29 — Gameplay do cenário

Adaptar pontos de interação, NPC, coleta, itens no chão, jump points e eventos básicos de cena. As definições originais precisam ser convertidas para dados da Unreal e ligadas a transações autoritativas antes de conceder recompensas.

### Bloco C30 — Locomoção especial e aparência

Reavaliar QingGong, voo, montarias e pets depois de portabilidade do `MainRole`, preservando a esquiva e câmera aprovadas. Usar assets reais e estados de animação, sem uma segunda movimentação paralela ao CharacterMovement.

### Blocos seguintes

Quest/dialog, morte/renascimento, itens/equipamentos conectados ao mundo, minimapa/rotas, HUD final UMG e então guilda/comércio/dungeons/eventos. A ordem de suporte visual pode antecipar pequenos elementos de HUD necessários para ver gameplay já funcional.

## Itens que não se devem copiar diretamente

- Scripts `Lua`/`C#` da Unity como runtime de Unreal: somente comportamento, validações, nomes e dados usados como referência.
- Prefabs UGUI/Unity `.prefab` e animações Unity: requerem conversão/retarget e UI UMG. Os arquivos da origem não são `.uasset` carregáveis pela UE.
- `CrossServer` original, cobranças VIP/P2W, manipulações de probabilidade e sistemas de monetização não aprovados. O mistland usa arquitetura nova por instâncias.
- Não reativar agachamento/slide/stealth, não alterar C18/C20/C21 nem infraestrutura C25/C07 enquanto a prioridade for gameplay.

## Limites da auditoria

Foi revisada a árvore de diretórios e uma amostra direta de código relevante (Lua de cena, personagem, skill, quest, inventário, joystick e C# de Actor/Scene/UI). O legado tem numerosas pastas e assets adicionais; portanto este documento **não afirma leitura linha a linha de todos os arquivos**. Os estados da Unreal são confirmados pela árvore de código publicada, não por varredura de todos os assets locais do editor. Compilações C25/C07 foram confirmadas pelo desenvolvedor; qualquer nova gameplay ainda precisará ser implementada e validada na Unreal.

### Fontes principais

- [Cliente Unity original no Drive](https://drive.google.com/drive/folders/1MNH3b4CupIHGVauCfI_1LAyOssnd3T6d)
- [Cliente Unreal, `main`](https://github.com/liupohd/MistLand_Client)
- [Servidor C++ atual, `main`](https://github.com/liupohd/MistLand_Server)
- `docs/MISTLAND_PORTE_LEGADO.md` do cliente atual e `docs/MISTLAND_PORTE_LEGADO.md` do servidor
