# MistLand - Varredura do Jogo Antigo (Drive)

**Data:** 05/12/2026  
**Fonte:** Google Drive — pasta `MistLand_client` → `u3d_xmad` → `Assets/Game/Lua/game`

---

## Mecânicas de Gameplay Utilitárias Encontradas

### 1. Clique no Mapa para Andar (MapFind)
- **Pasta:** `mapfind/`
- **Arquivos principais:**
  - `map_find_ctrl.lua`
  - `map_find_data.lua`
  - `map_find_view.lua`
  - `map_find_rush_view.lua`
  - `map_find_reward_view.lua`
- **Função:** Sistema de busca e deslocamento no mapa (clique para andar / pathfinding)
- **Status:** Existe e pode ser portado/atualizado

### 2. Sistema de Player (Pasta `player/`)
Sistemas relacionados ao personagem:

| Pasta / Sistema | Observação |
|-----------------|------------|
| `wing/` | Asas (já planejamos converter em mobilidade) |
| `skill/` | Skills (precisa reboot modular) |
| `title/` | Títulos (podemos dar utilidade) |
| `package/` | Inventário |
| `reincarnation/` | Reencarnação |
| `equipment_shen/` | Equipamentos especiais |
| `mojie/` | Sistema MoJie |
| `luoshu/` | LuoShu |
| `zhuansheng/` / `zhuanzhi/` | Reencarnação / mudança de classe |

### 3. Outros Sistemas Visíveis no `game/`
- `appearance/` — Aparência / cosméticos
- `arena/` — Arena
- `boss/` — Bosses
- `chat/` — Chat
- `city_combat/` — Combate em cidade
- `camp/` — Acampamento / base?
- Vários sistemas de atividade e recompensa

---

## Observações

- O jogo antigo tem **dezenas de sistemas** em Lua
- A mecânica de **clique no mapa** existe (`mapfind`)
- Asas (`wing`) existem e podem ser reaproveitadas como mobilidade
- Skills, títulos, inventário e equipamentos estão presentes
- Muitos sistemas de poder (anéis, pets, etc.) ainda precisam ser localizados com mais precisão

---

## Próximos Passos Sugeridos

1. Ler o `map_find_ctrl.lua` para entender o clique no mapa
2. Localizar o sistema de montaria (troca rápida)
3. Mapear quais sistemas de poder valem a pena portar

---

**Documento parcial da varredura do Drive.**
