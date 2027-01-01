# TV velha, cara nova

Peguei uma TV LG antiga (43LH5700, com o sistema SimpleSmart, sem webOS) e refiz a interface dela: tela inicial, ajustes,
canais, rede, avisos e até a loja de aplicativos, em português e mais leve.

![Tela inicial nova, com saudação e clima](telas/moderna-clima.png)

> **Roda numa TV virtual, não na TV da sala.** O sistema original da LG é executado num emulador e a interface nova entra por
> cima dele. Não existe instalação na TV física e isto nunca foi testado em uma.

## O que mudou

- **Tela inicial:** entradas, mídia, guia e aplicativos numa tela só, com saudação, hora certa e clima de Cabo Frio.
- **Ajustes e telas cheias:** imagem, som, rede, busca de canais, lista e gerenciador de canais, guia, termos e avisos.
- **Português:** entrou no menu de idiomas, que só tinha inglês, espanhol, francês e coreano.
- **Brasil:** o modelo é americano e não conhecia o país. Agora a loja abre em português e a Netflix aparece na lista.
- **Mais leve ao ligar:** de 26 para 22 processos e de 139 para 105 MB somados por eles. A memória total em uso não caiu.

![Antes, a barra inclinada da LG; depois, a tela nova](telas/comparacao-original-moderna.png)

<details><summary>Mais telas</summary>

![Ajustes](telas/moderna-ajustes.png)
![Lista de canais](telas/moderna-canais.png)
![Rede, busca e gerenciador de canais, antes e depois](telas/comparacao-telas-cheias.png)
![Loja, termos, guia e avisos](telas/moderna-completa.png)
</details>

## Não é um desenho por cima

O programa da LG continua mandando em tudo: canais, ajustes, aplicativos, teclas. Uma biblioteca em C entra nele na memória,
troca as rotinas de desenho e usa os dados reais que ele já tem. Nenhum arquivo do firmware é alterado. Se a versão não for a
05.00.06, ela percebe e não faz nada. Os detalhes estão em [moderna/LEIA-ME.md](moderna/LEIA-ME.md).

## Instalar na TV virtual

Precisa de Linux x86-64, Docker, git, uma placa de vídeo com `/dev/dri/renderD128`, uns 10 GB livres e o firmware **05.00.06**
da 43LH5700 (arquivo `.epk`), que você baixa no site da LG. Ele não está aqui porque é da LG.

```bash
./instalar.sh caminho/do/firmware.epk
```

No fim aparece um endereço com `token`: abra no navegador e use as duas TVs, a `lg43` (original) e a `lg43-moderna`.

A TV começa em inglês. Na `lg43-moderna`, abra a engrenagem da tela inicial e:

1. General > Language: escolha Português.
2. Geral > Local > País de Serviços LG: escolha Brasil.
3. Ligue a internet com o primeiro comando abaixo. A loja pede para você ler e aceitar os termos da LG.

| Para | Comando |
|---|---|
| Ligar a internet da TV (servidores reais da LG) | `./internet.sh liga lg` |
| Voltar à interface da LG | `./interface.sh original` |
| Pôr a nova de volta | `./interface.sh moderna` |
| Compilar e testar uma mudança | `./testar.sh` |
| Abrir o laboratório depois de reiniciar o PC (ligue as TVs na página) | `./iniciar-laboratorio.sh` |

Outra cidade no clima: troque nome, latitude, longitude e fuso no começo de [moderna/src/clima.h](moderna/src/clima.h).

## Limites

- O YouTube instala e navega, mas o vídeo não toca: o emulador não tem o chip de vídeo da TV.
- A Netflix instala e cai ao abrir: pede o driver gráfico da TV, que o emulador também não tem.
- Aplicativos instalados somem quando a TV virtual reinicia.
- Continuam com o desenho da LG: a parte de dentro de Minhas Mídias, que não abre no emulador, e a faixa de organizar aplicativos.

## Créditos

- [Free My TV](https://github.com/simbasjungles/free-my-tv) (MIT): a inspiração do visual, os ícones e os logotipos.
- [Beanjar](https://github.com/webosbrew/beanjar) (GPL-2.0): o emulador que roda o sistema da LG. É baixado na instalação.
- [Open-Meteo](https://open-meteo.com) (CC BY 4.0): os dados do clima.
- [Inter](https://rsms.me/inter/) (OFL) e Material Symbols (Apache 2.0): letras e ícones.

O código daqui é [MIT](LICENSE), menos a pasta `rede/`, que usa partes do Beanjar e segue a GPL-2.0-or-later. Projeto pessoal,
sem ligação com a LG. LG, Netflix, YouTube e Prime Video são marcas dos seus donos.
