# MistLand — C28: Checkpoint para retomar GASP, esquiva, agachamento e QingGong

**Tipo: somente documentação.** Não altera código C++, gameplay, servidor, mapa ou assets. Repositório liupohd/MistLand_Client, main.

## Estado exato da pausa

- Último checkpoint de código: C27, commit aaa57314607981dbc176cec4c625f858a7f0f2d5. Ativa o agachamento nativo C/Ctrl e disponibiliza sequências de animação para crouch idle, crouch walk e quatro esquivas na classe MistLandLocomotionAnimInstance. A integração visual no AnimBP ainda não foi confirmada no editor.
- O usuário instalou o Game Animation Sample (GASP) da Epic na Unreal Engine 5.8, como projeto separado GameAnimationSample em Documents/Unreal Projects/GameAnimationSample. É uma biblioteca de origem, não substitui MistLand.
- Caminho visualmente confirmado: GameAnimationSample/Content/Characters/UEFN_Mannequin/Animations. Pastas relevantes: Crouch, Avoidance, Jump, Slide, Traversal, Run, Walk, Sprint e Idle.
- Em Crouch, o Explorador mostrou 431 itens e nomes iniciados por M_Neutral_Crouch_Box_...; ainda não foram selecionados arquivos específicos de Crouch Idle ou Crouch Walk.
- Avoidance é candidata a esquiva, mas ainda não verificamos se tem os quatro movimentos direcionais necessários.
- Não foram migrados arquivos do GASP nem foi alterado o Animation Blueprint local. Assets uasset estão no PC do desenvolvedor, não neste GitHub. O status de compilação do C27 e do funcionamento visual não foi confirmado no chat.
- Queremos migrar APENAS animações selecionadas, não as centenas de variantes nem o projeto Motion Matching inteiro.

## Ponto de retomada, passo a passo

1. Abrir GameAnimationSample dentro do Unreal Editor 5.8, não apenas pelo Explorador. Content Browser > Characters > UEFN_Mannequin > Animations > Crouch.
2. Filtrar Animation Sequence, procurar Idle e inspecionar a pose. Se não existir, buscar Walk/Crouch e identificar clipes apropriados para agachar parado e andando. Registrar nome e skeleton exatos.
3. Abrir Animations/Avoidance e procurar clipes reais de esquiva frontal, traseira e laterais; conferir com preview antes de escolher.
4. Fazer Asset Actions > Migrate somente dos clipes selecionados, com dependências; quando o skeleton não for compatível com o Manny do MistLand, retargetar no editor. Nunca copiar os uasset manualmente no Explorador do Windows.
5. Abrir/criar em MistLand Content/MistLand/Animations/ABP_MistLand_Locomotion, cópia do ABP_Unarmed com classe-pai MistLandLocomotionAnimInstance. No AnimGraph, inserir Slot DefaultSlot entre locomoção e Output Pose. Preencher CrouchIdleSequence, CrouchWalkSequence, DodgeForwardSequence, DodgeBackwardSequence, DodgeLeftSequence e DodgeRightSequence com os clipes corretos.
6. Compilar/salvar no Unreal e testar C/Ctrl, WASD agachado, Alt + WASD e em PIE multiplayer. Não mudar impulso da esquiva (1800), duração (0,26 s), stamina (25), cooldown (0,85 s), câmera nem lock-on.

## QingGong do Unity original

- Localizado no Google Drive: u3d_xmad/Assets/Game/Misc/QingGong/Prof1 até Prof4, com quatro arquivos QingGongObject por pasta, total 16 configurações de trajetória; mais QingGongObject_back.asset.
- Scripts ActorQingGong.cs e ActorQingGongObject.cs definem curvas verticais/horizontais, velocidade aérea e estados de aterrissagem. São configurações físicas do pulo, NÃO clipes visuais. As animações originais .anim/.fbx ainda precisam ser localizadas.
- Em uma etapa posterior, combinar trajetória QingGong portável com clipes reais via IK Retargeter, reutilizando CharacterMovement, sem duplicar movimento.

## Regra de versionamento

Trabalhar apenas na main com checkpoints. A cota Git LFS de assets havia sido reportada esgotada: preservar os uasset locais e não forçar push/reset. Nenhuma mudança em servidores ou novas estruturas de testes nesta pausa.

Referências: docs/MISTLAND_C27_ESQUIVA_AGACHAR_ANIMACOES.md e docs/MISTLAND_C26_AUDITORIA_GAMEPLAY_LEGADO.md.
