# PS5Scale

O PS5Scale é um projeto de código aberto em fase de pesquisa para levar geração de quadros 2× a múltiplos jogos nativos do PS5 convencional. A ideia é receber dois quadros finais consecutivos de um jogo a 30 FPS, gerar uma imagem intermediária e apresentar a sequência a 60 Hz. A simulação do jogo continua a 30 FPS.

**Estado atual — auditoria parcial.** A versão de referência é o LPZ Framegen v1.2.1. Já identificamos o núcleo de interpolação, examinamos dependências gráficas e registramos o hash do ELF original. A reprodução da compilação, o primeiro ELF do PS5Scale e os testes no console estão pendentes. [Relatório técnico](RELATORIO-TECNICO.md)

## Como deve funcionar

O objetivo é distribuir um único payload ELF. Ao reconhecer o Title ID e a versão do jogo, ele verificará a compatibilidade antes de oferecer a ativação manual. O motor de interpolação será compartilhado. Perfis por jogo poderão registrar diferenças de captura, formato dos buffers ou apresentação quando os testes demonstrarem essa necessidade.

| Motor planejado | Origem dos recursos | Papel no MVP |
| --- | --- | --- |
| MihawkGen | Shaders e modelo do projeto de Mihawk | Motor padrão. Estima o movimento a partir de dois quadros de cor. |
| Lossless Scaling | Cópia de Lossless.dll adquirida pelo usuário | Motor opcional. A referência é o conversor do LPZ, que processa a DLL localmente e produz lossless.pack. A DLL e o pacote derivado ficam com o usuário. |

A principal questão em aberto é se GTA VI e Horizon podem compartilhar a mesma forma de obter os quadros, aguardar a GPU e apresentar a imagem intermediária. O pacote Lossless fornece os shaders de interpolação. A integração com os buffers e a cadência de cada jogo precisa de validação própria.

## Escopo da primeira versão

- **Ambiente inicial:** PS5 convencional, firmware 13.60, saída a 60 Hz. GTA VI será o jogo de referência e Horizon Zero Dawn Remastered será o segundo caso de validação.
- **Imagem:** geração 2× a partir dos quadros finais, em SDR. A preferência é 1080p, condicionada à compatibilidade dos shaders. No LPZ auditado, o gerador usa superfícies de 3840 × 2160 e o shader de redução pressupõe quatro amostras por eixo. Alterar apenas as dimensões para 1080p falha na verificação do gerador.
- **Controle e diagnóstico:** ativação e desativação manuais, identificação de título e versão, logs de compatibilidade, inicialização e encerramento. A estabilidade do console e a redução do risco de kernel panic orientam os testes incrementais.
- **Fora do MVP:** vetores de movimento e profundidade fornecidos pelo jogo, upscaling, HDR, geração 3× ou 4×, patches de sombras, neblina ou resolução interna e alterações específicas nos motores dos jogos. PS5 Pro e jogos de PS4 também ficam fora da primeira versão.

## Etapas de validação

| Etapa | Critério para avançar | Situação |
| --- | --- | --- |
| 1. Auditar as referências | Registrar revisões, dependências, licenças, componentes reutilizáveis e limitações por jogo. | Em andamento |
| 2. Reproduzir o LPZ original | Compilar a revisão de referência sem alterações funcionais, validar o ELF e compará-lo com o binário publicado. | ELF publicado inspecionado. Compilação pendente. |
| 3. Diagnosticar no console | Reconhecer título e versão, registrar o resultado e encerrar com a renderização original. | Planejada após a reprodução da base |
| 4. Validar a geração 2× | Verificar sincronização, cadência, ativação manual e estabilidade em GTA VI. Repetir em Horizon para identificar o que pode ser compartilhado. | Planejada |

## Inspirações, referências e créditos

| Projeto | Contribuição para a ideia |
| --- | --- |
| [LPZ Framegen v1.2.1 — Lilpez](https://github.com/Lilpez/LPZ-Framegen/releases/tag/v1.2.1) | Principal referência de implementação para GTA VI no PS5 convencional. Reúne MihawkGen, importador Lossless, menu e apresentação dos quadros. |
| [PS5_MihawkGen — Mihawk](https://github.com/mihawk-99/PS5_MihawkGen) | Origem do motor neural e do FrameGen Lab, usado pelo autor para comparar imagens interpoladas com quadros conhecidos. |
| [PS5-MVFG — Swordpdf](https://github.com/Swordpdf/ps5-mvfg) | Referência complementar de apresentação, sincronização e integração gráfica no PS5 Pro. |
| [Lossless Scaling — THS](https://store.steampowered.com/app/993090/Lossless_Scaling/) | Inspiração para aplicar geração de quadros a diferentes jogos. Produto proprietário adquirido separadamente. |
| [LSFG-VK — PancakeTAS](https://github.com/PancakeTAS/lsfg-vk) | Referência de integração do Lossless Scaling com Vulkan. O repositório indica a hospedagem atual do projeto. |
| [GNMScale Game Profiles — FrankBarretta](https://github.com/FrankBarretta/GnmScale-Game-Profiles) | Inspiração no ecossistema GNMScale do PS4 para organizar configurações por jogo. |

A proposta é reaproveitar componentes existentes com registro de autoria, revisão, licença e avisos de terceiros. LPZ declara GPL-3.0-or-later. MihawkGen também adota GPL-3.0-or-later para o motor e identifica componentes sob MIT e outras licenças nos respectivos arquivos. A licença do código próprio do PS5Scale ainda está por definir. [Licença do LPZ](https://github.com/Lilpez/LPZ-Framegen/blob/v1.2.1/LICENSE) · [Licença do MihawkGen](https://github.com/mihawk-99/PS5_MihawkGen/blob/main/LICENSE.md)
