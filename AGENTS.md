# Agentes · Arkham City GOTY

Antes de editar, leia o [guia do mod](README.md) e o [registro compartilhado dos quatro Arkham](https://github.com/Engrenagens-do-Passado/helen-gamehook/blob/main/docs/arkham-handoff.md). Consulte o grupo `helenhook` no Graphiti. Confira o estado do Git, a revisão integrada e as alterações dos outros agentes antes de editar e novamente antes de publicar.

## Cuidados deste jogo

Para a edição Steam 3718300 use Win32, D3D9, HUD em inglês, legendas nativas ligadas e o pacote de legendas ao vivo. O botão do Helen’s Remaster pertence à DLL em modo janela. F10 é opcional. O jogador também pode entrar com o mouse. PhysX é secundário.

Teste com e sem fala e confira a persistência após reiniciar. A prévia deve ceder a qualquer fala, inclusive desconhecida. A implementação de legendas é compartilhada com [Origins](https://github.com/Engrenagens-do-Passado/batman-ao). Ao alterá-la, valide os dois jogos e os dois canais.

## Trabalho compartilhado

- Peça feedback antes de mudanças de arquitetura. Priorize acessibilidade e conforto visual. Valide o jogo somente no Linux com Proton em cópia isolada, sem alterar a instalação da Steam.
- Regenere os dados a partir dos arquivos locais. Extraia legendas em C# e preserve incertezas. Não invente textos ou falantes. Mantenha assets, binários, bancos, deltas, relatórios e capturas fora do Git.
- Registre decisões, testes, falhas e próximo passo na documentação do mod e no Graphiti. Atualize estas instruções quando uma orientação durável mudar. Indique revisão e ambiente, separe evidência estática de teste real e confirme a indexação. Se o serviço estiver indisponível, deixe a pendência explícita.
- Preserve as edições dos demais agentes. Ao integrar, atualize a referência do submódulo e o registro do HelenHook após publicar o commit do mod.
