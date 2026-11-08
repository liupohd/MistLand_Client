# MistLand — C39: formulário Unreal conectado à API MySQL do site

## Fluxo

1. Abre `Entry`, verifica automaticamente atualizações com a API C02.
2. Se `UpToDate`, abre Login C38. Os formulários agora usam POST JSON em `/api/mistland/account.php?action=login` ou `action=register` **no site atual**, sem credenciais na URL.
3. Cadastrar realiza inserção real na tabela `mistland_account` pelo PHP do site C03. Mostra sucesso apenas quando HTTP 201 retorna `ok=true, code=registered`. Clicar Voltar retorna à página de login.
4. Entrar verifica senha pelo PHP com `password_verify`; HTTP 200, `ok=true, code=authenticated`, token hex de 64 posições e scope `web-account` fazem o cliente manter temporariamente o token somente em memória do `UMistLandGameInstance`.
5. O token web **não concede admissão ao servidor do jogo**. A integração de sessão com `MistLand_LoginServer`, personagens e `WorldServer` fica para os próximos blocos. O modo de desenvolvimento local permanece independente e não é segurança de jogo.
6. Erros HTTP 401, 409, 422, 429, 503, ausência de JSON/HTTPS recebem feedback explícito e **não são tratados como sucesso**. A Unreal não persiste senha nem imprime token/credenciais em logs.
7. Em `Shutdown` ou ao mudar de página, requests em voo são canceladas com handlers desligados; passwords dos widgets são limpas. `WebSessionToken` é apagado no Shutdown.

## Configuração local

- Sincronizar `liupohd/htdocs` C03 e `liupohd/MistLand_Client` C39.
- Iniciar **Apache e MySQL** no XAMPP; aplicar `htdocs/sql/migrations/002_accounts.sql` ao MySQL e criar arquivo local Git-ignorado `htdocs/api/mistland/accounts.local.php` segundo o exemplo para a conexão real.
- `Config/DefaultGame.ini` recebe `[MistLandAccounts] AccountApiUrl=http://127.0.0.1/api/mistland/account.php`.
- HTTPS é necessário fora de loopback, inclusive em build Shipping. A URL `localhost` somente para desenvolvimento.
- Rodar `Entry` na Unreal 5.8. Depois de `UpToDate`, criar conta e em seguida fazer login. Respostas positivas exigem banco instalado e API funcional; sem banco, mostra erro 503, nunca sucesso fictício.

## Escopo e limitações

- O formulário de cadastro exige nome 3-24 (letras/números/underscore), email simples e senha 8-72 caracteres; o servidor PHP verifica os dados outra vez com regras de bytes e e-mail válido. Validação **autoritativa** é sempre no PHP.
- Registro por senha ainda não inclui verificação de e-mail, recuperação, CAPTCHA/MFA, bloqueio distribuído, verificação de sessões pelo LoginServer ou rate limit contra redes distribuídas. Revisar esses itens antes de abrir hospedagem pública.
- LoginServer C++ e Gateway não foram modificados. Não enviar tokens a portas internas nem marcar personagens como autenticados sem handoff com validação no backend.
- Web token transiente acessível somente a código do GameInstance; `HasWebAccountSession()` indica exclusivamente uma sessão no site, não um jogador online no mundo.
- Nenhuma branch ou testes paralelos; só código nos repositórios definitivos e SQL de migração, ainda não executada.
- Publicação verificada no GitHub; compilação Unreal local e execução XAMPP/MySQL não foram feitas neste ambiente.
