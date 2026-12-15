# MistLand - Sistema de Geração Procedural de NPCs

**Data:** 30/11/2026  
**Objetivo:** Gerar NPCs únicos com etnias e roupas locais

---

## 1. Regras Principais

- NPCs são gerados **proceduralmente**
- Cada mundo tem seus próprios presets de etnia e roupa
- Evitar NPCs idênticos
- Variação em rosto, corpo, roupa e acessórios

---

## 2. Componentes da Geração

| Componente | Variação |
|------------|----------|
| Rosto | Presets por etnia + blendshapes |
| Tom de pele | Variação dentro da etnia local |
| Cabelo | Estilo, cor e comprimento |
| Corpo | Altura, peso e proporção |
| Roupa | Peças locais com variação de cor |
| Acessórios | Opcionais e variados |
| Idade | Jovem, adulto, idoso |

---

## 3. Por Mundo

Cada mundo cultural terá:

- Banco de presets de rosto (etnias locais)
- Banco de roupas tradicionais e cotidianas
- Paleta de cores de roupa
- Acessórios típicos
- Regras de combinação

---

## 4. Sistema de Unicidade

Para evitar NPCs iguais:

- Usar seed por NPC
- Combinar múltiplos parâmetros
- Ter variação suficiente em cada categoria
- Registrar combinações usadas em áreas densas (opcional)

---

## 5. Implementação Sugerida (Unreal)

```text
NPC Spawner
    ↓
Seleciona etnia local do mundo
    ↓
Gera rosto (MetaHuman presets + variação)
    ↓
Gera corpo
    ↓
Seleciona roupa local (com variação de cor)
    ↓
Adiciona acessórios (chance)
    ↓
Aplica materiais
    ↓
NPC único
```

---

## 6. Exemplo (Brasil)

| Parâmetro | Opções |
|-----------|--------|
| Etnias | Múltiplas (branca, negra, parda, indígena, asiática) |
| Roupas | Regionais + cotidianas |
| Cabelo | Grande variedade |
| Acessórios | Chapéus, colares, etc. |

---

## 7. Cuidados

- Não gerar combinações ofensivas
- Respeitar a cultura local
- Manter performance (usar LODs)
- Ter variação mesmo em grupos grandes

---

## 8. Próximos Passos

1. Definir presets de etnia por mundo
2. Criar banco de roupas locais
3. Montar o sistema de geração no Unreal
4. Testar em uma área com vários NPCs
5. Ajustar variação e performance

---

**Documento criado para o sistema de NPCs procedurais.**
