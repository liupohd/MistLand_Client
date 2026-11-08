# C35 FIX — recuperar URL da API no Editor sem comprometer Shipping

## Diagnóstico

O C35 guarda `ManifestUrl=http://127.0.0.1/api/mistland/manifest.php` em `Config/DefaultGame.ini`. A captura de tela do desenvolvedor mostrou `Falha: URL de atualizacoes nao configurada.`, que ocorre **antes** de a consulta HTTP ser iniciada. Portanto, não comprova problema com Apache, DNS nem PHP. A configuração do jogo pode não ter sido recarregada após Pull em uma sessão do Editor já aberta. É uma hipótese plausível, não diagnóstico definitivo da máquina.

## Correção

- Continua lendo primeiro a configuração de `GGameIni` (prioridade para a URL configurada).
- Se a URL estiver vazia **somente em builds não-Shipping**, usa `http://127.0.0.1/api/mistland/manifest.php` e registra um `Warning` com o caminho do `GGameIni`. Não entra automaticamente no mundo.
- Se `ProjectVersion` ou `BundledContentVersion` também não estiverem acessíveis, usa os valores *compilados do checkpoint de desenvolvimento* `0.1.0` e `0`. Registra aviso no Output Log. Ambos são placeholders da build de desenvolvimento; devem ser atualizados junto ao versionamento quando evoluirmos a distribuição.
- No **Shipping**, faltou qualquer configuração: erro e bloqueio normal. HTTP local permanece proibido no Shipping; endpoints externos exigem HTTPS. O processo da API continua validando código HTTP, JSON, versões, conteúdo e campos do manifesto.
- Não altera conteúdo do mundo, menus, GameMode, Dedicated Server nem sistema de login; nenhum download falso foi adicionado.

## Validação local

1. Atualizar o repositório **cliente** pelo GitHub Desktop, fechar **completamente** a Unreal e abrir/compilar novamente.
2. Confirmar que `Config/DefaultGame.ini` local tem `[MistLandUpdates]`, `ManifestUrl=http://127.0.0.1/api/mistland/manifest.php` e `BundledContentVersion=0`. Se faltar, conferir o Pull.
3. Iniciar Apache no XAMPP com `liupohd/htdocs` sincronizado e testar no navegador: `http://127.0.0.1/api/mistland/manifest.php?platform=windows`. Resposta JSON deve ter `service: mistland-updates`, `channel: development`, `files: []`.
4. Abrir Entry no Editor e dar Play. Deve sair de `Consultando versoes no site MistLand...` para `Cliente 0.1.0 e recursos 0 atualizados...` **somente com HTTP 200 e manifesto correto**.
5. Com Apache desligado, tentar novamente. Deve mostrar falha de conexão, não `UpToDate`.
6. Em caso de erro, enviar a **primeira linha `MistLand Update:` do Output Log**; ela distingue configuração ausente de falha no site.

**A compilação UE 5.8 local deste fix ainda não foi confirmada; o commit apenas passou por revisão estática e conferência no GitHub.**
