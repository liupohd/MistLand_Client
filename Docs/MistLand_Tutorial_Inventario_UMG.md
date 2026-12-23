# Tutorial: Inventário UMG estilo SAO (Unreal Engine)

Guia passo a passo pra criar o inventário em Blueprint/UMG.

---

## Parte 1: Criar o Widget

### 1.1 Criar o Widget Blueprint
1. No Content Browser, clica direito → **User Interface** → **Widget Blueprint**
2. Nome: `WBP_Inventory`
3. Abre o widget

### 1.2 Estrutura básica
No Designer do Widget:

```
Canvas Panel (raiz)
└── Border (fundo do inventário)
    └── Vertical Box
        ├── Text Block (título "INVENTÁRIO")
        ├── Horizontal Box (moedas)
        │   ├── Text Block "Gold: "
        │   └── Text Block "Coin: "
        ├── Scroll Box
        │   └── Uniform Grid Panel (slots)
        └── Button "Fechar"
```

### 1.3 Configurar o Border (fundo)
- Seleciona o Border
- **Brush** → **Color**: R=0.05, G=0.05, B=0.08, A=0.9 (fundo escuro semi-transparente)
- **Padding**: 20
- **Anchors**: centro da tela
- **Size**: Width 500, Height 600

### 1.4 Uniform Grid Panel (slots)
- Colunas: 5
- Linhas: 4
- Slot Padding: 5

---

## Parte 2: Slot de Item

### 2.1 Criar Widget do Slot
1. Content Browser → **User Interface** → **Widget Blueprint**
2. Nome: `WBP_InventorySlot`
3. Estrutura:

```
Border (borda do slot)
└── Overlay
    ├── Image (ícone do item)
    └── Text Block (quantidade, canto inferior direito)
```

### 2.2 Configurar o Slot
- Border size: 64x64
- Border color: branco com alpha 0.3
- Image: placeholder (depois trocamos)
- Text Block: alinhado bottom-right, font size 12

### 2.3 Variáveis do Slot
No Graph do `WBP_InventorySlot`:
- `ItemId` (Integer)
- `ItemCount` (Integer)
- `bIsBound` (Boolean)

---

## Parte 3: Popular o Inventário

### 3.1 No WBP_Inventory (Event Construct)
1. Abre o Graph do `WBP_Inventory`
2. Event Construct → 
   - Get Player Character
   - Get Component by Class (MistLandInventoryComponent)
   - Salva em variável `InventoryComp`

### 3.2 Função: RefreshInventory
Cria uma função que:
1. Limpa o Uniform Grid
2. Loop nos BagSlots do InventoryComp
3. Pra cada item válido:
   - Create Widget (WBP_InventorySlot)
   - Set ItemId, ItemCount
   - Add Child to Uniform Grid (com row/column calculados)

### 3.3 Calcular posição no grid
```
Column = Index % 5
Row = Index / 5
```

---

## Parte 4: Abrir/Fechar

### 4.1 No Character ou PlayerController
1. Cria Input Action (ou usa Bind Key)
2. Tecla I → Toggle Inventory

### 4.2 Função ToggleInventory
```
if (InventoryWidget is valid)
    Remove from Parent
    Set InventoryWidget = null
else
    Create Widget (WBP_Inventory)
    Add to Viewport
    Set Input Mode Game and UI
    Show Mouse Cursor
```

---

## Parte 5: Estilo SAO

### 5.1 Cores
- Fundo: #0D0D14 (quase preto azulado)
- Borda: #FFAA00 (laranja SAO) ou #00AAFF (azul)
- Texto: branco
- Slot vazio: #1A1A22
- Slot preenchido: #2A2A35

### 5.2 Fonte
- Usa fonte sans-serif limpa
- Título: Bold, 20
- Itens: Regular, 12

### 5.3 Efeito de glow (opcional)
- No Border do inventário, adiciona um segundo Border atrás com:
  - Color: laranja/azul com alpha 0.2
  - Offset: 2px pra fora

---

## Parte 6: Conectar com o código C++

### 6.1 Expor dados do InventoryComponent
No `MistLandInventoryComponent.h`, as variáveis já são UPROPERTY, então o Blueprint consegue ler:
- `BagSlots`
- `Gold`
- `Coin`

### 6.2 Chamar Refresh do C++
Se quiser atualizar do código:
```cpp
// No character ou controller
if (InventoryWidget)
{
    InventoryWidget->RefreshInventory();
}
```

---

## Checklist

- [ ] Criar WBP_Inventory
- [ ] Criar WBP_InventorySlot
- [ ] Montar hierarquia de widgets
- [ ] Configurar cores estilo SAO
- [ ] Função RefreshInventory
- [ ] Input tecla I
- [ ] Testar com itens de teste

---

## Dicas

1. **Compile** o projeto C++ antes de abrir o editor (pra o componente aparecer no Blueprint)
2. Use **Is Valid** antes de acessar componentes
3. **Print String** pra debugar
4. Salva frequentemente
