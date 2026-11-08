# MistLand — C42 Auto Login Windows / C41 include fix

## Corrigido: erro fatal C1083

O arquivo se chama `SMistLandCharacterFrontEnd.h`; o `SMistLandCharacterFrontEnd.cpp` incluía erroneamente `MistLandCharacterFrontEnd.h`. O **C41 FIX `9fc54f0`** corrige esse include exato. Os avisos `GetMovementBase` mostrados no log vêm da Unreal Engine 5.8 e não impediram a compilação.

## Fluxo C42

1. O boot continua verificando atualizações no site. Se a verificação falhar ou indicar conteúdo pendente, não faz login automático.
2. Em `UpToDate`, abre o login; no **Windows**, procura uma credencial refresh de 30 dias no Gerenciador de Credenciais do Windows para a URL da API configurada.
3. Se houver token armazenado, faz `POST /api/mistland/account.php?action=refresh` com o token no corpo JSON, **nunca na URL**. O site C05 valida no `mistland_auth`, gira a credencial e emite nova sessão web.
4. Em sucesso, salva a credencial rotacionada no Gerenciador de Credenciais e segue para a prévia de seleção de personagem em builds não-Shipping; não valida entrada no WorldServer.
5. Ao entrar manualmente, uma opção **Manter conectado neste PC (30 dias)** vem marcada no Windows. O login manda `remember: true` no JSON e, se o site responder com refresh válido, o Windows guarda apenas o token de renovação (não a senha). Desmarcar impede salvar e remove a credencial anterior desse endpoint.
6. Ao voltar da seleção para o login (Trocar de conta), o cliente apaga o token local, zera sessão web e tenta `action=logout` para revogar no servidor; a limpeza local não depende de conexão.
7. HTTP 401/`invalid_refresh`: remove somente o token inválido e mantém o login manual disponível. Erro HTTP/rede/503: mostra falha e **não apaga** a credencial, para uma nova tentativa em outra abertura.
8. Em outras plataformas, lembrança de login fica indisponível por padrão (sem armazenamento inseguro de senha em `.ini` ou Saved).

## Banco e site

A atualização de código no **site `liupohd/htdocs`, C05**, exige aplicar a migration incremental **`sql/migrations/003_auth_refresh.sql`** no MySQL `mistland_auth`; não repetir migrações anteriores nem apagar contas. O `account.php` agora aceita `remember`, `refresh` e `logout`. Se o site ainda estiver na C04 ou sem a nova tabela, não será possível manter conectado.

## Segurança

- Uso da API: HTTPS externo obrigatório; HTTP local permitido só durante desenvolvimento.
- Token de 30 dias guardado com `CredWriteW/CredReadW/CredDeleteW` do Gerenciador de Credenciais. Token específico da URL da API, com persistência por usuário no PC local. A chave de registro fica separada por URL.
- Senhas nunca guardadas; tokens não impressos em logs. Token web não concede privilégios VIP nem acesso a personagens/instâncias.
- Tokens de refresh são rotacionados pelo servidor, têm escopo de identidade web e duração de 30 dias desde último uso. A opção de auto login pode ser desativada na tela de Login.

## Verificação local

1. Pull no site `htdocs` e aplicar só `sql/migrations/003_auth_refresh.sql` no phpMyAdmin do `mistland_auth`.
2. Fazer Pull no `MistLand_Client`, fechar Editor para regenerar/compilar módulos Unreal 5.8. Confirmar que C1083 desapareceu.
3. Apache e MySQL ativos; executar mapa Entry, entrar uma vez com usuário/senha deixando **Manter conectado** marcado.
4. Fechar o jogo, reabrir e conferir: loading de atualizações -> login automático -> prévia de seleção (no desenvolvimento), sem redigitar senha.
5. Desligar Apache: refresh falha, mas o token deve continuar no Gerenciador de Credenciais. Ligar novamente e reiniciar o jogo.
6. Sair/Trocar conta: token removido e login manual exibido na próxima inicialização.

**A execução local e a compilação UE5.8 do C42 ainda precisam de confirmação.**
