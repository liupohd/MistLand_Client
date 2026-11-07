# MistLand — C08 • Base nativa de exploração e personagem

## Escopo realmente implementado

- `AMistLandExplorerCharacter` é a classe padrão do personagem no mundo. Ela herda de `ACharacter`/CharacterMovement da Unreal (andar, pular, predição e replicação padrão de movimento).
- Câmera em terceira pessoa com `SpringArm`, rotação livre e suavização.
- Caminhada/corrida com sprint, esquiva direcional e resistência (*stamina*). **O servidor** autoriza e consome resistência; `ServerSetSprintRequested` e `ServerRequestDodge` são RPCs do personagem controlado.
- Fim da esquiva ou resistência consumida não depende do cliente reportar dano, posição ou gasto. O servidor valida chão, cooldown e resistência e decide o impulso.
- `AMistLandPlayerController`: Enhanced Input nativo, mapeamentos criados em C++ para não depender de novos `.uasset` (importante devido à cota LFS); utiliza o mesmo conjunto de ações para desktop, controle e eixos de joystick virtual do Unreal.
- `AMistLandWorldGameMode` existente agora seleciona o personagem e controller novos; mantém intacto o registro `READY` do C06 quando há servidor dedicado.
- `GlobalDefaultGameMode` e `GlobalDefaultServerGameMode` apontam para o GameMode do projeto, no mesmo mapa `MistLand_World`.

## Controles atuais

| Teclado / mouse | Controle | Efeito |
| --- | --- | --- |
| W A S D / setas | Analógico esquerdo | Andar na direção relativa à câmera |
| Mouse | Analógico direito | Câmera |
| Espaço | Botão inferior | Pular |
| Shift esquerdo (segurar) | Clique analógico esquerdo | Sprint; consome stamina |
| Alt esquerdo | Botão direito | Esquiva; exige chão, stamina e cooldown |

O joystick virtual nativo do Unreal usa eixos de gamepad; suas opções de toque devem ser configuradas e validadas em dispositivo. **Botões de toque para pulo, sprint e esquiva ainda dependem do futuro HUD UMG**, que usará as mesmas ações, não uma segunda implementação de gameplay.

## Integração manual na Unreal Editor

1. Atualizar `main` no GitHub Desktop com a Unreal fechada.
2. Abrir `MistLand_Client.uproject`; permitir compilação C++ (Live Coding pode precisar ser desativado para mudanças de GameMode/UCLASS).
3. Abrir `MistLand_World`; garantir que exista **PlayerStart** acima do chão, com espaço suficiente ao redor.
4. Conferir **World Settings → GameMode Override**: usar **None** (herda o GameMode do projeto) ou `MistLandWorldGameMode`. Se estiver `GameModeBase`, isso bloqueará o spawn do personagem personalizado.
5. Em Play/PIE: W A S D + mouse, Espaço, Shift e Alt. Para checar a replicação padrão, usar as opções multiplayer do PIE com servidor dedicado local do editor; isso não gera o `MistLand_ClientServer.exe`.

**O personagem ainda não possui malha/avatar ou Animation Blueprint associado.** Isso é intencional: a classe nativa é a base definitiva; um Blueprint derivado receberá o modelo original modernizado posteriormente. No editor, a câmera acompanha a cápsula invisível enquanto o asset de personagem não for configurado. Não inserir placeholder visual no mapa definitivo.

## Limites e próximos passos

- O novo código foi publicado sem compilação local pela automação; somente a compilação na máquina do desenvolvedor confirma compatibilidade com a versão instalada do Unreal.
- Caminhada e pulo usam predição nativa do CharacterMovement. **Mudanças de velocidade do sprint e o impulso de esquiva ainda não têm SavedMove customizado**, logo pode haver correções/latência em rede real. Não afirmar suavidade de multiplayer de produção antes de melhorar a predição.
- Não há combate, inventário, mesh/animacão, escalada, natação personalizada, planador, HUD, entradas de masmorras, login autenticado, persistência de stamina nem eventos condicionais implementados neste checkpoint.
- Não alterar limites de poder ou criar buffs por equipamento sobre velocidades sem um orçamento global.
- Próximo bloco: animação/avatar e HUD de controles mobile, depois escalada/planador com estados de movimento replicados e predição adequada, sem criar projetos paralelos.

Ver [a visão de design](MISTLAND_VISAO_E_DIRETRIZES.md) para regras de mundo, progressão, reciclagem do cliente antigo e anti-P2W.
