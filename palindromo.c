/*
 * ============================================================
 * PALÍNDROMO - 3 PROCESOS MPI
 * Estudiante: Gianina Rodriguez Mendez
 * Iniciales: grm
 * ============================================================
 * Flujo de relevo inverso: Proceso 2 -> Proceso 1 -> Proceso 0
 * Solo se usa MPI_Send y MPI_Recv (NO MPI_Gather ni MPI_Bcast)
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <mpi.h>

/* ============================================================
 * FUNCIONES AUXILIARES
 * ============================================================ */

/* Función para verificar si una palabra es palíndromo */
int grm_es_palindromo(char *grm_palabra) {
    int grm_longitud = strlen(grm_palabra);
    int grm_inicio = 0;
    int grm_fin = grm_longitud - 1;

    while (grm_inicio < grm_fin) {
        if (tolower(grm_palabra[grm_inicio]) != tolower(grm_palabra[grm_fin])) {
            return 0; /* No es palíndromo */
        }
        grm_inicio++;
        grm_fin--;
    }
    return 1; /* Es palíndromo */
}

/* Función para limpiar una palabra (solo letras minúsculas) */
void grm_limpiar_palabra(char *grm_entrada, char *grm_salida) {
    int grm_i = 0;
    int grm_j = 0;

    while (grm_entrada[grm_i] != '\0') {
        if (isalpha(grm_entrada[grm_i])) {
            grm_salida[grm_j] = tolower(grm_entrada[grm_i]);
            grm_j++;
        }
        grm_i++;
    }
    grm_salida[grm_j] = '\0';
}

/* Función para buscar palíndromos en un texto */
int grm_buscar_palindromos(char *grm_texto, char grm_palindromos[][100]) {
    int grm_contador = 0;
    char *grm_token;
    char grm_palabra_limpiada[100];
    char grm_copia_texto[2000];

    strcpy(grm_copia_texto, grm_texto);
    grm_token = strtok(grm_copia_texto, " \t\n,.;:!?");

    while (grm_token != NULL && grm_contador < 50) {
        grm_limpiar_palabra(grm_token, grm_palabra_limpiada);

        /* Solo considerar palabras de 2 o más caracteres */
        if (strlen(grm_palabra_limpiada) >= 2) {
            if (grm_es_palindromo(grm_palabra_limpiada)) {
                strcpy(grm_palindromos[grm_contador], grm_palabra_limpiada);
                grm_contador++;
            }
        }

        grm_token = strtok(NULL, " \t\n,.;:!?");
    }

    return grm_contador;
}

/* ============================================================
 * FUNCIÓN PRINCIPAL
 * ============================================================ */
