# 🏨 Hotel Descanso Garantido

Sistema completo de gestão hoteleira desenvolvido em **C (padrão C99)** como trabalho prático de **Algoritmos e Estruturas de Dados (AEDS)**, com persistência em arquivos binários e interface de terminal interativa com tabelas, fichas formatadas e suporte a UTF-8/cores ANSI.

---

## ✨ Prévia da Interface

```text
  ╔════════════════════════════════════════════════════════════════╗
  ║                  H O T E L    D E S C A N S O                  ║
  ║                       G A R A N T I D O                        ║
  ║           ─────  Sistema de Gestão Hoteleira  ─────            ║
  ╚════════════════════════════════════════════════════════════════╝
   Clientes 3   ·   Funcionários 2   ·   Quartos livres 2/3   ·   Hospedados 1

   CADASTROS                         ESTADIAS
     1  Novo cliente                   4  Check-in (nova estadia)
     2  Novo funcionário               5  Check-out (dar baixa)
     3  Novo quarto

   CONSULTAS                         LISTAGENS
     6  Pesquisar cliente             10  Clientes
     7  Pesquisar funcionário         11  Funcionários
     8  Estadias de um cliente        12  Quartos
     9  Pontos de fidelidade          13  Estadias

     0  Sair
```

---

## 🚀 Funcionalidades

- **Cadastros com validação completa**
  - **Clientes** (`código`, `nome`, `endereço`, `telefone`)
  - **Funcionários** (`código`, `nome`, `telefone`, `cargo`, `salário`)
  - **Quartos** (`número`, `capacidade de hóspedes`, `valor da diária`, `status`)
  - Sugestão automática do próximo código disponível e bloqueio de códigos duplicados.
- **Check-in inteligente (Nova Estadia)**
  - Busca do cliente por código ou por parte do nome.
  - Cálculo exato de diárias entre datas reais no calendário (incluindo virada de mês/ano e anos bissextos).
  - Filtro automático exibindo apenas quartos com **capacidade suficiente** e **livres no período**, já com o valor total estimado.
- **Check-out com Recibo (Baixa de Estadia)**
  - Emissão de recibo detalhado com período, quantidade de diárias e valor total formatado em reais (`R$ 1.234,56`).
  - Liberação automática do quarto e manutenção da estadia no histórico do cliente.
- **Consultas, Relatórios e Fidelidade**
  - Pesquisa de clientes e funcionários por código ou trecho do nome (sem diferenciar maiúsculas/minúsculas).
  - Histórico completo de estadias por cliente com soma de diárias e valor total.
  - **Programa de Fidelidade:** cálculo automático de **10 pontos por diária** acumulada.
  - Listagens gerais em tabelas alinhadas para Clientes, Funcionários, Quartos e Estadias.

---

## 🛠️ Como Executar e Compilar

### Opção 1 — Executar direto no Windows
Dê dois cliques em **`Abrir Hotel.bat`** (ou execute `hotel.exe` no terminal).

### Opção 2 — Compilar via GCC (Windows, Linux ou macOS)
```bash
gcc -O2 -Wall -Wextra -std=c99 main.c -o hotel
```
Depois execute:
```bash
./hotel        # Linux / macOS
hotel.exe      # Windows
```

### Opção 3 — Code::Blocks
Abra o arquivo **`Trabalho de aeds Hotel.cbp`** no Code::Blocks e pressione **F9** (*Build and run*).

---

## 📂 Estrutura do Repositório

| Arquivo | Descrição |
| :--- | :--- |
| `main.c` | Código-fonte completo do sistema em C |
| `Makefile` | Script de compilação para `make` (`gcc`) |
| `Trabalho de aeds Hotel.cbp` | Projeto configurado para a IDE Code::Blocks |
| `Abrir Hotel.bat` / `hotel.exe` | Atalho e executável pré-compilado para Windows (UTF-8) |
| `Planejamento e teste.pdf` | Documentação de planejamento e casos de teste do trabalho |

> **Persistência:** Ao iniciar, o programa cria automaticamente na pasta atual os arquivos binários `clientes.bin`, `funcionarios.bin`, `quartos.bin` e `estadias.bin`.
