# MistLand C20 — Corrigir zoom durante o lock-on e aproximação ao alvo

Contexto: o jogador confirmou na Unreal que o C19 travava o alvo, mas a roda do mouse deixava de controlar o zoom e a câmera não se aproximava de forma perceptível quando o personagem chegava perto. Correção direta no `main` do cliente Unreal; mantém a esquiva aprovada do C18.

## Causas verificadas no C19

1. `AMistLandPlayerController::HandleZoom` alterava a semântica da roda do mouse para `CycleCombatTarget` quando havia lock-on. Logo, o zoom manual ficava deliberadamente inacessível.
2. A fórmula `FreeCameraArmLength * 0.88 + Distance * 0.10`, limitada por `CameraZoomMin=260`, alterava pouco o enquadramento e nunca permitia uma câmera tão próxima quanto a necessária em combate.

## Correção no mesmo personagem

- A roda agora **sempre chama `AdjustCameraZoom`**, com ou sem alvo travado. Troca de alvos permanece em `Q`, `E` e D-pad esquerdo/direito.
- Com lock-on, `GetCombatCameraDesiredArmLength(Target)` reduz a distância da câmera conforme o personagem se aproxima do alvo: `FreeCameraArmLength - clamp((1000 - distância_ao_alvo)*0.30, 0, 210) + LockedCameraZoomOffset`.
- O limite mínimo da câmera travada agora é **185 cm**, independente do mínimo de exploração **260 cm**; ambos são editáveis. O máximo continua sendo `CameraZoomMax` (600 cm por padrão).
- A rolagem manual durante a trava ajusta `LockedCameraZoomOffset`, separado da aproximação automática. O ajuste manual persiste ao trocar de alvo e é reiniciado ao travar pela primeira vez ou destravar.
- O zoom preferido para explorar continua salvo em `FreeCameraArmLength`: ao soltar `Tab` a câmera retorna gradualmente ao valor anterior. O Spring Arm segue com colisão habilitada, portanto geometria pode encurtar a distância real da câmera.
- FOV, orientação de strafe, movimentação, animação e regras de aquisição do alvo não foram alterados.

## Teste na Unreal

1. Fazer Pull da `main` e compilar. Abrir `MistLand_World`, entrar em PIE com um alvo marcado `MistLandCombatTarget`.
2. Ajustar o zoom com a roda **antes** de travar. Em seguida, pressionar `Tab` e verificar que a roda **continua aproximando/afastando** a câmera.
3. Com a trava ativa e sem usar a roda, caminhar na direção do alvo: a câmera deve chegar mais perto suavemente. Afastando-se do alvo, o spring arm volta a um enquadramento mais aberto.
4. Alternar alvo usando `Q/E`; o ajuste manual do zoom travado deve continuar funcionando. A roda não deve trocar o alvo.
5. Destravar: a câmera retorna ao zoom livre escolhido antes do combate. Sem alvo, a roda continua controlando o zoom normalmente.
6. Experimentar `Alt`: a esquiva mantém `DodgeImpulse=1800` e `DodgeTravelDuration=0.26`, sem mudanças de stamina/cooldown.

O editor Unreal 5.8 não foi executado aqui; comportamento visual e compilação dependem de validação local. Sem projeto ou suíte paralela de testes, sem novos assets ou serviços, sem alterações no backend.
