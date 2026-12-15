# MistLand - Sistema de Actor e Mobilidade

**Checkpoint:** 29/11/2026  
**Status:** Análise do código antigo + proposta de reboot

---

## 1. O que existe hoje (código antigo)

### Scripts principais
- `ActorController.cs` — controle geral, projéteis, hits, triggers
- `MoveableObject.cs` — movimento controlado pelo Lua
- `ActorQingGong.cs` — sistema de movimento aéreo (QingGong / gliding)

### Comportamento atual
- Movimento em grande parte controlado via Lua (`SetPosition`, `Move`, etc.)
- Personagem é fixado no chão com raycast
- Existe sistema de QingGong (planagem/voo com curvas e gravidade custom)
- Detecção básica de água
- Triggers acoplados (efeitos, câmera, passos, shake)

---

## 2. Proposta de Reboot

- Manter o sistema de upgrade das asas e cosméticos
- Converter em **utilidade** (mobilidade), não poder bruto
- Asas: planar no início → voo curto no mid → voo melhor no late
- Montarias com tiers (terrestres rápidas, aladas com voo)
- Troca rápida de montaria mantida
- QingGong (salto triplo + planagem) recuperado e modernizado

---

**Documento de Actor e Mobilidade.**
