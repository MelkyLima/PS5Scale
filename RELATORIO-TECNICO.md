# PS5Scale — Relatório técnico preliminar

Data da consulta: 2 de dezembro de 2026.

## Resultado

O componente com aderência direta ao MVP é o motor neural do MihawkGen. Sua interface recebe dois quadros de cor e gera um quadro intermediário. O repositório traz um aplicativo de demonstração para Vulkan e testes no PC, o que permite avaliar a interpolação com quadros fornecidos pelo próprio aplicativo antes de qualquer avaliação em console.

O LPZ v1.2.1 confirma a viabilidade de 30 → 60 no GTA VI dentro da configuração documentada pelo autor. A integração pública é específica desse jogo e inclui mudanças de resolução interna, efeitos e apresentação. A documentação não demonstra que os mesmos resultados sejam possíveis com a resolução interna original, com vetores do jogo desabilitados em todos os módulos, ou em Horizon Zero Dawn Remastered.

## Evidências dos projetos

| Projeto | Evidência pública | Consequência para o MVP |
| --- | --- | --- |
| LPZ Framegen | Tag v1.2.1, commit `a02cf70830a608b9c57a7ecc739afd230668523b`. GPL-3.0-or-later. Base PS5, firmware de desenvolvimento 13.60 e GTA VI PPSA38500 01.002.001 testado pelo autor. 01.002.002 aparece como relato de terceiros. | Confirma a configuração de referência. A compatibilidade depende também da revisão do jogo. |
| PS5_MihawkGen | Motor em `framegen/`, demonstração em `examples/framegenlab/`, shaders compute e pesos da rede. GPL-3.0-or-later para o motor, MIT para as ferramentas e a infraestrutura indicada na licença, com avisos próprios de terceiros. | Avaliar o motor neural com dois quadros finais em Vulkan. Fixar uma revisão antes de importar código. |
| ps5-mvfg | GPL-3.0-or-later. A documentação descreve um driver Vulkan derivado de Mesa/RADV, LLVM, SDK de payload e integração voltada ao PS5 Pro. | Referência de dependências gráficas. A documentação não estabelece compatibilidade com o PS5 convencional. |
| lsfg-vk | O repositório do GitHub passou a apontar para o site do projeto e seu arquivo histórico. | Qualquer reaproveitamento exige identificar a revisão e examinar a licença e os avisos dessa revisão. |
| GnmScale Game Profiles | O README descreve configurações por jogo para um projeto de PS4. | Referência para organizar perfis. Licença e revisão dos arquivos de perfil pendentes de verificação. |

## Integração gráfica e estabilidade

- O LPZ documenta MihawkGen integrado, seleção manual, menu no jogo e no navegador, e logs. A opção Lossless usa um pacote gerado localmente a partir da DLL do usuário. O README atribui a compilação dos shaders ao opengnm-psbc, usado em WebAssembly via Emscripten, e a execução de Python no navegador ao Pyodide. O pacote é vinculado à versão do builder.
- A documentação do LPZ distingue buffers de apresentação, recursos da GPU e lógica de Guard que pode usar dados próprios do GTA VI. Isso impede presumir que os presets do LPZ já implementem o caminho estrito de dois quadros finais. A resolução de saída em 1080p e a escala de resolução interna do jogo devem ser tratadas como variáveis distintas.
- Os autores relatam cintilação com certas configurações, falhas na abertura do jogo com escala maior em uma versão anterior, perda de cadência em transições e um relato de congelamento ao fechar GTA VI em HDR no firmware 13.60. Esses sintomas públicos não constituem diagnóstico de Kernel Panic.
- Em um aplicativo próprio, o teste inicial deve usar SDR, 1920 × 1080, entrada de 30 FPS e um quadro intermediário por par consecutivo. Registrar tempos de GPU, cadência, descartes e falhas de inicialização. Verificar HUD, legendas, cortes de câmera, acionamento manual e encerramento durante carga. Em falha do interpolador, apresentar os quadros de origem.
- Manter Title ID e versão como metadados explícitos dos clipes no protótipo. Usar gravações dos dois jogos na mesma cadeia de processamento permite comparar a qualidade de interpolação sem confundi-la com compatibilidade de execução no console.
- Se houver redistribuição de componentes reutilizados, inventariar revisão, origem, licença e cabeçalhos por componente. A DLL proprietária e o pacote derivado ficam fora da distribuição do protótipo.

## Estado da verificação

A consulta comparou documentação primária, release, commit e licença acessíveis publicamente. Não houve auditoria linha a linha das rotinas do payload, clonagem de todos os projetos, inventário de submódulos, reprodução de compilação, inspeção de ELF ou testes em console. Compatibilidade com Horizon, desempenho a 1080p e estabilidade permanecem sem validação. O repositório local estava sem commits. Este relatório é a primeira entrega e não inclui implementação.

