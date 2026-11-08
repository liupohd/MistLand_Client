# MistLand — Gameplay C23: direção de animação de esquiva sincronizada

Estado de entrada: o desenvolvedor confirmou que C22 compilou em Unreal 5.8. C21 (direções da esquiva), C20 (zoom e lock-on) e C18 (distância) permanecem aprovados.

## Causa

O C22 definia `MistLandDodgeDirection` a partir de `GetVelocity()` durante o estado replicado `bDodgeTravelActive`. Em rede, o movimento e o estado da esquiva podem chegar em momentos diferentes, fazendo o AnimBP escolher a animação de frente mesmo quando a esquiva autorizada foi lateral ou diagonal. A direção também podia variar durante o deslocamento.

## C23 no mesmo personagem e na mesma UAnimInstance

- Depois que `PerformDodgeOnServer()` valida stamina, cooldown, chão e direção, ele calcula a direção de lançamento **no espaço local do personagem no instante da autorização** (X=frente, Y=direita).
- `FMistLandDodgeAnimationCue` armazena, no MESMO payload replicado, `Sequence` e `LocalDirection`. Cada dodge aceito incrementa o `Sequence`. Nenhum comando rejeitado atualiza o sinal de animação.
- `GetDodgeDirectionForAnimation()` agora retorna a direção do sinal fixo durante a janela de esquiva. `GetDodgeSequenceForAnimation()` permite detectar cada ação autorizada.
- A classe `UMistLandLocomotionAnimInstance` dispara o Montage direcional uma só vez por novo `Sequence`, quando o estado de esquiva está ativo. Se o Montage não existir, o Manny mantém o seu grafo de locomoção sem falhar.
- Nada aqui usa a direção enviada pelo cliente como autorização para atacar. A física e a rota do `LaunchCharacter` continuam inalteradas; só o dado cosmético de animação ganha consistência.

## Verificação no MistLand_World

1. Faça Pull da `main`, compile na Unreal 5.8 e rode Play. Sem o AnimBP opcional instalado, deve continuar com o `ABP_Unarmed` do Manny como antes.
2. Execute W+D+Alt, A+Alt, S+Alt e Alt parado. A direção física deve permanecer C21; a distância da esquiva deve permanecer C18.
3. Caso já tenha criado `ABP_MistLand_Locomotion` com Parent Class `MistLandLocomotionAnimInstance` e quatro Montages compatíveis, valide que cada comando seleciona apenas uma animação de dodge e não troca de direção durante a mesma esquiva.
4. No PIE com dois jogadores, valide se a outra pessoa vê a mesma direção da esquiva. O servidor envia o cue via replicação, mas não existe predição visual customizada para latência; clipes reais continuam necessários.
5. Sem clipes locais, o comportamento físico muda zero: a classe nova não cria sequências de animação nem Montages. É esperado que o Manny use apenas o visual da caminhada se nenhuma animação de esquiva foi atribuída.

## Invariantes preservados

- `DodgeImpulse=1800`, `DodgeTravelDuration=0.26`, `DodgeStaminaCost=25`, `DodgeCooldown=0.85`.
- Câmera e zoom C20; lock-on e strafe C15; Enhanced Input C21; autenticação, inventário e backend intactos.
- Não cria novo Pawn, novo CharacterMovement, mapa, branch, fake hit, teste paralelo ou arquivo `.uasset`.

Limite: compilação C23 e montagem visual dos quatro clipes requerem confirmação no editor local. A replicação comum de um cue de apenas 0,26s pode atrasar ou ser suprimida em condições de rede ruim; isso será avaliado em PIE multiplayer real, não disfarçado com dano ou animação simulada.