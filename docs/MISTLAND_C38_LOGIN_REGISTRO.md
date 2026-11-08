# MistLand — C38: telas nativas de Login e Cadastro inspiradas no cliente Unity original

## Fontes reais do cliente antigo (Google Drive)

- `Assets/Game/Lua/agent/pc/agent_view.lua`: o prefab `uis/views/agents/pc_prefab` usa `AccountName`, `Password` e `BtnLogin`. É o formulário original de **conta do PC**.
- `Assets/Game/Lua/agent/pc/agent_adapter.lua`: integra esse formulário à autenticação por canal, originalmente via HTTP/PHP. Não foi portado: o formato legado não é adequado ao login seguro atual.
- `Assets/Game/Lua/game/login/login_view.lua`: usa `uis/views/login_prefab` para a **seleção de servidor e personagem**, depois da entrada da conta; não é a tela de cadastro de conta.
- `Assets/Game/UIs/Views/Login/LoginView.prefab`: asset original localizado no Drive, mas o seu conteúdo Unity não pode ser utilizado diretamente como widget Unreal. Os sprites, animações e fontes definitivos exigem migração/arte próprios.
- Não foi encontrado um formulário de **cadastro de conta do PC** equivalente na árvore `agent/pc`; os campos nome, e-mail, senha e confirmação do cadastro são uma nova interface de produto, não cópia do prefab original.

## O que está implementado

- Após a confirmação real de versões pelo site, `Entry` troca automaticamente a tela de atualização pela **tela de Login**.
- Login agora contém campos de **usuário/e-mail e senha mascarada**, botão Entrar e botão Criar Conta.
- Criar Conta abre outra interface de **Cadastro** (usuário, e-mail, senha mascarada, confirmação mascarada), com botão Voltar para Login.
- As duas páginas são inteiramente distintas; o botão **Entrar no Mundo (Desenvolvimento)** continua somente na página Login e apenas em builds não-Shipping.
- O visual segue a direção roxa e dourada do MistLand, com painel central de campos e botões. Esta entrega ainda é Slate por código, sem assets gráficos `.uasset` nem tentativa de carregar prefabs Unity diretamente.
- Os botões fazem validação básica de campos e mostram feedback, sem fingir que a conta foi criada ou que o login foi aceito. Formulários não fazem chamadas de rede, não imprimem credenciais e não gravam senhas em PlayerPrefs ou arquivos.
- Ao mudar de página ou fechar o frontend, as senhas são apagadas dos campos e as referências aos widgets são liberadas.

## O que não está implementado

- O `MistLand_Server` atual não disponibiliza ainda autenticação/registro de conta concluídos; portanto **nenhuma conta é criada** ao clicar Cadastrar e o botão Entrar não autentica.
- Não existe seleção de personagem em C38; é o bloco posterior à autenticação.
- Validação real de email, proteção anti-abuso, hashing/criptografia de senha, recuperação de senha, políticas de sessão e persistência dependem do backend; a validação do C38 é exclusivamente visual.
- Os `.prefab` e sprites Unity não são executáveis em Unreal. Uma reprodução exata de arte do cliente antigo requer migrar/produzir os assets separadamente.

## Procedimento local

1. Pull da `main` no repositório `liupohd/MistLand_Client`, compilar Unreal 5.8.
2. Ligar Apache/XAMPP com a API do site; abrir `Entry` e dar Play.
3. A verificação automática deve concluir e trocar sozinha para a página **Entrar na sua conta**.
4. Digitar usuário/senha e usar Entrar: os campos são validados; deve informar que o LoginServer ainda não está integrado, sem navegar para o mundo.
5. Clicar **Criar Conta** para abrir o formulário de registro; testar validações e **Voltar para Login**.
6. O botão de desenvolvimento do C36 permanece somente em Login (build não-Shipping, mapa local Standalone).
7. Se a API de atualização falhar, não deve abrir nenhum formulário de conta.

**Compilação local não confirmada neste checkpoint**: a publicação contém código C++ e auditoria estática; validar na Unreal antes de considerar a entrega encerrada.
