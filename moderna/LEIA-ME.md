# Interface moderna para a LG 43LH5700 virtual

- `lg43`: TV original, referência, sem nenhuma alteração. `lg43-moderna`: clone com a camada `moderna` por cima.
- `../interface.sh original|moderna` tira ou põe a camada no clone. `../testar.sh` compila e reinicia o clone.
- O programa da LG (`RELEASE`) continua sendo o dono de tudo; `src/casa.c` entra nele em memória (ld.so.preload), só se o
  código for o do firmware 05.00.06 (confere instruções antes). Nenhum arquivo do firmware é alterado.

O que a camada faz: desenha a HOME; põe Português no lugar do coreano em Ajustes > Idioma; corrige "çõ"/"çã", que a TV lia
como coreano; troca cores (`corNossa`, `semRosa`) e letras (`fontes.py`) dos menus; deixa o navegador da LG para quando for
preciso (`extra/usr/share/moderna/svclist.rc` + `navegador()`).

Ajustes (`src/ajustes.h`): a barra de categorias, as 7 listas, a ajuda e a lista do modo de imagem são desenhadas por nós, com
os dados da LG. Nos submenus a LG desenha o conteúdo e nós trocamos painel, título, foco, cores e chaves. Avisos, PIN e janelas
pequenas viram cartões escuros na TV toda, não só nos Ajustes. Antes de pintar uma lista é preciso chamar a rotina da categoria
(`pular`), que atualiza os valores. Telas cheias (Conexão de Rede,
Programação Automática, Gerenciador de Canais): reconhecidas pelo tratador da janela (`telaCheia`); a LG continua mandando no
conteúdo e nas teclas, e nós trocamos fundo, cartões, rodapé, letras, foco e ícones (`fundoCheio`, `textoCheio`). Nas telas de
rede os fundos escuros da LG viram claros e os ícones claros escurecem (`clarear`, `escurecer`); em "Conectando" só a animação é
refeita a cada quadro. Conferidas com cabo virtual: conectando, conectada, lista, tipo de conexão, IP/DNS, estado e falha. Nunca
vistas: lista de Wi-Fi com redes, senha e WPS (a TV virtual não tem placa Wi-Fi).
Do mesmo jeito: Guia, Programador, Entradas, Screen Share, Acordos de Usuário, Aviso Legal e "sem sinal". A Lista de Canais (`LISTA`) ocupa só a metade
direita. Seguem com o desenho da LG: a parte de dentro de Minhas Mídias (sem pendrive só aparece um aviso, e o emulador não avisa
a TV quando um é plugado, então nunca foi vista) e a faixa de "Organizar", que depende do desenho dela para mover e apagar.
Saudação e clima (`src/clima.h`): Open-Meteo por HTTP, 30 s depois de a TV ter internet e a cada 30 min. A hora do serviço também
corrige o relógio da tela inicial quando o fuso da TV está errado; sem internet, aparecem só a data e a hora da TV.
Arquivos da LG: `da-lg.sh` gera as fontes misturadas e as três listas a partir da TV virtual original; não vão para o repositório.
LG Content Store (`src/web.h` + `extra/.../loja.css`): é uma página da LG na internet; o estilo entra só nos endereços dela, e o
texto em português que falta no servidor americano vem do arquivo oficial brasileiro no mesmo servidor. Se a LG mudar a página,
o estilo pode falhar; a loja continua funcionando.
Brasil (`paises.xml`, `apps-us.xml`, `mapaPaises`): o modelo americano não tinha o Brasil em País de Serviços LG e caía em
"Outras", por isso a Netflix sumia. O padrão de sinal da TV não muda. Trocar o país faz a LG pedir os termos de novo.
Processos ao ligar (01/01/2027, mesma condição): original 26 processos e 139 MB; moderna 22 e 105 MB (soma do PSS). Saíram o
navegador (agora sob demanda) e o `crashmgr` (relatórios de falha), desligado no `svclist.rc`. Ficaram por terem função:
`dmr2` e `dialserver` (celular -> TV), `tts` (voz), `mediaframework` (mídia), `upctrl` (usado pelo appctrl).
Internet na TV modificada: `./internet.sh liga` ou `desliga` (cai quando a TV reinicia). `liga lg` usa os
servidores reais da LG para aplicativos, termos e loja (`rede/lg_real.py`); firmware, anúncios, ACR e coleta seguem bloqueados.
Testado em 01/01/2027: YouTube instala, abre e navega, mas o vídeo não toca porque o emulador não tem os chips de vídeo da TV.
Os aplicativos instalados somem quando a TV virtual reinicia. Netflix (versão de 2018 da loja) instala com o país Brasil, mas cai ao abrir: pede o driver gráfico (EGL) da TV, que o emulador não tem. A queda prendia a TV inteira; agora o aplicativo que cai grava o relatório e sai (`sairDeVez` em `casa.c`). Se um aplicativo pedir para verificar a rede, abra "Estado da rede" uma vez. `rede/beanjar-slirp` é o
`beanjar/host/helpers/network/slirp.c` compilado (GPL); o Beanjar instalado não traz esse programa.
Para medir o tempo de desenho: `touch /tmp/moderna.medir` dentro da TV virtual.

Limites: endereços fixos desta versão; os menus têm a estrutura da LG; `extra/**/LG_Display*.ttf` mistura letras Inter (OFL)
com a fonte da LG e por isso não deve ser distribuído. Nunca testado na TV física.
