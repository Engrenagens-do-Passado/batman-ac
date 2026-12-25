# Batman Arkham City GOTY · Acessibilidade

Mod experimental para PC. Use a sua cópia do jogo e mantenha bancos de legendas, texturas, capturas, pacotes e binários fora do Git. Os testes de campanha foram feitos no Linux com Proton. A cobertura é parcial.

## Preparação

Este projeto ocupa `games/HelenBatmanCity` no HelenHook. Para obter os projetos nas versões compatíveis, clone o HelenHook com `git clone --recurse-submodules`. Em um clone existente, use `git submodule update --init --recursive`. O alvo Win32 depende dos adaptadores de Asylum, City e Origins. Knight usa um auxiliar x64 e Direct3D 11.

Gere os bancos localmente com o importador C# em `tools/HelenCaptions` do HelenHook. Os caminhos dos exemplos são ilustrativos. Execute os comandos a partir da raiz do HelenHook e use uma pasta isolada para os testes. Não copie arquivos para a pasta da Steam.

## Arkham City GOTY · legendas no Proton

## Campanha experimental

O pacote batman-city-subtitles funciona com a build Steam 3718300, Direct3D 9, HUD em inglês e legendas do jogo ativadas. Use uma cópia isolada, com Liberation Sans disponível no Proton. O perfil single_player exige o mod e o idioma do HUD. O idioma de saída do painel é independente.

O HelenHook prepara o desenho na entrada do executável, antes de o jogo criar a tela. No primeiro DirectInput8Create do City, ele verifica as instruções das duas chamadas de legenda e conecta o catálogo de 14.779 eventos. Adiar o desenho até esse momento perde a criação do dispositivo. Antecipar a ligação das falas falha na verificação. Compile o par de DLLs junto, em uma pasta de saída limpa, com a CLI já compilada e o banco local do HelenCaptions disponível.

~~~powershell
Set-Location C:\dev\helenhook
msbuild HelenProxyDInput8\HelenProxyDInput8.vcxproj /p:Platform=Win32 /p:Configuration=Release /p:HelenStartupScripts=true /p:HelenLiveScripts=true /p:HelenProtonWorker=true /p:HelenCityDirectInput=true
$exe = 'E:\steam\steamapps\common\Batman Arkham City GOTY\Binaries\Win32\BatmanAC.exe'
$db = 'C:\dev\helenhook\tools\HelenCaptions\output\city-accessible.db'
python -B games\HelenBatmanCity\stage_live.py $exe $db tools\GameAccessibility\examples\profiles\legendas.json output\city-3718300\live-pt
~~~

Coloque helengamehook, dinput8.dll e HelenGameHook.dll ao lado do executável da cópia. Mantenha plan.json fora dela. No Proton use WINEDLLOVERRIDES='dinput8=n,b' e os argumentos -d3d9 -language=INT. A instalação da Steam fica intacta. A cópia ainda pode compartilhar os saves da Steam. Use um slot vazio para testar.

Na abertura da campanha, o canal 2 exibiu o nome Mulher-Gato em rosa e a tradução de dialogue:CW_C1_Anim.upk#669 com fundo escuro. A chamada vazia do jogo removeu a legenda cerca de 2,25 s depois. O painel cobriu parte do indicador de salvamento. O canal 1 só foi verificado no teste isolado. A cobertura do restante da campanha, interrupções, rádio e pausa ainda precisa de verificação.

As falas anteriores no vídeo continuaram em inglês. O catálogo usado no teste inclui apenas os filmes de Movies. O comando de importação C# com --accessible --stereo cria um catálogo separado com 20 vídeos extras, entre eles MoviesStereo/0_CW_Intro.usm, com nove intervalos em inglês e PT-BR sem nomes. Consulte C:\dev\helenhook\tools\HelenCaptions\importers\Arkham\README.md para reproduzir a comparação. Ligar o relógio do vídeo ao painel continua pendente.

## Helen's Remaster no City

A versão para Proton usa o HelenHook da cópia isolada em modo janela. Clique em **Helen's Remaster** na faixa do título. A entrada acompanha a janela durante o menu e a pausa. O botão pertence à DLL e não requer gerenciador, atalho ou cliente Python durante o jogo. Pelo teclado, abra com **F10**, navegue com as setas, confirme com **Enter** e volte com **Esc**. Ainda faltam navegação completa por controle, tela cheia e assistentes de jogo.

