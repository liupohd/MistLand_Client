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

## C42 FIX — Erro Live Coding LNK2019 de WinCred (08/11/2026)

O usuário confirmou que os 11 arquivos C++ **compilaram**, mas a etapa posterior de **linkedição do patch Live Coding** falhou em `__imp_CredWriteW`, `__imp_CredReadW`, `__imp_CredDeleteW`, `__imp_CredFree` (LNK2019/LNK1120). Os avisos `C4996` sobre `GetMovementBase` vêm de `Character.h` da Unreal 5.8 e não impedem o link.

**Correção aplicada:** a implementação de `MistLandRememberMe.cpp` passou a usar `FPlatformProcess::GetDllHandle("Advapi32.dll")` e `FPlatformProcess::GetDllExport` para carregar as quatro funções por ponteiros tipados `WINAPI`; as chamadas diretas de `Cred*W` foram removidas. Se a DLL ou alguma função estiver indisponível, os métodos falham de forma fechada (não salva/recupera a credencial e pede login manual). A biblioteca `Advapi32.lib` deixou de ser requisito de link e sua entrada foi removida do `Build.cs`.

Assim, o objeto compilado **não precisa dos quatro símbolos `__imp_Cred*`**, inclusive durante os patches de Live Coding. Continua sendo a API oficial do Gerenciador de Credenciais do Windows; a senha nunca é persistida, somente a credencial refresh da conta.

### Como validar localmente

1. GitHub Desktop: Pull da main do cliente MistLand.
2. Feche **completamente** o Unreal Editor (incluindo qualquer sessão Live Coding). Reabra o projeto para recarregar `Build.cs`.
3. Compile e inicie Play no Entry. Confirme que não há LNK2019/LNK1120 de `Cred*`.
4. Login manual com **Manter conectado**; fechar e reabrir o game; após o loading deve restaurar a sessão via API do site C05.
5. Se recompilar com Live Coding novamente, o patch não deve depender da import library `Advapi32.lib`.

**Status:** correção publicada após revisão estática. **Sem compilação/linkedição executadas nesta sessão** — a confirmação final depende do build na Unreal local.

## C47 — Recuperação confiável do login automático no Windows

O jogo já tinha `Manter conectado neste PC (30 dias)` marcado por padrão, mas a tela avançava para a seleção mesmo quando `CredWriteW` falhava. A mensagem curta na tela de login era destruída no salto para a lista de personagens; o usuário percebia apenas que precisava digitar a senha outra vez.

**Correção no cliente:**
- O armazenamento principal continua sendo o **Gerenciador de Credenciais do Windows**, mas agora a operação verifica o token por leitura imediata.
- Se WinCred estiver indisponível/falhar, o cliente salva o token de renovação **criptografado com a API DPAPI do próprio Windows (`CryptProtectData`)** dentro de `Saved/MistLand/Auth/refresh_<hash>.bin`; nunca salva a senha ou o token puro. DPAPI é vinculada ao usuário Windows, não usa `CRYPTPROTECT_LOCAL_MACHINE`. Ao recuperar, `CryptUnprotectData` decifra somente na memória e a área temporária é zerada.
- O fallback criptografado passa a ter preferência sobre um eventual registro velho de WinCred depois da rotação do token. Se WinCred grava/valida com sucesso, remove o fallback antigo. Ao escolher **SAIR / TROCAR CONTA**, ambos os locais são apagados e o token é revogado no site como antes.
- O boot mantém a ordem obrigatória: verifica atualizações no site, depois recupera a sessão web `action=refresh`, e então busca os personagens da conta. Não altera `mistland_auth`, não cria SQL e não concede entrada no WorldServer.
- Caso ambos os armazenamentos falhem, um aviso aparece **na seleção depois de carregar os personagens**, em vez de desaparecer quando troca de tela. O Output Log registra apenas sucessos/falhas de armazenamento e restauração, **nunca tokens, senhas ou payload HTTP**.
- Não é necessário reimportar migrations: a tabela existente `mistland_auth_refresh` e a API C05 continuam válidas.

**Como confirmar:**
1. Pull `MistLand_Client` e compilar com Unreal 5.8 (reiniciar editor após trocar os C++).
2. Abrir `Entry`, verificar atualizações e entrar **uma única vez** com `Manter conectado neste PC (30 dias)` marcado.
3. Encerrar o Play ou fechar o jogo **sem clicar SAIR / TROCAR CONTA** — esse botão encerra intencionalmente o login automático.
4. Abrir o jogo novamente: após a verificação, deve ir automaticamente à seleção, sem pedir senha. Se a conta tiver `Test1`, ela deve aparecer da API real.
5. No Output Log, filtrar `MistLand AutoLogin`; devem aparecer mensagens de credencial salva/verificada, encontrada e sessão restaurada. Não copiar conteúdo sensível dos arquivos do Windows para tickets.

**Status:** publicado e verificado estaticamente no Git; a compilação e o teste de reabertura no Windows local ainda são necessários.
