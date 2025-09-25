/* banco.c
   Um mini-sistema bancario em C com persistencia em arquivo (banco.dat).
   Funcionalidades:
   - criar conta
   - listar contas
   - depositar
   - sacar
   - transferir entre contas
   - fechar conta
   - salvar/ler contas do disco
   Observacoes: codigo didatico; nao usar em producao sem melhorias de seguranca.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATAFILE "banco.dat"
#define MAX_ACCOUNTS 1000
#define NAME_LEN 100
#define CPF_LEN 16

typedef struct {
    int id;                 // numero da conta
    char name[NAME_LEN];    // nome do titular
    char cpf[CPF_LEN];      // cpf (string)
    double balance;         // saldo
    int pin;                // senha numerica simples
    int active;             // 1 = ativa, 0 = fechada
} Account;

Account accounts[MAX_ACCOUNTS];
int account_count = 0;
int next_id = 1;

/* Limpa buffer stdin */
void flush_stdin() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

/* Limpa tela de forma portavel */
void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* Pausa aguardando ENTER e limpa a tela */
void pause_and_clear() {
    printf("\nPressione ENTER para voltar ao menu...");
    /* assumimos que antes de chegar aqui flush_stdin foi chamado quando necessario,
       entao getchar aguardara o ENTER do usuario */
    getchar();
    clear_screen();
}

/* Carrega contas do arquivo */
void load_accounts() {
    FILE *f = fopen(DATAFILE, "rb");
    if (!f) {
        return;
    }
    if (fread(&account_count, sizeof(int), 1, f) != 1) { fclose(f); return; }
    if (fread(&next_id, sizeof(int), 1, f) != 1) { fclose(f); return; }
    if (fread(accounts, sizeof(Account), account_count, f) != (size_t)account_count) {
    }
    fclose(f);
}

/* Salva contas no arquivo */
void save_accounts() {
    FILE *f = fopen(DATAFILE, "wb");
    if (!f) {
        printf("Erro ao abrir arquivo para salvar.\n");
        return;
    }
    fwrite(&account_count, sizeof(int), 1, f);
    fwrite(&next_id, sizeof(int), 1, f);
    fwrite(accounts, sizeof(Account), account_count, f);
    fclose(f);
}

/* Encontra indice da conta por id -- retorna -1 se nao achar */
int find_account_index(int id) {
    for (int i = 0; i < account_count; ++i) {
        if (accounts[i].id == id && accounts[i].active) return i;
    }
    return -1;
}

/* Cria nova conta */
void criar_conta() {
    if (account_count >= MAX_ACCOUNTS) {
        printf("Limite de contas atingido.\n");
        return;
    }
    Account a;
    a.id = next_id++;
    a.balance = 0.0;
    a.active = 1;

    printf("Criando conta (ID sera %d)\n", a.id);
    printf("Nome do titular: ");
    flush_stdin();
    if (!fgets(a.name, NAME_LEN, stdin)) { strcpy(a.name, ""); }
    a.name[strcspn(a.name, "\n")] = '\0';

    printf("CPF (apenas digitos): ");
    if (!fgets(a.cpf, CPF_LEN, stdin)) { strcpy(a.cpf, ""); }
    a.cpf[strcspn(a.cpf, "\n")] = '\0';

    printf("Escolha um PIN (4 digitos numericos eh recomendado): ");
    if (scanf("%d", &a.pin) != 1) { a.pin = 0; }
    flush_stdin();

    accounts[account_count++] = a;
    save_accounts();
    printf("Conta criada com sucesso! ID da conta: %d\n", a.id);
}

/* Mostrar conta (resumido) */
void mostrar_conta_resumo(const Account *a) {
    printf("ID: %d | Titular: %s | CPF: %s | Saldo: R$ %.2f\n",
           a->id, a->name, a->cpf, a->balance);
}

/* Listar todas contas ativas */
void listar_contas() {
    printf("==== Lista de contas ativas ====\n");
    int found = 0;
    for (int i = 0; i < account_count; ++i) {
        if (accounts[i].active) {
            mostrar_conta_resumo(&accounts[i]);
            found = 1;
        }
    }
    if (!found) printf("Nenhuma conta ativa encontrada.\n");
}

/* Autenticar conta por id + PIN. Retorna indice ou -1. */
int autenticar_conta(int id) {
    int idx = find_account_index(id);
    if (idx == -1) {
        printf("Conta nao encontrada ou esta fechada.\n");
        return -1;
    }
    int pin;
    printf("Digite o PIN da conta %d: ", id);
    if (scanf("%d", &pin) != 1) { flush_stdin(); return -1; }
    flush_stdin();
    if (accounts[idx].pin != pin) {
        printf("PIN incorreto.\n");
        return -1;
    }
    return idx;
}

