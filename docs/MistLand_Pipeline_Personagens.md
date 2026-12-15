# MistLand - Pipeline de Personagens

**Data:** 30/11/2026  
**Objetivo:** Criar personagens com qualidade visual alta, no estilo refinado das referências

---

## 1. Direção de Personagem

- **Base:** MetaHuman
- **Estilo:** Estilizado refinado (não realista puro, não anime exagerado)
- **Proporções:** Levemente estilizadas
- **Qualidade:** Alta (materiais, iluminação, detalhes)
- **Referência:** Telas de seleção que o usuário enviou

---

## 2. Pipeline

```text
1. Conceito visual (referência / IA)
        ↓
2. MetaHuman Creator (ajustes de rosto e corpo)
        ↓
3. Export para Unreal
        ↓
4. Ajuste de materiais (pele, cabelo, roupa)
        ↓
5. Roupas e armas específicas da classe
        ↓
6. Auras e efeitos leves (Niagara)
        ↓
7. Animações base
        ↓
8. Integração na tela de seleção e no jogo
```

---

## 3. Ajustes no MetaHuman Creator

| Parte | Ajuste recomendado |
|-------|--------------------|
| Rosto | Suavizar traços, manter elegância |
| Olhos | Um pouco maiores e expressivos |
| Corpo | Proporções levemente estilizadas |
| Cabelo | Alta qualidade, com simulação |
| Pele | Material refinado (não hiper-realista) |

---

## 4. Materiais

| Material | Recomendação |
|----------|--------------|
| Pele | MetaHuman default com leve ajuste de specular |
| Cabelo | Hair cards ou Groom (dependendo da plataforma) |
| Roupa | Tecido de alta qualidade + detalhes |
| Metal / Arma | Materiais com reflexo controlado |
| Emissivo | Usado com moderação (auras e efeitos) |

---

## 5. Por Classe

| Classe | Direção visual |
|--------|----------------|
| Guerreiro | Armadura elegante, presença forte |
| Ranger | Leve e ágil, tecidos e couro |
| Mago | Roupas fluidas, detalhes mágicos |
| Assassino | Escuro e elegante, silhueta afiada |
| Suporte | Claro, puro, detalhes dourados |
| Berserker | Mais bruto, mas ainda estilizado |

---

## 6. Performance

| Plataforma | Recomendação |
|------------|--------------|
| PC / Console | MetaHuman completo + Groom (se possível) |
| Mobile | Versão otimizada (LODs + hair cards) |
| Geral | Usar LODs do MetaHuman |

---

## 7. Integração

- Tela de seleção de classe
- Personagem jogável
- Cutscenes (Sequencer)
- Auras de classe e skills (Niagara)

---

## 8. Próximos Passos

1. Definir 1 classe piloto (recomendado: Sombria ou similar)
2. Criar o MetaHuman dessa classe
3. Montar a roupa e arma
4. Testar na tela de seleção
5. Ajustar materiais e iluminação
6. Replicar o processo para as outras classes

---

**Documento criado como guia do pipeline de personagens.**
