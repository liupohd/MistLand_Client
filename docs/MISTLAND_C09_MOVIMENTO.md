# MistLand — C09 • Ajuste da sensacao de movimento

**Objetivo:** tornar o gameplay de exploracao responsivo antes de incorporar modelos/animacoes. Os valores sao perfil inicial de ajuste, nao balanceamento definitivo.

## O que mudou

- **Movimento:** `JogSpeed=500` cm/s, `SprintSpeed=720` cm/s, aceleração `2800`, frenagem `2600`, atrito de chão `7`, giro `780 graus/s`, melhor controle no ar `0.45` e salto `590`. Essas constantes são editáveis na classe C++ para refino futuro.
- **Câmera:** spring arm com lag de posicao curto (`18`, distancia max `45`), colisão ativada e sem atraso de rotação (mouse imediato). FOV padrão `83`, FOV de sprint `92` com interpolação somente local; zoom por roda do mouse entre `260` e `600` cm.
- **Input de câmera:** mouse e analógico direito **separados**, pois delta de mouse não deve ser multiplicado por tempo e analógico **deve**. Sensibilidade inicial 0,20 grau por unidade do mouse; stick 130 graus/s; pitch limitada a -68 a 52 graus. Esquiva aceita direção de movimentação recebida do jogador (ou frente da câmera quando parado); servidor normaliza a direção e continua decidindo custo, cooldown, tipo de terreno e impulso.
- **Sprint:** aceleração da camera/FOV local pode antecipar a confirmação visual sem permitir ao cliente alterar velocidade ou stamina no servidor.
- **Sem assets de teste**: não colocamos mannequin nem substituímos a malha final do projeto.

## Como verificar na Unreal (PIE)

1. Fechar Unreal, sincronizar GitHub Desktop `main`, reabrir e compilar C++.
2. `MistLand_World` com `PlayerStart`, GameMode do projeto e sem override de outra classe.
3. WASD para direção (frente da câmera), mouse para olhar, roda para zoom, Shift + WASD para sprint, Alt para esquiva, Espaço para pular. Tente olhar com mouse rapidamente e experimentar troca de direção e frenagem.
4. Ainda é uma **cápsula invisível**: sem personagem, Animation Blueprint, animações de corrida/esquiva, VFX ou SFX, a percepção de velocidade e impacto continua limitada. Não prometer sensação final antes dessa integração.
5. Após teste local, ajustar constantes por feedback do criador e verificar input em dispositivos móveis/controle e multiplayer PIE antes do build dedicado.

## Limites conhecidos

- Sprint e dodge continuam sendo tratados em RPC + replicação sem uma classe de `CharacterMovement` com `FSavedMove` dedicada a esses estados. Em rede com latência, especialmente a esquiva, poderá necessitar de predição/correção mais sofisticada. **Não há garantia de fluidez multiplayer de produção neste checkpoint.**
- O `FOV` antecipado é apresentação local, não prova de sprint autorizado pelo servidor.
- A direção de esquiva vinda do cliente é um vetor plano; o servidor valida seu tamanho via normalização e rejeita NaNs, mas o jogador pode escolher livremente uma direção como parte dos controles. O servidor continua autoritativo sobre o impulso.
- Ainda não implementados: corpo 3D, Animation Blueprint, escalada, planador, combate, HUD mobile e transição entre mundos.

**Próximo bloco recomendado:** ligar um avatar 3D com skeleton e animações no personagem nativo, idealmente originado dos recursos do cliente legado se tecnicamente viável. Esse passo define grande parte da sensação final de movimento.

Veja [visão do jogo](MISTLAND_VISAO_E_DIRETRIZES.md) e [C08](MISTLAND_C08_EXPLORACAO.md).
