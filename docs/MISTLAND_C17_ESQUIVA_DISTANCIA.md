# MistLand — C17 • Esquiva longa sem freio imediato

## Contexto do teste

O C16 (`8b3d87a`) aumentou somente `DodgeImpulse` de 900 para 1600, mas o desenvolvedor confirmou na Unreal que **a esquiva continuou curta**. Inspeção no código: `LaunchCharacter(Direction * DodgeImpulse, true, false)` preservava o `CharacterMovement` com `BrakingDecelerationWalking=2600` e `BrakingFriction=7` assim que voltava ao chão. Um impulso maior não garante o deslocamento desejado.

## Ajuste C17

- `DodgeImpulse=2500` cm/s de velocidade horizontal inicial.
- `DodgeTravelDuration=0.42` s: por uma janela curta, a frenagem de chão é reduzida (`GroundFriction=0`, `BrakingFriction=0`, `BrakingDecelerationWalking=0`). A velocidade máxima de marcha aceita temporariamente a velocidade da esquiva; em seguida, **todos os valores normais são restaurados**.
- As constantes originais do componente são capturadas no `BeginPlay`, para preservar eventuais overrides do futuro personagem Blueprint; a restauração acontece no `Tick` autoritativo mesmo se o jogador soltar as teclas.
- O estado `bDodgeTravelActive` é replicado e o `OnRep` sincroniza a configuração de frenagem em outros clientes. O servidor continua responsável por autorizar ação, impulso, direção normalizada, cooldown e custo de stamina. Movimento usa o componente original, respeitando colisões do mapa.
- Cooldown permanece **0,85 s** e custo **25** de stamina; animações, trava de alvo, câmera, sprint e botões não foram substituídos.
- Não há invulnerabilidade, dano, teleport, escala de velocidade por equipamento, nem um segundo componente de movimento.

## Teste direto no mundo Unreal

1. Atualizar `main` pelo GitHub Desktop, fechar o editor durante compilação C++ e abrir `MistLand_World`.
2. Em área plana desimpedida, usar `Alt` com e sem WASD, comparando com o C16. Espera-se alcance visivelmente maior e menor queda de velocidade no meio do impulso.
3. Segurar `Alt` não deve disparar esquivas contínuas; custo de stamina/cooldown continuam preservados. Depois de cada esquiva, conferir que a caminhada volta a frear normalmente.
4. Testar `Alt` com lock-on ativo e ao lado de paredes: a colisão não deve ser atravessada. Verificar ao sair de bordas e declives, porque o ajuste mantém velocidade por mais tempo.
5. Testar 2 jogadores em PIE, preferencialmente cliente conectado a servidor dedicado, observando correções de posição com latência e a volta do movimento normal.
6. Caso o valor seja demasiado alto, ajustar **somente** `DodgeImpulse` e `DodgeTravelDuration` na classe/Blueprint do personagem, sem alterar a frenagem global do jogo.

## Limite de rede conhecido

A esquiva continua iniciada por RPC `ServerRequestDodge`, **sem `FSavedMove` customizado**. Replicação do estado da janela de frenagem melhora a consistência dos valores, mas não garante predição perfeita do dodge nem ausência de correções sob latência. Esses elementos só devem ser considerados concluídos após teste multijogador real. O resultado do C17 ainda não foi compilado/testado localmente na máquina do desenvolvedor.