int main(int argc, char **argv) {
    /* Variables MPI */
    int grm_rank;
    int grm_size;
    int grm_i;
    int grm_j;

    /* Variables de texto y palíndromos */
    char grm_texto_proceso0[2000] = "radar rotor ana oso reconocer civil nivel";
    char grm_texto_proceso1[2000] = "anita lava la tina ala ojo seres anilana";
    char grm_texto_proceso2[2000] = "dabale arroz a la zorra el abad oso radar";

    char grm_mi_texto[2000];
    char grm_mis_palindromos[50][100];
    char grm_palindromos_recibidos[150][100];
    int grm_mi_contador = 0;
    int grm_contador_recibido = 0;
    int grm_contador_total = 0;

    /* Inicialización MPI */
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &grm_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &grm_rank);

    /* Verificar que sean exactamente 3 procesadores */
    MPI_Comm_size(MPI_COMM_WORLD, &grm_size);
    if (grm_size != 3) {
        if (grm_rank == 0) {
            printf("ERROR: Este programa debe ejecutarse con exactamente 3 procesadores.\n");
            printf("Use: mpirun -np 3 ./grm_palindromo\n");
        }
        MPI_Finalize();
        return 1;
    }

    /* Asignar texto según el rango del proceso */
    if (grm_rank == 0) {
        strcpy(grm_mi_texto, grm_texto_proceso0);
    } else if (grm_rank == 1) {
        strcpy(grm_mi_texto, grm_texto_proceso1);
    } else if (grm_rank == 2) {
        strcpy(grm_mi_texto, grm_texto_proceso2);
    }

    /* ============================================================
     * PROCESADOR 2 (EL INICIADOR)
     * Busca palíndromos y los envía al Procesador 1
     * ============================================================ */
    if (grm_rank == 2) {
        printf("\n[Proceso 2 - INICIADOR]\n");
        printf("Texto asignado: %s\n", grm_mi_texto);

        grm_mi_contador = grm_buscar_palindromos(grm_mi_texto, grm_mis_palindromos);

        printf("Palíndromos encontrados por proceso 2: %d\n", grm_mi_contador);
        for (grm_i = 0; grm_i < grm_mi_contador; grm_i++) {
            printf("  - %s\n", grm_mis_palindromos[grm_i]);
        }

        /* Enviar cantidad de palíndromos al Proceso 1 */
        MPI_Send(&grm_mi_contador, 1, MPI_INT, 1, 100, MPI_COMM_WORLD);

        /* Enviar cada palíndromo al Proceso 1 */
        for (grm_i = 0; grm_i < grm_mi_contador; grm_i++) {
            MPI_Send(grm_mis_palindromos[grm_i], 100, MPI_CHAR, 1, 101, MPI_COMM_WORLD);
        }

        printf("Proceso 2: Enviados %d palíndromos al Proceso 1\n", grm_mi_contador);
    }

    /* ============================================================
     * PROCESADOR 1 (EL PUENTE)
     * Recibe del Proceso 2, agrega los suyos y envía al Proceso 0
     * ============================================================ */
    else if (grm_rank == 1) {
        printf("\n[Proceso 1 - PUENTE]\n");
        printf("Texto asignado: %s\n", grm_mi_texto);

        /* Primero buscar sus propios palíndromos */
        grm_mi_contador = grm_buscar_palindromos(grm_mi_texto, grm_mis_palindromos);
        printf("Palíndromos propios encontrados: %d\n", grm_mi_contador);
        for (grm_i = 0; grm_i < grm_mi_contador; grm_i++) {
            printf("  - %s\n", grm_mis_palindromos[grm_i]);
        }

        /* Recibir datos del Proceso 2 */
        MPI_Recv(&grm_contador_recibido, 1, MPI_INT, 2, 100, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("Proceso 1: Recibidos %d palíndromos del Proceso 2\n", grm_contador_recibido);

        for (grm_i = 0; grm_i < grm_contador_recibido; grm_i++) {
            MPI_Recv(grm_palindromos_recibidos[grm_i], 100, MPI_CHAR, 2, 101,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            printf("  Recibido: %s\n", grm_palindromos_recibidos[grm_i]);
        }

        /* Juntar palíndromos recibidos + propios */
        grm_contador_total = grm_contador_recibido;
        for (grm_i = 0; grm_i < grm_mi_contador; grm_i++) {
            strcpy(grm_palindromos_recibidos[grm_contador_total], grm_mis_palindromos[grm_i]);
            grm_contador_total++;
        }

        printf("Proceso 1: Total acumulado = %d palíndromos\n", grm_contador_total);

        /* Enviar todo al Proceso 0 */
        MPI_Send(&grm_contador_total, 1, MPI_INT, 0, 200, MPI_COMM_WORLD);
        for (grm_i = 0; grm_i < grm_contador_total; grm_i++) {
            MPI_Send(grm_palindromos_recibidos[grm_i], 100, MPI_CHAR, 0, 201, MPI_COMM_WORLD);
        }

        printf("Proceso 1: Enviados %d palíndromos al Proceso 0\n", grm_contador_total);
    }

    /* ============================================================
     * PROCESADOR 0 (EL RECOLECTOR)
     * Recibe del Proceso 1 e imprime el reporte completo
     * ============================================================ */
    else if (grm_rank == 0) {
        printf("\n[Proceso 0 - RECOLECTOR]\n");
        printf("Texto asignado: %s\n", grm_mi_texto);

        /* Buscar sus propios palíndromos (para reporte) */
        grm_mi_contador = grm_buscar_palindromos(grm_mi_texto, grm_mis_palindromos);
        printf("Palíndromos propios del proceso 0: %d\n", grm_mi_contador);

        /* Recibir paquete final del Proceso 1 */
        MPI_Recv(&grm_contador_total, 1, MPI_INT, 1, 200, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        printf("Proceso 0: Recibidos %d palíndromos del Proceso 1\n", grm_contador_total);

        for (grm_i = 0; grm_i < grm_contador_total; grm_i++) {
            MPI_Recv(grm_palindromos_recibidos[grm_i], 100, MPI_CHAR, 1, 201,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        /* ============================================================
         * REPORTE COMPLETO EN PANTALLA
         * ============================================================ */
        printf("\n");
        printf("============================================================\n");
        printf("           REPORTE COMPLETO DE PALÍNDROMOS\n");
        printf("           Estudiante: Gianina Rodriguez Mendez\n");
        printf("============================================================\n\n");

        printf("Palíndromos encontrados por cada proceso:\n");
        printf("  Proceso 0 (Recolector): %d palíndromos\n", grm_mi_contador);
        printf("  Proceso 1 (Puente):     contribuyó al paquete\n");
        printf("  Proceso 2 (Iniciador):  contribuyó al paquete\n\n");

        printf("TOTAL DE PALÍNDROMOS RECIBIDOS: %d\n\n", grm_contador_total);

        printf("Lista completa de palíndromos:\n");
        printf("------------------------------------------------------------\n");
        for (grm_i = 0; grm_i < grm_contador_total; grm_i++) {
            printf("  %2d. %s\n", grm_i + 1, grm_palindromos_recibidos[grm_i]);
        }
        printf("------------------------------------------------------------\n");

        printf("\n[FIN DEL REPORTE] Proceso 0 completó la recolección.\n");
        printf("============================================================\n");
    }

    MPI_Finalize();
    return 0;
}
