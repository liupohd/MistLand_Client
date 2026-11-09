# MistLand — C48: seleção revalidada antes de entrar com Manny

O botão de entrada não realiza mais viagem apenas porque um `role_id`
estava na listagem anterior. Ele solicita `POST character.php?action=select`
com a sessão web atual e o `role_id` selecionado. O PHP resolve a conta pela
sessão em `mistland_auth`, consulta `mistland.mistland_character` com
`WHERE account_id = ? AND role_id = ?` e retorna os dados reais do personagem.
Sem personagem pertencente à conta, responde 404 sem expor outros usuários.

O cliente Unreal verifica a resposta, compara o ID com a escolha pendente e
a lista recebida, conserva nome e nível da resposta no contexto local e só
então agenda `OpenLevel(/Game/Maps/MistLand_World)` no próximo tick.
Falha de rede, expiração de sessão, JSON incorreto, troca de mapa, clique
duplicado ou falta de titularidade **não abrem o mundo**.

Essa verificação é um passo de integridade do fluxo **apenas em
Development/Standalone**. Ela não autentica uma conexão ao Dedicated
WorldServer nem autoriza movimentar inventário, ganhar itens ou jogar
online. O próximo porte deve usar sessão autenticada nativa no LoginServer,
resolver o role_id na autoridade e só então executar comandos de inventário.

## Aplicação na máquina principal

1. GitHub Desktop: Pull de `htdocs` e `MistLand_Client` na `main`.
2. Se o Apache não estiver servindo diretamente a pasta `htdocs` do Git,
   copiar o PHP atualizado para o local usado pelo XAMPP.
3. Fechar o Unreal Editor, abrir novamente UE 5.8 e compilar.
4. No mapa `Entry`, em Play Standalone: entrar, selecionar Test1 e clicar
   **ENTRAR COM MANNY (DESENVOLVIMENTO)**. O status deve informar que está
   confirmando o personagem da conta antes de abrir o mundo.
5. Se o PHP estiver desatualizado, a API rejeitará `action=select` (404);
   não há fallback que pule a confirmação.
6. No `Output Log`, confirmar que o nome, o nível e o role_id são os dados
   recebidos da API quando `MistLand_World` for carregado.

Compilação UE/XAMPP e execução locais não puderam ser verificadas via GitHub.
Nenhum script de teste adicional, branch de trabalho, dado falso, nova tabela,
mudança de inventário ou retorno do MetaHuman foi introduzido.
