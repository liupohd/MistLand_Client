# MistLand — C24: animação de esquiva tolerante a latência

Checkpoint de entrada: C23 `3f2c1bf` compilou no PC do desenvolvedor. A câmera C20 e esquiva C18/C21 foram aprovadas.

## Correção de rede

Antes o `UMistLandLocomotionAnimInstance` só tentava tocar um Montage se `bDodgeTravelActive` ainda estivesse `true`. Essa flag dura aproximadamente 0,26s. Em clientes com atraso/atualizações insuficientes, ela pode chegar tarde ou já desativada, fazendo desaparecer a animação mesmo quando o sinal replicado do dodge chegou corretamente.

O servidor agora atribui `ServerStartTimeSeconds` ao MESMO `FMistLandDodgeAnimationCue` que já transporta o contador e a direção. O tempo é lido do `AGameStateBase::GetServerWorldTimeSeconds()`, que sincroniza o relógio entre servidor e cliente. Também chama `ForceNetUpdate()` depois de lançar a esquiva para priorizar a replicação da mudança de estado.

Cada AnimInstance observa o contador. Quando recebe um novo sinal, consulta a idade em segundos usando o relógio sincronizado e, se for recente (por padrão, até 0,75s), escolhe o Montage pela direção de lançamento capturada pelo servidor. Se a animação já deveria ter avançado, chama `Montage_Play` com posição inicial proporcional ao atraso; se o clipe já teria terminado, não o toca. O sinal é consumido uma vez, mesmo quando não há Montage configurado, para evitar replay tardio de animações antigas. Se o GameState ainda não existe, aguarda o relógio em vez de adivinhar.

## Segurança e consistência

- Não cria hit, invulnerabilidade, alteração de HP, arma, cooldown, RPC adicional nem movimento no cliente.
- `bDodgeTravelActive` continua controlando a física de caminhada/frenagem exclusivamente como antes; o Montage é só visual e não precisa mais depender de receber essa janela ainda ativa.
- Os quatro Montages continuam OPCIONAIS e sem root motion. O fallback `ABP_Unarmed` segue ativo quando `ABP_MistLand_Locomotion` não existe. Sem assets locais, não há nova animação visível.
- `uint32` no contador reduz a chance de wrap em sessões prolongadas. Para o cliente observar o cue, o ator precisa estar relevante e replicado; `ForceNetUpdate()` não garante entrega em conexões saturadas.

## Verificação no MistLand_World

1. Fazer Pull da `main`, compilar C++ e testar `Alt`, `S+Alt`, `A+Alt`, `W+D+Alt`. Distância e direção precisam continuar idênticas ao C21.
2. Verificar `Tab`, `Q/E` e roda do mouse para garantir que o zoom C20 permanece igual.
3. Quando o `ABP_MistLand_Locomotion` local estiver reparentado e Montages sem root motion ligados ao mesmo Slot, executar PIE com 2 jogadores e emulação de latência/pacotes na Unreal. Conferir a direção do dodge remoto e se o Montage não recomeça após acabar a janela de 0,26s.
4. O MaxDodgeMontageCueAge (0,75s) pode ser alterado nos Class Defaults da AnimInstance conforme a duração real dos clipes instalados. Não usar para mudar a física da esquiva.

## Valores intocados

Esquiva: DodgeImpulse=1800, DodgeTravelDuration=0.26, DodgeStaminaCost=25, DodgeCooldown=0.85. Câmera/trava C20, direção C21 e servidor externo permanecem intactos. Sem novos .uasset, testes paralelos ou branches.

Compilação e comportamento multiplayer C24 ainda dependem da Unreal 5.8 local.