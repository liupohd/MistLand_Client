# MistLand - Plano Visual e Motor Gráfico (Unreal Engine)

**Data:** 29/11/2026  
**Objetivo:** Alcançar qualidade visual próxima às referências de IA geradas (classe selection + cinemáticos)

---

## 1. Checklist das Referências Visuais

### Referências principais recebidas

| Referência | Tipo | Características principais | Uso no MistLand |
|------------|------|---------------------------|-----------------|
| **Sombria (Class Selection)** | Imagem UI + Personagem | Noite, água, cerejeiras, energia roxa, arquitetura asiática, UI limpa | Base para tela de seleção de classe e visual noturno |
| **Personagem Rosa/Branco (Sunset)** | Imagem UI + Personagem | Pôr do sol, ilhas flutuantes, água, lanternas, estilo doce/elegante | Variação de estilo e cenários diurnos/entardecer |
| **Vídeo AILLUSORY (cinemático)** | Vídeo AI | Cidades japonesas, carros, motos, praias, iluminação cinematográfica, cores vibrantes | Direção de iluminação, composição e sensação cinematográfica |
| **VFX Laser Beam / Tornado** | Referências de VFX | Efeitos procedurais, partículas, flash frames | Base para skills e efeitos especiais |
| **VFX gerados (Meteoro, Assassino, etc.)** | Imagens + Vídeos | Estilo anime/dark fantasy | Referência de efeitos de skills |

### Direção visual consolidada

- **Estilo:** Anime estilizado de alta qualidade (não realista puro, não cartunesco demais)
- **Iluminação:** Cinematográfica, com contraste forte e cores vibrantes
- **Ambientes:** Ricos, com água, arquitetura temática, partículas e atmosfera
- **Personagens:** MetaHuman estilizado (proporções anime leves + qualidade alta)
- **UI:** Limpa, temática, com brilhos e elementos flutuantes
- **Sensação geral:** “Curta-metragem” / novelas de IA do TikTok com qualidade de jogo

---

## 2. Plano Técnico no Unreal Engine

### Fase 1 – Fundação Visual (1–2 meses)

| Item | Tecnologia | Prioridade | Observação |
|------|------------|------------|------------|
| Personagens | MetaHuman + stylized materials | Alta | Usar MetaHuman Creator com ajuste de estilo |
| Iluminação | Lumen + Sky Atmosphere | Alta | Base de toda a qualidade visual |
| Pós-processamento | Color Grading + Bloom + DOF | Alta | Essencial para o look cinematográfico |
| Água | Water System (Unreal) | Média | Usado nas referências |
| Partículas básicas | Niagara | Média | Pétalas, brilhos, auras leves |

---

**Documento do Plano Visual Unreal.**