- **Legendas e acessibilidade** permite mostrar o nome, usar cores por falante e ajustar seis tamanhos de letra e cinco opacidades. Os tamanhos são relativos a 720p. Ocultar os nomes desativa as cores e preserva a escolha anterior. O HelenHook guarda essas quatro preferências na configuração da cópia isolada e as recupera na próxima execução.
- **Ver exemplo de legenda** mostra por seis segundos uma fala identificada como prévia, extraída do catálogo local no idioma de exibição. Mudar um ajuste também mostra o exemplo quando há silêncio. Uma fala do jogo tem prioridade, mesmo se o mod não conseguir identificá-la. Durante uma fala reconhecida, os ajustes atualizam a legenda atual.
- **Desempenho** vale para a sessão atual e alterna entre o processamento original e a divisão do trabalho da CPU entre núcleos. A opção Paralelo usa o modo Exact do [UnhobbleX 0.0.2](https://github.com/villevu/UnhobbleX/releases/tag/v0.0.2). O mod não ativa os efeitos PhysX do jogo por conta própria. Selecione Normal ou Alto no perfil de teste antes de jogar. O menu exibe a confirmação da interface pública [Live v1](https://github.com/villevu/UnhobbleX/blob/v0.0.2/loader/par_live.h) do processo local. Uma ligação ausente, parada ou bloqueada deixa os modos indisponíveis. A versão atual não oferece os modos experimentais.

### Preparar a cópia local

Use o mesmo comando de preparação da campanha acima, com um novo diretório de destino. Acrescente `--remaster` para solicitar o menu de legendas. Para incluir PhysX, use `--unhobblex` com o caminho local do ZIP oficial para Windows e `--physx exact` ou `--physx off`. Isso também ativa o menu. A inicialização em Exact foi testada com 12 threads num processador de 16 threads lógicas.

~~~powershell
$zip = 'C:\Users\Helena\Downloads\UnhobbleX-0.0.2-windows.zip'
python -B games\HelenBatmanCity\stage_live.py $exe $db $prof $dest --unhobblex $zip --physx exact
~~~

Defina `$prof` com o perfil de legendas e `$dest` com um destino inexistente antes da execução. O preparador lê o executável, o núcleo de física e o carregador original da mesma instalação. Confere o SHA-256 e extrai somente membros conhecidos. Guarde os avisos de licença do pacote junto da cópia. Não redistribua o diretório gerado.

Use um prefixo Proton isolado e uma cópia recém-criada, com arquivos independentes em Binaries/Win32. Não substitua arquivos da Steam, nem escreva sobre links físicos ou simbólicos da instalação. Somente na cópia, coloque o conteúdo gerado ao lado do executável, exceto o plano. Inclua o par de DLLs Win32 compilado da mesma revisão do HelenHook. O carregador original verificado fica preservado com a extensão adicional .orig. A integração usa o carregador oficial e desativa as teclas padrão dele. Mantenha o banco e os avisos de licença locais.

No lançamento do jogo com PhysX no Linux, use as variáveis abaixo e os argumentos `-windowed -d3d9 -language=INT`. O diretório de execução precisa pertencer ao usuário. A DLL lê o estado do próprio jogo dentro do ambiente do Proton.

~~~sh
export PXPAR_LIVE_DIR="/run/user/$(id -u)"
export WINEDLLOVERRIDES='dinput8=n,b;physxloader=n,b'
~~~

### Conferência

Rode `python -B -m unittest discover -s games/HelenBatmanCity` na raiz do HelenHook. No jogo, abra Desempenho e alterne Original e Paralelo na abertura e na pausa. Verifique no log dois pares de confirmações de modo 0 e 1 sem relançar o executável. Em Legendas, altere tamanho, fundo e nomes. Confira o desenho de uma fala de campanha e o desaparecimento do painel após a fala. O benchmark interno mede desempenho e não substitui esse teste de diálogo.

## Prévia fixa

A prévia mostra uma fala do catálogo local no painel compartilhado do HelenHook. Ela é fixa e rotulada como PRÉVIA ou PREVIEW, inclusive durante a abertura. Use apenas para testar a apresentação em uma cópia separada. Não habilita, remove ou sincroniza legendas da campanha. Não distribua o banco de diálogos do jogo.

## Reprodução

A build de referência é a Steam 3718300 de 32 bits. O perfil exige Direct3D 9 e Liberation Sans na execução via Proton. O teste usou Proton Experimental, HUD inglês e uma tela virtual de 1280 × 720. O launcher ajustou a área útil da janela. O HelenHook mediu 1235 × 696 na captura em português e 1235 × 695 no teste inglês. A geração do pacote verifica o executável e o banco, lê o perfil pelo resolvedor da CLI e cria uma pasta nova. Os exemplos a seguir partem de um checkout com a CLI compilada e um banco local do HelenCaptions.

```powershell
Set-Location C:\dev\helenhook
$exe = 'E:\steam\steamapps\common\Batman Arkham City GOTY\Binaries\Win32\BatmanAC.exe'
$db = 'C:\dev\helenhook\tools\HelenCaptions\output\city-tv-multilingual.db'
python -B games\HelenBatmanCity\test_audit_city.py
# Comparação opcional, se a importação anterior com as referências cruas estiver disponível
python -B games\HelenBatmanCity\verify_movie_import.py C:\dev\helenhook\tools\HelenCaptions\output\city-multilingual.db $db
python -B games\HelenBatmanCity\audit_city.py $db --hud en --language pt-BR
python -B games\HelenBatmanCity\stage_preview.py $exe $db tools\GameAccessibility\examples\profiles\legendas.json output\city-3718300\preview-pt
python -B games\HelenBatmanCity\stage_preview.py $exe $db tools\GameAccessibility\examples\profiles\preview-en.json output\city-3718300\preview-en
```

Compilar o projeto HelenProxyDInput8 da solução com plataforma Win32, Release, HelenStartupScripts=true, HelenLiveScripts=true e HelenProtonWorker=true. Usar a pasta helengamehook gerada e as duas DLLs de mesma compilação, HelenGameHook.dll e dinput8.dll, junto ao executável da cópia. Manter plan.json fora do jogo. No Proton, ativar dinput8 nativo antes do integrado. Configurações persistidas prevalecem sobre os valores iniciais do pacote. Para comparar perfis, usar pastas novas ou aplicar apenas as chaves conhecidas com o jogo fechado. Não misturar a prévia com um pacote de gameplay. A inicialização não usa scripts do jogo nem worker.

| Perfil | Fala | Nome | Cor | Fundo | Tamanho a 720p |
|---|---|---|---|---|---|
| legendas | PT-BR | Batman | cor do catálogo | 75% | 28 px |
| preview-en | inglês | Batman | branco | 100% | 32 px |

Com o jogo fechado, o adaptador C# city-preview recebe um plano validado e as configurações atuais. A saída JSON preserva as demais chaves. O comando confirm verifica uma releitura do estado, sem alterar arquivos. Os registros em [contexts](../../tools/GameAccessibility/examples/contexts/) retêm somente as cinco chaves do teste. A origem da amostra é o evento dialogue:Church_B1_Ch2.upk#4697. O arquivo de vídeo e o áudio não são modificados.

```powershell
Set-Location C:\dev\helenhook\tools\GameAccessibility
node dist/cli.js verify examples/games/city-preview.json examples/profiles/legendas.json examples/runtime/city-preview.json --context examples/contexts/city-preview.json
dotnet adapters/HelenHook/bin/Release/net10.0/HelenHook.dll city-preview examples/runtime/city-preview.json examples/contexts/city-preview-en-readback.json
node dist/cli.js confirm examples/games/city-preview.json examples/profiles/legendas.json examples/contexts/city-preview-ptbr-readback.json --context examples/contexts/city-preview.json
```

## Cobertura de pares de texto

A prévia e o teste isolado de painel têm escopos diferentes da campanha.

O teste de painel usa dois argumentos, primeiro o banco do Origins e depois o banco do City. A execução no Proton verificou os dois canais com a fala de Church_B1_Ch2.upk#4697, com e sem o nome original, com um nome incorreto e com uma linha vazia. A troca de idioma alterou os pixels e a limpeza removeu o painel. O teste chama o adaptador diretamente e não comprova que os eventos da campanha passaram por ele.

A auditoria calcula possibilidades offline. Parte de 14.779 eventos de diálogo, com 15.316 entradas em inglês e 15.410 em PT-BR. Exclui filmes. Um evento com uma frase em cada idioma pode ser pareado diretamente. Para eventos com mais de uma, a contagem e os tempos de início devem coincidir. Há 14.201 entradas inglesas alinhadas. Outras 799 divergem no tempo e 316 na contagem. Não se infere a identidade de um falante pelo conteúdo da frase.

Após verificar também as repetições, um HUD que entregasse apenas o corpo da fala permitiria 13.388 traduções com nome consensual e 403 sem nome. Em 410 casos as traduções do mesmo texto divergem. Se o HUD entregasse exatamente o nome, dois-pontos e fala, 13.924 das 15.284 entradas com rótulo teriam tradução com nome consensual. Os dois cenários se sobrepõem. Os números não medem a cobertura da campanha.

A tabela de funções do pacote BmGame inclui RDialogueManager.GFXSetSubtitle, GFXClearSubtitle e RGFxMovieFrontMost.SetSubtitles. A captura da campanha comprova apenas o evento observado e sua limpeza.
