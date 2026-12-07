<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset=".github/readme/banner-escuro.png">
  <source media="(prefers-color-scheme: light)" srcset=".github/readme/banner-claro.png">
  <img src=".github/readme/banner-claro.png" alt="Lumshot: captura de tela rápida, leve e bonita" width="820">
</picture>

<p>
  Aperte <kbd>Print</kbd>, selecione, anote e copie. Sem janelas no caminho.
</p>

<p>
  <img src="https://img.shields.io/badge/Windows-10%20%7C%2011-111111?style=flat-square" alt="Windows 10 e 11">
  <img src="https://img.shields.io/badge/Qt-6-111111?style=flat-square" alt="Qt 6">
  <img src="https://img.shields.io/badge/licen%C3%A7a-GPLv3-ffc21a?style=flat-square&labelColor=111111" alt="Licença GPLv3">
</p>

</div>

<p align="center">
  <img src=".github/readme/captura.gif" alt="Selecionando uma área da tela, desenhando uma seta e um retângulo e copiando" width="820">
</p>

## O que ele faz

- **Uma tecla, qualquer monitor.** <kbd>Print</kbd> congela todas as telas e você seleciona onde quiser, inclusive atravessando monitores. <kbd>Ctrl</kbd>+<kbd>A</kbd> pega o monitor inteiro sob o mouse.
- **Barras que acompanham a seleção.** Ações (copiar, salvar, fixar, desfazer) ficam ao lado; ferramentas de desenho, logo abaixo.
- **Ferramentas do dia a dia.** Lápis, linha, seta, retângulo, círculo, marca-texto, texto, contador numerado e pixelar.
- **Cor e opacidade por ferramenta.** A seta pode ser vermelha e o marca-texto amarelo translúcido, sem ficar trocando. As cores recentes ficam à mão.
- **Nome de arquivo do seu jeito.** Modelos prontos, data e hora, número sequencial (`Screenshot_1`, `Screenshot_2`…) e timestamp.
- **Segue o seu Windows.** Ícone, menu da bandeja e configurações no tema claro ou escuro.

## Cores

Cada ferramenta lembra a própria cor. O botão de cor abre as recentes, uma paleta, a opacidade e o seletor completo; o botão direito do mouse abre a roda de cores.

<p align="center">
  <img src=".github/readme/cores.gif" alt="Trocando a cor da seta e do marca-texto pelo botão de cor" width="820">
</p>

## Contador com texto

Clique para marcar um passo: o número aparece com um campo para escrever ao lado. Clique no próximo ponto e o número seguinte já está lá.

<p align="center">
  <img src=".github/readme/contador.gif" alt="Marcando passos numerados com uma descrição ao lado de cada um" width="820">
</p>

## Configuração

Tudo em cinco seções curtas: Captura, Salvar, Sistema, Atalhos e Avançado.

<p align="center">
  <img src=".github/readme/config-salvar.png" alt="Seção Salvar: pasta, formato e modelos de nome de arquivo" width="820">
</p>

Para capturas com atraso ou numa região exata, use o **lançador**, no menu da bandeja.

<p align="center">
  <img src=".github/readme/lancador.png" alt="Lançador: área, monitor, atraso e região exata" width="560">
</p>

## Atalhos

| Na captura | Tecla |
| --- | --- |
| Copiar | <kbd>Ctrl</kbd>+<kbd>C</kbd> |
| Salvar | <kbd>Ctrl</kbd>+<kbd>S</kbd> |
| Fechar | <kbd>Esc</kbd> |
| Desfazer / refazer | <kbd>Ctrl</kbd>+<kbd>Z</kbd> / <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>Z</kbd> |
| Selecionar o monitor inteiro | <kbd>Ctrl</kbd>+<kbd>A</kbd> |
| Lápis, linha, seta | <kbd>P</kbd>, <kbd>D</kbd>, <kbd>A</kbd> |
| Retângulo, círculo | <kbd>S</kbd>, <kbd>C</kbd> |
| Marca-texto, texto, pixelar | <kbd>M</kbd>, <kbd>T</kbd>, <kbd>B</kbd> |

Todos podem ser trocados em **Configuração → Atalhos**, com um clique na linha.

<p align="center">
  <img src=".github/readme/config-atalhos.png" alt="Seção Atalhos: cada ferramenta com sua tecla" width="820">
</p>

## Instalação

Por enquanto o Lumshot é compilado a partir do código, no Windows.

**Requisitos**

- Visual Studio 2022 Build Tools com a carga de trabalho C++
- CMake e Ninja
- Qt 6.9.3 para MSVC 2022 64 bits em `C:\Qt\6.9.3\msvc2022_64`

**Compilar e instalar**

```powershell
.\install.ps1
```

O script compila, instala em `%LOCALAPPDATA%\Programs`, configura para iniciar com o Windows e abre o Lumshot na bandeja. A partir daí, é só apertar <kbd>Print</kbd>.

## Desenvolvimento

| Comando | Para quê |
| --- | --- |
| `.\dev.ps1` | Abre a captura direto da pasta de build |
| `cmake -DLUMSHOT_TESTS=ON …` | Compila os testes (QTest) |
| `.\scripts\readme-preview\preview.ps1` | Mostra este README como no GitHub, claro e escuro |

O código de Linux e macOS herdado continua no projeto, mas hoje só o build do Windows é testado.

## Créditos e licença

**Lumshot é um projeto independente, baseado no [Flameshot](https://github.com/flameshot-org/flameshot)**
(© Alejandro Sirgo Rica e colaboradores do Flameshot). Modificado a partir da versão 15.0.0 em 2026.

Distribuído sob a [GNU General Public License v3.0](LICENSE). Os avisos de copyright originais estão preservados nos arquivos do código.