## Fontes

- [LPZ Framegen v1.2.1](https://github.com/Lilpez/LPZ-Framegen/releases/tag/v1.2.1)
- [Commit da release](https://github.com/Lilpez/LPZ-Framegen/commit/a02cf70830a608b9c57a7ecc739afd230668523b)
- [LPZ Framegen — README](https://github.com/Lilpez/LPZ-Framegen)
- [MihawkGen — README](https://github.com/mihawk-99/PS5_MihawkGen)
- [MihawkGen — licença](https://github.com/mihawk-99/PS5_MihawkGen/blob/main/LICENSE.md)
- [PS5-MVFG — dependências e compilação](https://github.com/Swordpdf/ps5-mvfg/blob/main/BUILD.md)
- [LSFG-VK — repositório e mudança de hospedagem](https://github.com/PancakeTAS/lsfg-vk)
- [GNMScale — perfis](https://github.com/FrankBarretta/GnmScale-Game-Profiles/blob/main/README.md)

## Inspeção do gerador gráfico na tag v1.2.1

O arquivo `source/lsfg/mklsfg.py` (blob `661373732c7c189dc8e3843ad1ac9b0c0365ee67`) fixa as dimensões de tela em 3840 × 2160. Nesse gerador, selecionar MihawkGen ativa Guard, e Guard ativa o caminho híbrido associado aos vetores do jogo. Essa é uma dependência observada na preparação dos passes. O uso efetivo de cada passe em execução ainda precisa ser verificado. A saída em 1080p da TV, por si só, não valida buffers internos de 1920 × 1080.

A consulta foi feita diretamente à tag pelo GitHub. A clonagem local falhou na resolução do domínio. A compilação original permanece pendente.

[Fonte inspecionada](https://github.com/Lilpez/LPZ-Framegen/blob/v1.2.1/source/lsfg/mklsfg.py#L13-L24)

### Separação entre o núcleo neural e o Guard

Nas linhas 251–276, o gerador importa os pesos e os passes do núcleo MihawkGen e substitui a sequência Lossless. Nas linhas 277–300, o caminho híbrido acrescenta passes que usam recursos do jogo para calcular máscaras e corrigir o quadro interpolado. Esse trecho fixa a grade em 2304 × 1296 e usa máscaras de 288 × 162 blocos. Assim, há duas dimensões a revisar para 1080p: as superfícies de apresentação e a grade dos efeitos específicos do GTA VI. A inspeção identifica a sequência construída pelo script. A execução no hardware continua sem verificação.

[Fonte, linhas 251–300](https://github.com/Lilpez/LPZ-Framegen/blob/v1.2.1/source/lsfg/mklsfg.py#L251-L300)

### Restrição confirmada no núcleo MihawkGen

O gerador da tag v1.2.1 usa superfícies de 3840 × 2160 e área de trabalho neural de 512 × 288. A redução inicial é executada sobre os dois quadros de cor. O shader de redução fornecido espera quatro amostras por eixo e o gerador verifica esse valor explicitamente. Reavaliando a expressão das linhas 88–89 com a mesma área de trabalho, 3840 × 2160 produz (4, 4) e 1920 × 1080 produz (2, 2). Assim, trocar apenas as dimensões faz a geração parar nessa verificação, caso alcance o trecho. Desabilitar a verificação mascararia a divergência com o shader pré-compilado.

O script lê os pesos de network.fgw e, para cada kernel, lê binário, cache RADV e desmontagem correspondentes. A verificação da fórmula foi feita no PC, sem executar os shaders. A versão original em 4K continua sendo a referência para o estudo de reprodutibilidade. A saída física de vídeo em 1080p é uma questão separada.

[Fonte do gerador neural na revisão auditada](https://github.com/Lilpez/LPZ-Framegen/blob/a02cf70830a608b9c57a7ecc739afd230668523b/source/mihawk/mkpipe.py#L88-L91)

### Integridade dos insumos gráficos da tag v1.2.1

A consulta direta à tag confirmou a presença do modelo network.fgw (blob Git 484a0098fc752d45588d8cb44fd095c4b6e65f17) e dos três arquivos do shader down: binário, cache e desmontagem. Uma leitura independente do modelo conferiu a assinatura 0x31574746, quatro blocos e vinte camadas. O cálculo dos tamanhos por camada terminou no último dos 1.757.240 bytes. O resultado valida a estrutura do modelo distribuído, sem avaliar a qualidade visual ou a execução na GPU.

A inspeção dos passes confirmou que o núcleo estima o movimento a partir das duas imagens de cor. O passe final usa o fluxo e a máscara calculados pela própria rede. Isso atende ao requisito de dispensar vetores fornecidos pelo jogo. A etapa Guard acrescentada pelo LPZ tem dependências distintas.

No PATH do PowerShell foram encontrados Git, Python e o inicializador WSL. Clang, LLD, CMake e Make não foram encontrados nesse PATH. A presença do inicializador WSL não comprova uma distribuição configurada. A reprodução integral do ELF e os testes de console continuam pendentes.

[Modelo e arquivos gráficos na revisão auditada](https://github.com/Lilpez/LPZ-Framegen/tree/a02cf70830a608b9c57a7ecc739afd230668523b/source/mihawk)

### Viabilidade do FrameGen Lab no PC

O modo model do laboratório oficial usa uma cena própria, executa 300 quadros e avalia o PSNR do método neural. Os limiares definidos pelo autor são 38 dB de PSNR e 8 dB de ganho sobre a mistura simples. Esses valores são critérios do script. Não houve medição local de PSNR.

O script de referência compila para Linux com Clang, CMake, Ninja e libc++ 18.1.8. Antes da configuração, verifica a existência dos assets preparados para o título. O laboratório não recebe diretamente um vídeo de GTA VI ou Horizon nesse modo.

No Windows, nvidia-smi identificou uma GeForce GTX 1650, driver 462.30. A consulta ao carregador Vulkan retornou sucesso e versão 1.3.301. Essa chamada não testa os recursos do dispositivo. Sem acesso a uma distribuição Linux com as ferramentas e os assets, o laboratório oficial não foi compilado nesta sessão.

[Script do teste](https://github.com/mihawk-99/PS5_MihawkGen/blob/main/tools/lab.sh) · [Ambiente de referência](https://github.com/mihawk-99/PS5_MihawkGen/blob/main/ps5/tools/host-reference.sh)

## Passo 1 — identificação do ELF de referência

Artefato inspecionado diretamente na árvore da tag v1.2.1: install/payload/lpz_framegen.elf. Tamanho de 4.883.280 bytes, blob Git 85f4ec889c006eeea90fffb8ca1eae7c2b51c370 e SHA-256 308be348f53bd73c462a4dcc2ad6401b601600c2c88959846b0da15d153dc611.

A leitura estática confirmou assinatura ELF, classe 64 bits, little-endian, arquitetura x86-64 e tipo ET_DYN. A tabela contém quatro cabeçalhos de programa, três deles PT_LOAD. Os intervalos de arquivo descritos pelos quatro cabeçalhos cabem no tamanho observado. O hash identifica o binário versionado e permite comparar uma compilação independente. Faltam essa compilação e a comparação com seu resultado para demonstrar reprodutibilidade.

[Binário na revisão auditada](https://github.com/Lilpez/LPZ-Framegen/blob/a02cf70830a608b9c57a7ecc739afd230668523b/install/payload/lpz_framegen.elf)

### Verificação do ZIP local

O arquivo LPZ-Framegen-main.zip contém 289 entradas e passou na verificação CRC de todas elas. O comentário do ZIP identifica a revisão ef09d90dc226bfc15deec620b6d0c94c71201076 da main. O ELF incluído tem SHA-256 43165f44a87a338b3bfa91a0f3d3d291d92a2094372091a9e890f76b0eaab985, diferente da referência v1.2.1 registrada acima.

Os identificadores Git de sete arquivos locais coincidem com os da v1.2.1: mklsfg.py, binds.py, mkpipe.py, network.fgw, down.cache, down.bin e down.txt. As conclusões da auditoria desses arquivos aplicam-se à cópia local. A comparação do ELF original deve continuar vinculada à tag.

### Reprodução local dos recursos do MihawkGen

Executado o gerador original do ZIP da main em dois diretórios temporários independentes, sem copiar os arquivos de saída. Ambas as execuções em Python terminaram com sucesso: 20 kernels, 56 passes e os mesmos hashes nas duas execuções.

| Saída | Bytes gerados | SHA-256 gerado | Comparação com o ZIP |
| --- | ---: | --- | --- |
| weights.bin | 1.756.928 | 1e114ab35b9f29c24aba118594056ba958afc73c3058ac5ff1ee2d6c0490b597 | Idêntico |
| pipe.h | 97.132 | 96f1b7ebdf32729e89f65bf66609a542cca6b3a2d04ae1d1c2eaf5ff382c9c23 | Divergente. O ZIP contém 84.917 bytes. |

A diferença no cabeçalho persiste ao desconsiderar comentários e espaços. A contagem de kernels e passes coincide. O teste não determina equivalência funcional nem compila o ELF. O verificador retorna 1 quando encontra divergência.

Para repetir no Windows: `python verificar_mihawk.py LPZ-Framegen-main.zip`.
