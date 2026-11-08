# MistLand — C22: integração nativa de animações direcionais

O desenvolvedor confirmou que o C21 compilou e a esquiva direcional funciona. O C22 não altera o personagem jogável, a física ou os controles.

## O que foi realmente implementado

- Nova classe de animação UMistLandLocomotionAnimInstance, derivada de UAnimInstance, que lê o mesmo AMistLandExplorerCharacter e o seu CharacterMovement.
- Variáveis BlueprintReadOnly: MistLandSpeed, MistLandForwardSpeed, MistLandRightSpeed, MistLandMoveDirectionDegrees, bMistLandIsMoving, bMistLandIsFalling, bMistLandIsSprinting, bMistLandIsCombatStrafing, bMistLandIsDodging e MistLandDodgeDirection.
- Quatro propriedades opcionais: DodgeForwardMontage, DodgeBackwardMontage, DodgeLeftMontage e DodgeRightMontage. O código seleciona o Montage conforme o eixo de movimento predominante quando começa a esquiva autorizada pelo servidor.
- Montages com root motion são rejeitados: o personagem continua usando a distância, colisão, custo e frenagem do C18. Sem clipes configurados, nenhuma animação de esquiva é inventada.
- A seleção do AnimBP procura primeiro /Game/MistLand/Animations/ABP_MistLand_Locomotion; se ausente, carrega ABP_Unarmed ou ABP_Manny como antes. Assim o Manny atual continua funcional até a cópia local estar preparada.

## Passos no editor definitivo (sem projetos ou mapas paralelos)

1. Fazer Pull da main, compilar na Unreal 5.8 e abrir MistLand_World. Sem nenhum .uasset novo, o Manny deve continuar usando ABP_Unarmed como fallback.
2. Duplicar ABP_Unarmed no Content Drawer, criando a cópia Content/MistLand/Animations/ABP_MistLand_Locomotion. Preservar o original.
3. Abrir a cópia e mudar sua Parent Class, via File > Reparent Blueprint, para MistLandLocomotionAnimInstance. Compilar o AnimBP. A locomocao original deve continuar.
4. No AnimGraph da cópia, manter os estados existentes de idle, walk, run e jump. Se houver animações verdadeiras de strafe compatíveis com Manny, construir Blend Space 2D com MistLandForwardSpeed e MistLandRightSpeed, alternando com bMistLandIsCombatStrafing.
5. Com sequências de esquiva reais e retargetadas para o Skeleton do Manny, criar Montages in-place de frente, trás, esquerda e direita. Inserir um Slot node do mesmo nome usado nos Montages (por exemplo, DefaultSlot) entre a pose final da locomoção e Output Pose.
6. No Class Defaults do ABP copiado, atribuir as quatro propriedades Dodge*Montage. Compilar e salvar. O C++ passa a carregar essa cópia pelo caminho opcional.
7. Em Play, verificar W+D+Alt, S+Alt, A+Alt e Alt parado. Testar também Tab, zoom C20, pulo e corrida. Em PIE com dois jogadores, confirmar a animação remota. Sem .uasset ou Montage atribuído, a esquiva continua apenas como movimento — isso é esperado.

## Limites

O repositório GitHub contém C++ e o mapa, mas não contém os binários das animações/Manny, e havia limitação de cota Git LFS. Não se publica .uasset incompleto nem um clipe inventado. O root motion da animação deve ficar desativado. Nenhuma mudança no backend, autenticação, inventário ou skills.

Distância e custo aprovados preservados: DodgeImpulse=1800, DodgeTravelDuration=0.26, DodgeStaminaCost=25, DodgeCooldown=0.85. Zoom e lock-on C20 preservados. Compilação do C22 e integração visual ainda requerem teste na máquina do desenvolvedor.

Referências: documentação oficial Epic Games, Animation Montage Editor e Animation Slots (UE 5.8).