# Mecânicas Antigas a Reaproveitar

## Objetivo
Usar os conceitos do jogo antigo como base, mas adaptados para a gameplay mais ativa do MistLand.

---

## 1. Triggers de Animação

**Antigo:** ActorTriggers disparavam efeitos, sons e câmera a partir de eventos da animação.

**MistLand:**
- Usar **Anim Notify** do Unreal
- Mais limpo e fácil de manter
- Cada skill/ação pode ter notifies para:
  - Spawn de efeito (Niagara)
  - Som
  - Camera shake
  - Hit detection

---

## 2. Sistema de Projétil + Hit

**Antigo:** `PlayProjectile` e `PlayHurt` definiam de onde saía o projétil e onde acertava.

**MistLand:**
- Skills modulares
- Projétil visual com Niagara
- Hit detection mais responsivo (gameplay ativa)
- Pode ter projétil rápido ou melee com timing de hit

---

## 3. Feedback de Câmera

**Antigo:** Camera Shake e mudança de FOV durante skills.

**MistLand:**
- Manter e melhorar
- Shake leve em hits fortes
- FOV em dashes ou skills especiais
- Ajuda na sensação de combate ativo

---

## 4. Footsteps

**Antigo:** Som e efeito de passo.

**MistLand:**
- Som e efeito por tipo de chão
- Integrado com mobilidade

---

## 5. Be Hurt (Feedback de Dano)

**Antigo:** Feedback visual ao receber dano.

**MistLand:**
- Hitstop, shake, som e número de dano
- Pode variar por tipo de ataque (impacto, corte, mágico)
- Ajuda o jogador a entender o que está acontecendo

---

## Resumo

| Conceito | Vale reaproveitar? | Como |
|----------|--------------------|------|
| Triggers de animação | Sim | Anim Notify |
| Projétil + Hit | Sim | Skills + Niagara |
| Camera feedback | Sim | Shake + FOV |
| Footsteps | Sim | Som + efeito por chão |
| Be Hurt | Sim | Feedback de dano |

Essas mecânicas servem de base. A implementação no Unreal será nova e alinhada com a gameplay mais ativa.

---

**Documento de mecânicas antigas a reaproveitar.**