/* Depositar */
void depositar() {
    int id;
    double valor;
    printf("ID da conta para deposito: ");
    if (scanf("%d", &id) != 1) { flush_stdin(); return; }
    flush_stdin();
    int idx = find_account_index(id);
    if (idx == -1) { printf("Conta nao encontrada.\n"); return; }

    printf("Valor a depositar: R$ ");
    if (scanf("%lf", &valor) != 1) { flush_stdin(); return; }
    flush_stdin();
    if (valor <= 0) { printf("Valor invalido.\n"); return; }

    accounts[idx].balance += valor;
    save_accounts();
    printf("Deposito realizado. Novo saldo: R$ %.2f\n", accounts[idx].balance);
}

/* Sacar */
void sacar() {
    int id;
    double valor;
    printf("ID da conta para saque: ");
    if (scanf("%d", &id) != 1) { flush_stdin(); return; }
    flush_stdin();
    int idx = autenticar_conta(id);
    if (idx == -1) return;

    printf("Valor a sacar: R$ ");
    if (scanf("%lf", &valor) != 1) { flush_stdin(); return; }
    flush_stdin();
    if (valor <= 0) { printf("Valor invalido.\n"); return; }
    if (accounts[idx].balance < valor) { printf("Saldo insuficiente.\n"); return; }

    accounts[idx].balance -= valor;
    save_accounts();
    printf("Saque efetuado. Saldo atual: R$ %.2f\n", accounts[idx].balance);
}

/* Transferencia entre contas */
void transferir() {
    int id_from, id_to;
    double valor;
    printf("Conta origem (ID): ");
    if (scanf("%d", &id_from) != 1) { flush_stdin(); return; }
    flush_stdin();
    int idx_from = autenticar_conta(id_from);
    if (idx_from == -1) return;

    printf("Conta destino (ID): ");
    if (scanf("%d", &id_to) != 1) { flush_stdin(); return; }
    flush_stdin();
    int idx_to = find_account_index(id_to);
    if (idx_to == -1) { printf("Conta destino nao encontrada.\n"); return; }

    printf("Valor a transferir: R$ ");
    if (scanf("%lf", &valor) != 1) { flush_stdin(); return; }
    flush_stdin();
    if (valor <= 0) { printf("Valor invalido.\n"); return; }
    if (accounts[idx_from].balance < valor) { printf("Saldo insuficiente.\n"); return; }

    accounts[idx_from].balance -= valor;
    accounts[idx_to].balance += valor;
    save_accounts();
    printf("Transferencia concluida. Saldo origem: R$ %.2f | Saldo destino: R$ %.2f\n",
           accounts[idx_from].balance, accounts[idx_to].balance);
}

/* Fechar conta */
void fechar_conta() {
    int id;
    printf("ID da conta a fechar: ");
    if (scanf("%d", &id) != 1) { flush_stdin(); return; }
    flush_stdin();
    int idx = autenticar_conta(id);
    if (idx == -1) return;

    if (accounts[idx].balance != 0.0) {
        printf("Conta tem saldo diferente de zero (R$ %.2f). Faca saque/transferencia antes de fechar.\n", accounts[idx].balance);
        return;
    }

    accounts[idx].active = 0;
    save_accounts();
    printf("Conta %d encerrada com sucesso.\n", id);
}

/* Mostrar detalhes de uma conta */
void detalhes_conta() {
    int id;
    printf("ID da conta: ");
    if (scanf("%d", &id) != 1) { flush_stdin(); return; }
    flush_stdin();
    int idx = autenticar_conta(id);
    if (idx == -1) return;

    Account *a = &accounts[idx];
    printf("==== Dados da conta %d ====\n", a->id);
    printf("Titular: %s\n", a->name);
    printf("CPF: %s\n", a->cpf);
    printf("Saldo: R$ %.2f\n", a->balance);
}

/* Menu principal */
void menu() {
    int opt = 0;
    while (1) {
        printf("\n==== MENU DO BANCO ====\n");
        printf("1 - Criar conta\n");
        printf("2 - Listar contas\n");
        printf("3 - Depositar\n");
        printf("4 - Sacar\n");
        printf("5 - Transferir\n");
        printf("6 - Detalhes da conta\n");
        printf("7 - Fechar conta\n");
        printf("0 - Sair\n");
        printf("Escolha: ");
        if (scanf("%d", &opt) != 1) { flush_stdin(); opt = -1; }
        /* limpa newline restante para que getchar() em pause_and_clear aguarde corretamente */
        flush_stdin();

        /* limpa a tela logo apos escolher a opcao */
        clear_screen();

        switch (opt) {
            case 1: criar_conta(); break;
            case 2: listar_contas(); break;
            case 3: depositar(); break;
            case 4: sacar(); break;
            case 5: transferir(); break;
            case 6: detalhes_conta(); break;
            case 7: fechar_conta(); break;
            case 0: printf("Saindo... Ate mais, meu nobre!\n"); return;
            default: printf("Opcao invalida.\n");
        }

        /* apos executar a acao, pausa e limpa a tela antes de reexibir o menu */
        pause_and_clear();
    }
}

int main() {
    load_accounts();
    for (int i = 0; i < account_count; ++i) {
        if (accounts[i].id >= next_id) next_id = accounts[i].id + 1;
    }
    clear_screen();
    menu();
    return 0;
}
