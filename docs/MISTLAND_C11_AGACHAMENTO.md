# MistLand — C11 • Agachamento nativo e base para deslize

## Entregue neste checkpoint

- `AMistLandExplorerCharacter`: agachamento **nativo de `ACharacter::Crouch/UnCrouch`**. `UCharacterMovementComponent` permite agachar, reduz altura da cápsula de 90 cm para 56 cm e limita velocidade agachado a 240 cm/s.
- `ToggleCrouch()` é `BlueprintCallable`: serve tanto ao Enhanced Input quanto a um botão de interface mobile no futuro. Não adicionamos componente de movimento paralelo, RPC manual nem duplicação da lógica de crouch. O agachamento usa flags do movimento nativo para replicação/predição.
- **Teclas:** `Ctrl esquerdo` ou `C` alternam agachar/levantar. Clique do analógico direito no controle também alterna.
- **Câmera:** desloca o enquadramento vertical suavemente enquanto agachado. A prévia de FOV de corrida não ocorre no agachamento.
- **Interações:** sprint e esquiva não ativam enquanto agachado. Na hora de levantar, a Unreal verifica se há espaço livre sobre o personagem (por exemplo, um teto baixo). Agachar exige contato com o chão.
- **Deslize:** ainda NÃO implementado. A intenção é no futuro diferenciar `Ctrl` + sprint/velocidade alta (slide) de `Ctrl` em velocidade normal (crouch), respeitando geometria, stamina, cooldown e servidor.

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
