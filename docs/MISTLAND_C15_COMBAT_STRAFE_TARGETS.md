# MistLand — Gameplay C15: strafe, troca de alvo e perda de lock-on

**Base funcional confirmada pelo desenvolvedor:** cliente `0a7197d` compilou e o lock-on do C14 passou no PIE. Este checkpoint modifica o personagem/controlador Unreal existentes, na `main`, sem plugins, novos pawns, serviços, mapas, objetos de teste ou `.uasset`.

## Entrega

- **Movimento de combate:** quando um alvo é travado com Tab ou LB, a classe `AMistLandExplorerCharacter` ativa `bUseControllerDesiredRotation` e desativa `bOrientRotationToMovement` no `CharacterMovement` existente. Como a câmera acompanha o alvo, o personagem tende a ficar voltado para ele ao andar para os lados ou recuar. Sem alvo, restaura a orientação normal para o movimento.
- **Rede:** apenas a intenção booleana de postura (`bCombatStrafing`) vai ao Dedicated Server pelo RPC `ServerSetCombatStrafeRequested`; o estado é replicado e lido por `IsCombatStrafingForAnimation()`. O objeto visualmente selecionado NÃO é enviado como alvo autorizado de habilidade. Mudança local imediata antecipa resposta, mas deve ser validada em PIE de dois jogadores com latência.
- **Troca de alvo:** `Q` para esquerda, `E` para direita; D-pad esquerdo/direito no gamepad. Só ocorre com lock-on ativo; procura outros atores com tag `MistLandCombatTarget`, dentro da distância válida e sem bloqueio em `Visibility`. Quando não há outro alvo na direção, tenta circular.
- **Obstáculos e limites:** alvo destruído, desmarcado ou muito distante libera o lock-on e devolve a locomoção normal. Linha de visão é amostrada a cada ~0,12s e concede ~0,65s de tolerância à oclusão curta; obstrução persistente destrava. A verificação é cosmética, não uma validação de tiro.
- **Evento para HUD:** `OnLocalCombatTargetChanged(NewTarget)` é BlueprintImplementableEvent local para futura marca de alvo. `NewTarget` é `nullptr` quando destrava. Nenhuma UI binária foi criada aqui.
- **Outros controles permanecem:** ataque básico, 4 skills, ultimate, corrida, esquiva, zoom, câmera, salto; agachamento continua desabilitado.

## Verificação direta em MistLand_World

1. Sincronizar `main` e compilar o projeto Unreal 5.8.
2. Criar uma situação com dois ou mais **atores já existentes** marcados `MistLandCombatTarget` dentro da visão. Podem usar a mesma configuração de tag que funcionou no C14. O canal `Visibility` desses atores deve permitir ser apontado; paredes também devem bloquear `Visibility`.
3. Entrar em PIE, travar com `Tab` e usar `A`/`D` e `S`. A câmera mantém o alvo e o personagem passa a orientar-se na direção da câmera/alvo, em vez de girar para cada passo lateral. Ao destravar, volta à orientação original.
4. Com dois alvos à vista, `Q`/`E` alternam. Com somente um, a seleção deve permanecer.
5. Caminhar atrás de uma parede por mais de ~0,65 s: a câmera deve liberar o alvo. Uma passagem muito breve pode manter o lock. Caminhar para além do alcance também libera.
6. No PIE com 2 jogadores, verificar se a **postura de rotação** dos outros personagens acompanha a posição de quem trava, com o controle de yaw do PlayerController sendo replicado pela engine. Isto **não** confirma skills/regras de combate.
7. Confirmar que as teclas `1`–`4` e `R` ainda não aplicam dano: somente emitem o evento local de preview.

## Limites intencionais

O original `SkillManager` delega os efeitos reais ao `SkillBase::Perform` e depende de alvo, cena, permissões e identidade de personagem. Não foram inventados HP, dano, cura, custos, tempo de cast nem cooldown. O novo RPC só escolhe **postura de locomoção**, sem autorizar um ataque. Ainda faltam a seleção autenticada de personagem, o executor de skills no Dedicated Server, animações direcionais para strafe e testes reais de latência. A compatibilidade visual das animações do Manny com strafe depende do Animation Blueprint atual.

**Nota de input:** `Q`/`E` são temporários; `E` poderá ser reservado para interação com NPC quando esse sistema for importado do cliente original. Não criar atalho paralelo por enquanto.

**Compilação:** código revisado por inspeção estática; compilação no Visual Studio/UE 5.8 no PC é necessária.
