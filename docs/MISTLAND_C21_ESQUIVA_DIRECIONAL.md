# MistLand — C21: direção consistente da esquiva e dados para animações

**Origem:** C20 `ac8fe4a`, câmera/zoom confirmados pelo desenvolvedor. C18 é a base de distância da esquiva que ficou aprovada.

## Mudança de gameplay

O PlayerController anterior consultava `GetLastMovementInputVector()` ao apertar Alt. Esse vetor é consumido pelo Pawn no movimento e pode refletir somente uma componente ou um frame anterior. Agora o controlador usa os **dois eixos de Enhanced Input** já existentes: avanço/recuo e esquerda/direita, combinados no plano da câmera, e normaliza o vetor apenas para a intenção de esquiva. Isso resolve diagonais como `W+D` e `S+A`, inclusive no analógico esquerdo do gamepad.

Cada eixo é zerado em `Completed` e `Canceled`, evitando utilizar a última direção quando as teclas já foram soltas. Com nenhuma direção ativa, `Alt` esquiva **para a frente da câmera**, inclusive se o jogador acabou de andar de lado. Lock-on não muda o cálculo nem passa identidade de alvo ao servidor.

A esquiva continua no **mesmo** `RequestDodge` / `ServerRequestDodge`, com validação no Dedicated Server e os mesmos valores: `DodgeImpulse=1800`, `DodgeTravelDuration=0.26`, `DodgeStaminaCost=25` e `DodgeCooldown=0.85`. Sem segundo CharacterMovement, outros RPCs, nem alteração de frenagem, câmera, zoom, salto ou inventário.

## Animações futuras, sem importar assets

Duas funções BlueprintPure no personagem existente: `IsDodgingForAnimation()` lê o estado de deslocamento já replicado `bDodgeTravelActive`. `GetDodgeDirectionForAnimation()` retorna a direção de velocidade **real** em espaço local (X=frente, Y=direita) apenas durante a janela de esquiva. O AnimBP futuro pode escolher movimento lateral ou recuo; nada aqui finge reproduzir animações sem clipes no Manny.

## Testar diretamente na Unreal 5.8

1. Faça Pull da `main` e compile normalmente. No `MistLand_World`, teste `W+D+Alt`, `S+A+Alt`, `A+Alt` e `S+Alt`, observando diagonal/lateral/recuo.
2. Solte as teclas, então aperte apenas `Alt`: a esquiva deve seguir o eixo frontal da câmera, **não** a última direção anterior.
3. Com `Tab` travado num ator `MistLandCombatTarget`, repita as direções e confira que o zoom do C20 e a distância aprovada da esquiva seguem idênticos.
4. No gamepad, use analógico esquerdo em diagonal e o botão de esquiva; repita com analógico solto.
5. Valide com dois jogadores PIE se for possível, sabendo que a esquiva ainda usa RPC e não tem `FSavedMove` customizado; predição real sob latência permanece pendente.

**Não alterados:** servidor externo, login, inventário, cliente legado, arquivos `.uasset`, mapas, branches ou testes paralelos. Código publicado, mas compilação e comportamento PIE deste bloco ainda precisam ser confirmados no PC.
