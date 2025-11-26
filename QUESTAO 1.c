#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Conta {
    int numero;
    char titular[50];
    float saldo;
};

const char NOME_ARQUIVO[] = "contas.dat";
const char SENHA_ADMIN[]  = "1234";

// ======================= Funcoes auxiliares =======================

void limparEntrada(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

int gerarProximoNumeroConta(void) {
    FILE *arquivo = fopen(NOME_ARQUIVO, "rb");
    struct Conta conta;
    int ultimoNumero = 0;

    if (arquivo == NULL) {
        return 1;
    }

    while (fread(&conta, sizeof(struct Conta), 1, arquivo) == 1) {
        if (conta.numero > ultimoNumero) {
            ultimoNumero = conta.numero;
        }
    }

    fclose(arquivo);
    return ultimoNumero + 1;
}

// ======================= Operações principais =====================

// 1. Criar Conta
void criarConta(void) {
    FILE *arquivo;
    struct Conta novaConta;

    printf("\n=== Criar nova conta ===\n");

    novaConta.numero = gerarProximoNumeroConta();
    novaConta.saldo = 0.0f;

    printf("Numero da nova conta: %d\n", novaConta.numero);

    printf("Nome do titular: ");
    limparEntrada();
    fgets(novaConta.titular, sizeof(novaConta.titular), stdin);

    size_t len = strlen(novaConta.titular);
    if (len > 0 && novaConta.titular[len - 1] == '\n') {
        novaConta.titular[len - 1] = '\0';
    }

    arquivo = fopen(NOME_ARQUIVO, "ab");
    if (arquivo == NULL) {
        printf("Erro ao abrir o arquivo para escrita.\n");
        return;
    }

    fwrite(&novaConta, sizeof(struct Conta), 1, arquivo);
    fclose(arquivo);

    printf("Conta criada com sucesso!\n");
}

// 2. Extrato
void extrato(void) {
    FILE *arquivo;
    struct Conta conta;
    int numero;
    int encontrou = 0;

    printf("\n=== Extrato ===\n");
    printf("Digite o numero da conta: ");
    scanf("%d", &numero);

    arquivo = fopen(NOME_ARQUIVO, "rb");
    if (arquivo == NULL) {
        printf("Nenhuma conta cadastrada ainda.\n");
        return;
    }

    while (fread(&conta, sizeof(struct Conta), 1, arquivo) == 1) {
        if (conta.numero == numero) {
            encontrou = 1;
            printf("\nTitular: %s\n", conta.titular);
            printf("Numero : %d\n", conta.numero);
            printf("Saldo  : R$ %.2f\n", conta.saldo);
            break;
        }
    }

    if (!encontrou) {
        printf("Conta nao encontrada.\n");
    }

    fclose(arquivo);
}

// 3. Deposito
void deposito(void) {
    FILE *arquivo;
    struct Conta conta;
    int numero;
    float valor;
    int encontrou = 0;

    printf("\n=== Deposito ===\n");
    printf("Numero da conta: ");
    scanf("%d", &numero);

    printf("Valor do deposito: ");
    scanf("%f", &valor);

    if (valor <= 0) {
        printf("Valor invalido.\n");
        return;
    }

    arquivo = fopen(NOME_ARQUIVO, "rb+");
    if (arquivo == NULL) {
        printf("Erro ao abrir o arquivo. Nao ha contas cadastradas.\n");
        return;
    }

    // Percorre o arquivo em busca da conta
    while (fread(&conta, sizeof(struct Conta), 1, arquivo) == 1) {
        if (conta.numero == numero) {
            encontrou = 1;
            conta.saldo += valor;

            // Volta o ponteiro de arquivo para regravar esta conta
            fseek(arquivo, -(long)sizeof(struct Conta), SEEK_CUR);
            fwrite(&conta, sizeof(struct Conta), 1, arquivo);

            printf("Deposito realizado com sucesso!\n");
            printf("Novo saldo: R$ %.2f\n", conta.saldo);
            break;
        }
    }

    if (!encontrou) {
        printf("Conta nao encontrada.\n");
    }

    fclose(arquivo);
}

// 4. Saque
void saque(void) {
    FILE *arquivo;
    struct Conta conta;
    int numero;
    float valor;
    int encontrou = 0;

    printf("\n=== Saque ===\n");
    printf("Numero da conta: ");
    scanf("%d", &numero);

    printf("Valor do saque: ");
    scanf("%f", &valor);

    if (valor <= 0) {
        printf("Valor invalido.\n");
        return;
    }

    arquivo = fopen(NOME_ARQUIVO, "rb+");
    if (arquivo == NULL) {
        printf("Erro ao abrir o arquivo. Nao ha contas cadastradas.\n");
        return;
    }

    while (fread(&conta, sizeof(struct Conta), 1, arquivo) == 1) {
        if (conta.numero == numero) {
            encontrou = 1;

            if (conta.saldo < valor) {
                printf("Saldo insuficiente. Saldo atual: R$ %.2f\n", conta.saldo);
                fclose(arquivo);
                return;
            }

            conta.saldo -= valor;

            fseek(arquivo, -(long)sizeof(struct Conta), SEEK_CUR);
            fwrite(&conta, sizeof(struct Conta), 1, arquivo);

            printf("Saque realizado com sucesso!\n");
            printf("Novo saldo: R$ %.2f\n", conta.saldo);
            break;
        }
    }

    if (!encontrou) {
        printf("Conta nao encontrada.\n");
    }

    fclose(arquivo);
}

// 5. Transferencia
void transferencia(void) {
    FILE *arquivo;
    struct Conta contaOrigem, contaDestino;
    int numeroOrigem, numeroDestino;
    float valor;
    int encontrouOrigem = 0;
    int encontrouDestino = 0;
    long posOrigem = -1;
    long posDestino = -1;

    printf("\n=== Transferencia ===\n");
    printf("Numero da conta de origem : ");
    scanf("%d", &numeroOrigem);
    printf("Numero da conta de destino: ");
    scanf("%d", &numeroDestino);

    if (numeroOrigem == numeroDestino) {
        printf("Contas de origem e destino devem ser diferentes.\n");
        return;
    }

    printf("Valor da transferencia: ");
    scanf("%f", &valor);

    if (valor <= 0) {
        printf("Valor invalido.\n");
        return;
    }

    arquivo = fopen(NOME_ARQUIVO, "rb+");
    if (arquivo == NULL) {
        printf("Erro ao abrir o arquivo. Nao ha contas cadastradas.\n");
        return;
    }

    // Primeiro, encontrar as duas contas e guardar suas posicoes
    while (1) {
        long posAtual = ftell(arquivo);
        if (fread(&contaOrigem, sizeof(struct Conta), 1, arquivo) != 1) {
            break;
        }

        if (contaOrigem.numero == numeroOrigem) {
            encontrouOrigem = 1;
            posOrigem = posAtual;
        }

        if (contaOrigem.numero == numeroDestino) {
            encontrouDestino = 1;
            posDestino = posAtual;
            contaDestino = contaOrigem;
        }
    }

    if (!encontrouOrigem || !encontrouDestino) {
        printf("Conta de origem ou destino nao encontrada.\n");
        fclose(arquivo);
        return;
    }

    fseek(arquivo, posOrigem, SEEK_SET);
    fread(&contaOrigem, sizeof(struct Conta), 1, arquivo);

    if (contaOrigem.saldo < valor) {
        printf("Saldo insuficiente na conta de origem. Saldo atual: R$ %.2f\n", contaOrigem.saldo);
        fclose(arquivo);
        return;
    }

    contaOrigem.saldo -= valor;
    contaDestino.saldo += valor;

    fseek(arquivo, posOrigem, SEEK_SET);
    fwrite(&contaOrigem, sizeof(struct Conta), 1, arquivo);

    fseek(arquivo, posDestino, SEEK_SET);
    fwrite(&contaDestino, sizeof(struct Conta), 1, arquivo);

    printf("Transferencia realizada com sucesso!\n");
    printf("Saldo conta origem (%d): R$ %.2f\n", contaOrigem.numero, contaOrigem.saldo);
    printf("Saldo conta destino (%d): R$ %.2f\n", contaDestino.numero, contaDestino.saldo);

    fclose(arquivo);
}

void listarContas(void) {
    char senhaDigitada[20];
    FILE *arquivo;
    struct Conta conta;

    printf("\n=== Listar todas as contas (ADMIN) ===\n");
    printf("Digite a senha de administrador: ");
    limparEntrada();
    scanf("%19s", senhaDigitada);

    if (strcmp(senhaDigitada, SENHA_ADMIN) != 0) {
        printf("Senha incorreta. Acesso negado.\n");
        return;
    }

    arquivo = fopen(NOME_ARQUIVO, "rb");
    if (arquivo == NULL) {
        printf("Nenhuma conta cadastrada ainda.\n");
        return;
    }

    printf("\n--- Contas cadastradas ---\n");
    while (fread(&conta, sizeof(struct Conta), 1, arquivo) == 1) {
        printf("Conta: %d | Titular: %-20s | Saldo: R$ %8.2f\n",
               conta.numero, conta.titular, conta.saldo);
    }

    fclose(arquivo);
}

// ======================= Funcao principal =========================

int main(void) {
    int opcao;

    FILE *arquivo = fopen(NOME_ARQUIVO, "ab");
    if (arquivo != NULL) {
        fclose(arquivo);
    }

    do {
        printf("\n=======================================\n");
        printf("   SISTEMA BANCARIO - ARQUIVOS (C)\n");
        printf("=======================================\n");
        printf("1 - Criar conta\n");
        printf("2 - Extrato\n");
        printf("3 - Deposito\n");
        printf("4 - Saque\n");
        printf("5 - Transferencia\n");
        printf("6 - Listar todas as contas (admin)\n");
        printf("7 - Sair\n");
        printf("Escolha uma opcao: ");
        scanf("%d", &opcao);

        switch (opcao) {
            case 1:
                criarConta();
                break;
            case 2:
                extrato();
                break;
            case 3:
                deposito();
                break;
            case 4:
                saque();
                break;
            case 5:
                transferencia();
                break;
            case 6:
                listarContas();
                break;
            case 7:
                printf("\nSaindo do sistema. Ate logo!\n");
                break;
            default:
                printf("Opcao invalida. Tente novamente.\n");
        }

    } while (opcao != 7);

    return 0;
}

