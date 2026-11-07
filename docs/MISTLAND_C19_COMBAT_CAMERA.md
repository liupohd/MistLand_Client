# MistLand — C19: câmera de combate e zoom preservado

**Checkpoint anterior:** C18 `45a7582` — esquiva aprovada em teste real no Unreal. Este bloco deliberadamente NÃO altera `DodgeImpulse=1800`, `DodgeTravelDuration=0.26`, stamina, cooldown, spring-arm collision, o movimento de strafe nem as RPCs de combate.

## Implementado no personagem existente

- Ao travar um ator elegível com `Tab`, o spring arm ajusta suavemente o afastamento conforme a distância visual do alvo, com limites respeitando `CameraZoomMin` e `CameraZoomMax`. Nenhum ajuste muda distância permitida de skills, hitbox, alvo autorizado ou estado do servidor.
- O FOV de lock-on padrão é 86° (livre: 83°; sprint: 92°), com interpolação. A câmera desloca-se discretamente para o ombro (30 cm no `SocketOffset.Y`) durante o lock e retorna ao centro após destravar.
- A distância preferida da câmera livre fica guardada em `FreeCameraArmLength`. Ao liberar o lock-on, a câmera interpola de volta ao zoom que o jogador havia escolhido, sem saltares bruscos. Ajustes pelo Zoom API durante a recuperação atualizam o valor preferido sem substituí-lo pelo enquadramento temporário.
- Com alvo travado, a **roda do mouse alterna o alvo**, via função `CycleCombatTarget` de C15. Sem alvo, a roda continua controlando zoom exatamente como antes. `Q/E` e D-pad também permanecem para troca.
- Controles de alvo, visibilidade, oclusão, strafe, preview de 4 habilidades + ultimate continuam os mesmos. O conteúdo não cria HUD, dano, ataque ou animação fake.

## Teste direto no MistLand_World

1. Faça Pull da `main`, compile o C++ na Unreal e abra o mapa.
2. **Sem alvo:** use a roda para ajustar o zoom de preferência; corra e teste o FOV normal.
3. **Com alvo:** use `Tab`. Observe o ajuste suave da distância da câmera, FOV e ombro enquanto caminha em direção ao alvo e se afasta.
4. Com dois alvos elegíveis, mova a roda do mouse: ela troca o alvo, em vez de alterar o zoom. `Q/E` devem continuar funcionando.
5. Destrave com `Tab`, ou saia do alcance: a câmera volta ao **zoom anteriormente escolhido** com suavidade, sem alterar a velocidade do personagem.
6. Teste `Alt` normalmente, com e sem trava. A esquiva permanece no ponto aprovado pelo jogador: impulso 1800, deslocamento 0,26s. Faça um teste PIE com 2 jogadores para garantir que o ajuste da câmera não afete outros clientes.

## Escopo e limites

Todo o enquadramento é **local/cosmético**, sem RPC nem acesso a persistência. Cálculo de dano, hostilidade e execução de `SkillBase::Perform` continuam pendentes da identidade autenticada do personagem e do contrato real do servidor legado.

Não foram adicionados `.uasset`, novas classes, personagens, branches, scaffolds de teste, mapas nem serviços. Compilação em UE5.8 e resultado visual do C19 ainda precisam ser confirmados no computador do desenvolvedor.
