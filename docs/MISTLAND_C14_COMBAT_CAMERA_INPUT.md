# MistLand — C14 • Primeira camada da gameplay de combate

**Base:** commit do cliente `f38b82f`. Apenas Unreal/C++, diretamente na `main`. Mantida a classe `AMistLandExplorerCharacter`, o `AMistLandPlayerController`, a câmera e o `CharacterMovement` já existentes; sem personagem novo, mapa de testes, componente de combate duplicado ou binário `.uasset`.

## O que já funciona em jogo

- **Travamento de câmera opcional:** `Tab` ou ombro esquerdo no controle localiza um ator do mundo explicitamente marcado com a tag `MistLandCombatTarget`, dentro do cone de visão da câmera, da distância configurada e sem parede bloqueando o canal `Visibility`. A câmera acompanha o alvo com interpolação enquanto o personagem se movimenta; novo toque libera o alvo. Fora de alcance, o travamento é removido.
- A seleção é **visual e local**. A tag não prova que o ator é inimigo, não autoriza PvP nem significa que um hit foi validado. A verificação real de vida, equipe, identidade, linha de visão, distância e cena ficará no Dedicated Server quando o SkillManager for portado.
- **Entradas preparadas:** mouse esquerdo / ombro direito = ação básica (slot 0); `1` a `4` = quatro habilidades; `R` / face superior do controle = ultimate (slot 5). A função nativa `PreviewCombatSlotInput` só envia um evento de apresentação `OnLocalCombatSlotPreview` para HUD/animador; não invoca RPC de combate nem altera HP, mana, cooldown, experiência ou inventário.
- Não existem ainda botões de todas as habilidades no controle; o layout final de gamepad e touch só será definido junto à interface. **O evento Blueprint não pode ser usado para aplicar dano ou premiação no cliente.**

## Como conferir no editor

1. Sincronizar `main` com o GitHub Desktop e compilar o projeto Unreal.
2. Abrir `MistLand_World`. Em um ator já existente que represente visualmente um possível alvo, adicionar **Actor Tags → `MistLandCombatTarget`** (somente para conferir a seleção local; não é cadastro de monstros).
3. Certificar que a malha ou componente principal desse ator bloqueia colisão **Visibility**. Posicioná-lo à frente do Manny, a menos de 1800 cm e sem parede.
4. Em PIE, pressionar `Tab`: a câmera deve acompanhar o ator ao andar. Pressionar `Tab` novamente libera. Alvos atrás ou ocultos por parede **não devem ser adquiridos**.
5. Pressionar mouse esquerdo, `1`, `2`, `3`, `4` e `R`: o C++ encaminha apenas uma intenção de UI para os slots 0–5. **Não deve aparecer dano, projétil ou consumo de recursos.**
6. Confirmar que WASD, Shift, Espaço, Alt, zoom e o agachamento **desativado** permanecem como antes. Verificar controles também em PIE multijogador antes de qualquer sistema autoritativo.

## Origem e limites do legado

Referência estudada no Drive: `legacy-skill-execution-audit.md`, derivada de `skillmanager.cpp` original. O fluxo do legado resolve o skill no slot do personagem via SkillPool, exige alvo para ataque, usa o próprio caster em ações sem alvo, e delega os efeitos a `SkillBase::Perform`. A execução retardada revalida identidade do alvo, cena e hostilidade. O custo de MP pode depender da cena. **Esses arquivos não justificam inventar multiplicadores, cooldowns ou dano.**

Por isso este C14 não declara um sistema de habilidade funcional e não envia sequer um RPC de combate ainda. Sem seleção de personagem e sessão autenticada, o futuro servidor não pode conceder skills ou habilidades reais ao pawn. Antes de liberar dano, precisaremos das definições `SkillBase` e dados reais, das regras de relação/alcance e do binding de skill pertencente ao personagem, tudo validado no Dedicated Server.

## Nota de implementação e revisão

Câmera é apenas cosmética; nenhum dado de combate é replicado deste bloco. Não mexer em `GameMode`, `InstanceManager`, MySQL, site, mapa nem pasta `Content`. Os valores de alcance/ângulo da câmera são apenas **parâmetros editáveis de UX**, não limites de habilidade.

A compilação de Unreal 5.8 e o comportamento PIE dependem do editor/Visual Studio da máquina de desenvolvimento; não foram executados neste ambiente.
