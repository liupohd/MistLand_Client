# MistLand — C27: reativar crouch e conectar animações reais sem duplicar CharacterMovement

**Solicitação:** ativar animações de esquiva e agachamento. O GitHub contém C++ e o mapa; os arquivos binários de animação do Manny permanecem locais no editor. Nenhum `.uasset` de crouch ou dodge compatível foi confirmado disponível no repositório ou no Drive. Portanto este checkpoint **liga a mecânica nativa e o sistema que executa clipes reais quando atribuídos**, mas não inventa ou fornece os clipes visuais.

## C++ implementado

- Crouch reabilitado em `MistLandExplorerCharacter` com `GetNavAgentPropertiesRef().bCanCrouch = true`. `C`, `Ctrl` e o clique do stick direito continuam usando a função `ToggleCrouch` que já existia. `ACharacter::Crouch/UnCrouch` controla cápsula (56 cm de meia altura), velocidade máxima (240 cm/s), espaço para levantar, previsão de input e replicação. Tentar agachar na esquiva é ignorado; entrar em crouch interrompe intenção de sprint.
- A câmera suavemente baixa ao agachar pelo código C11 existente. Não mexer em valores da esquiva (impulso 1800, duração 0,26, stamina 25, cooldown 0,85), lock-on, FOV ou zoom aprovados.
- `MistLandLocomotionAnimInstance` agora lê `bMistLandIsCrouching`, `bMistLandCrouchMoving`, `MistLandCrouchSpeed` e `MistLandCrouchBlendAlpha` em todos os jogadores. Esses dados vêm de `bIsCrouched` real e velocidade nativa; não de um estado cosmético independente.
- Propriedades opcionais em `Class Defaults`: `CrouchIdleSequence`, `CrouchWalkSequence`, `DodgeForwardSequence`, `DodgeBackwardSequence`, `DodgeLeftSequence`, `DodgeRightSequence`. Basta atribuir sequências retargetadas para o Skeleton Manny, sem precisar criar AnimMontages dedicados.
- Ao agachar parado/andando, se os clipes estiverem atribuídos, a `AnimInstance` inicia/muda um Dynamic Montage com loop de crouch. Ao levantar, volta ao AnimGraph original suavemente. O slot (padrão `DefaultSlot`) **precisa** estar inserido no AnimGraph da cópia do `ABP_Unarmed`.
- Ao esquivar, C24 continua enviando contador, direção e timestamp. Se um `Dodge*Montage` tiver sido atribuído, ele tem prioridade; caso contrário a sequência `Dodge*Sequence` daquela direção é reproduzida como Dynamic Montage uma vez, respeitando atraso e `DodgeMontagePlayRate`. Animações com root motion são rejeitadas para preservar deslocamento.
- A seleção do personagem continua procurando `ABP_MistLand_Locomotion` primeiro; se ausente, recorre a `ABP_Unarmed`/`ABP_Manny`. Se o `ABP_Unarmed` estiver ativo, **as novas propriedades da `MistLandLocomotionAnimInstance` não serão usadas**, ainda que o movimento agachado funcione fisicamente.

## Finalizar ligação visual no Unreal Editor, no projeto definitivo

1. Atualizar o cliente via GitHub Desktop e compilar C++ na Unreal 5.8.
2. Abra `Content/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed` e use **Duplicate**. Salve a cópia exatamente em `Content/MistLand/Animations/ABP_MistLand_Locomotion` (mesmo nome e pasta do caminho que o Character procura no C++). Não apague o original.
3. Abra a cópia. Em **File > Reparent Blueprint** selecione `MistLandLocomotionAnimInstance`. Compile. No `AnimGraph`, localize a animação final e adicione um **Slot `DefaultSlot`** entre a pose da locomocão existente e `Output Pose`: `Locomotion Pose -> Slot (DefaultSlot) -> Output Pose`. Salve e compile. Sem o Slot, nenhum Dynamic Montage vai aparecer na tela.
4. Confirme que o Skeleton da cópia corresponde ao Manny que está no personagem. Se seus clipes vierem de outro personagem (Mixamo, Unity antigo, outro mocap), use **IK Retargeter** para gerar cópias com Skeleton Manny. Desative `Enable Root Motion` nas cópias dos clipes de esquiva e agachamento.
5. Em **Class Defaults** do `ABP_MistLand_Locomotion`, busque as propriedades `Crouch Idle Sequence`, `Crouch Walk Sequence` e as quatro `Dodge ... Sequence`, e atribua os clipes do Manny. Não é necessário criar Montage asset para cada sequência. Os `Dodge*Montage` antigos continuam opcionais e têm prioridade se preenchidos.
6. Compile e salve a cópia do ABP; reinicie PIE, verificando que o personagem seleciona o novo `ABP_MistLand_Locomotion`. Se o personagem já usa uma classe de animação diferente em um Blueprint local, ajuste a `Anim Class` daquele Blueprint explicitamente para a cópia.
7. Aperte `C` ou `Ctrl` parado: cápsula/câmera abaixam e, **com os clipes conectados**, o Manny assume a pose `CrouchIdleSequence`. `WASD` agachado troca para a animação `CrouchWalkSequence`. Aperte `C` novamente para voltar à pose normal; se houver teto baixo, deve permanecer agachado.
8. Faça `Alt`, `A+Alt`, `S+Alt` e `W+D+Alt`; o novo Dynamic Montage seleciona o clipe da direção predominante. Sem sequência atribuída, ainda será apenas deslocamento físico, **não uma esquiva animada**.
9. Em PIE com dois jogadores, verifique se o crouch é visualizado pelo observador e se a esquiva visual usa o cue replicado (quando chegar no prazo C24).

## Limites e não-regressão

- Sem clipes de animação e sem Slot/AnimBP customizado local, **a animação visual ainda não fica ativa**, embora o agachamento nativo volte a funcionar. Esta etapa depende de uma ação de edição binária no Unreal Editor, impossível de realizar somente por mudanças no repositório GitHub atual.
- Não cria `.uasset`, move mesh, reconfigura o Skeleton, suja o projeto com testes paralelos ou adiciona uma classe jogável. Ajustes são feitos na `AnimInstance` já existente.
- Não altera `MistLand_Server`, autenticação ou estrutura de instâncias.
- **Compilação deste commit não foi executada aqui**; o usuário valida no projeto local.

## Referências técnicas

- Epic Unreal Engine 5.8: `ACharacter::Crouch`, `UAnimInstance::PlaySlotAnimationAsDynamicMontage` e `Animation Slots`.