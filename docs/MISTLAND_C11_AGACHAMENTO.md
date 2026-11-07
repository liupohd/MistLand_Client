# MistLand — C11 • Agachamento nativo e base para deslize

## Entregue neste checkpoint

- `AMistLandExplorerCharacter`: agachamento **nativo de `ACharacter::Crouch/UnCrouch`**. `UCharacterMovementComponent` permite agachar, reduz altura da cápsula de 90 cm para 56 cm e limita velocidade agachado a 240 cm/s.
- `ToggleCrouch()` é `BlueprintCallable`: serve tanto ao Enhanced Input quanto a um botão de interface mobile no futuro. Não adicionamos componente de movimento paralelo, RPC manual nem duplicação da lógica de crouch. O agachamento usa flags do movimento nativo para replicação/predição.
- **Teclas:** `Ctrl esquerdo` ou `C` alternam agachar/levantar. Clique do analógico direito no controle também alterna.
- **Câmera:** desloca o enquadramento vertical suavemente enquanto agachado. A prévia de FOV de corrida não ocorre no agachamento.
- **Interações:** sprint e esquiva não ativam enquanto agachado. Na hora de levantar, a Unreal verifica se há espaço livre sobre o personagem (por exemplo, um teto baixo). Agachar exige contato com o chão.
- **Deslize:** ainda NÃO implementado. A intenção é no futuro diferenciar `Ctrl` + sprint/velocidade alta (slide) de `Ctrl` em velocidade normal (crouch), respeitando geometria, stamina, cooldown e servidor.

## Resultado observado em 07/11/2026 — pendência visual CONFIRMADA

O desenvolvedor testou `MistLand_World` na Unreal 5.8 com `SKM_Manny_Simple` e `ABP_Unarmed` carregados: ao apertar `C` ou `Ctrl`, **a câmera desce, mas o boneco permanece com postura ereta** (evidência: captura de tela do PIE enviada na conversa). A causa mais provável é que o `ABP_Unarmed` ainda não possui transição para animações agachadas. **Não afirmar que a cápsula reduziu e a velocidade mudou sem verificar no editor**; esses comportamentos estão configurados no C++ mas não foram confirmados por essa imagem.

**Critério de conclusão do agachamento visual, antes do slide/stealth:**

1. Inspecionar `Content/Characters/Mannequins/Anims/Unarmed` no editor para identificar o `ABP_Unarmed` e as sequências disponíveis; não presumir que existam `Crouch Idle` e `Crouch Walk`. Usar animações compatíveis com o esqueleto do Manny, por retarget se necessário.
2. No `ABP_Unarmed`, ler a propriedade nativa `IsCrouched` do `AMistLandExplorerCharacter`/CharacterMovement. Criar estados ou blend da postura agachada (parado e deslocando), com transições ao levantar. **Não criar outro personagem C++ nem novo agachamento duplicado.**
3. Ajustar animações para que pés e quadril acompanhem a cápsula e a câmera; **não achatar/escalar o mesh** para simular joelhos dobrados.
4. Validar no PIE: `C` abaixa o corpo e câmera; `WASD` executa caminhada agachada; `C` levanta; teto baixo impede levantar; `Shift` e `Alt` não executam sprint/esquiva agachado. Verificar estado de cápsula e `MaxWalkSpeedCrouched=240` em Detalhes/depuração.
5. Validar também em PIE com dois jogadores para confirmar postura replicada antes de evoluir para stealth.
6. **Distribuição:** animações e `ABP_Unarmed` alterados são arquivos `.uasset`, bloqueados atualmente pela cota Git LFS. Não apagá-los localmente nem forçar push de binários; definir armazenamento/versionamento antes da entrega em outras máquinas.

**Próximo checkpoint funcional:** animações reais de agachar (idle/caminhada/levantar) e validação da cápsula. **Depois** virão slide, ruído e percepção de inimigos.


## Limite visual importante

O **`ABP_Unarmed` do Third Person** que está instalado pode não ter estados/clipes de agachar. A física/cápsula e câmera funcionam, mas **não há garantia de que Manny flexione os joelhos corretamente** antes de integrarmos animações `Crouch Idle`, `Crouch Walk` e transições no Anim Blueprint. Não comprimir/achatar a malha com `SetRelativeScale3D` como solução falsa. Quando houver animações compatíveis, reutilizar `IsCrouched()` da classe existente; não adicionar outro estado de agachamento.

## Passo a passo no PC

1. Salvar e fechar a Unreal; no GitHub Desktop sincronizar o `main`. **Não enviar os `.uasset` importados do Third Person, porque a cota Git LFS está esgotada.**
2. Compilar `MistLand_ClientEditor Win64 Development` com editor fechado. Se houver erro, enviar o log completo.
3. Abrir `MistLand_World` e apertar `Play`.
4. `Ctrl` ou `C` para agachar/levantar; `WASD` para movimentar lentamente agachado. Testar `Shift` agachado (não deve acelerar), `Alt` agachado (não deve esquivar) e a câmera suave.
5. Se experimentar entrada de teto baixo, usar um objeto temporário no editor local, sem adicionar assets ao git, e verificar que o personagem não consegue levantar através do teto.
6. Na fase de animação, integrar crouch clips no `ABP_Unarmed`/sua futura instância de animação, preservando o código de movimento.

## Atenções

- O binário não foi compilado neste ambiente. Compilação e visual em UE 5.8 devem ser confirmados no computador do desenvolvedor.
- O sistema de slide futuro precisará de movimento autoritativo e predição dedicada (ou das capacidades nativas do CharacterMovement) antes de testes com latência. Não presumir que o crouch existente seja um slide.
- Os demais sistemas do C08–C10, Manny temporário e plano posterior de MetaHuman permanecem inalterados.
