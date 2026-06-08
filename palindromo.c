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

/* Función auxiliar para verificar si es palíndromo */
/* NOTA: Se usa el prefijo grm_ en los parámetros también */
int grm_verificar_palindromo(char *grm_palabra) {
    int grm_longitud = strlen(grm_palabra);
    int grm_inicio = 0;
    int grm_fin = grm_longitud - 1;

    while (grm_inicio < grm_fin) {
        /* Convertir a minúscula para comparar */
        if (tolower(grm_palabra[grm_inicio]) != tolower(grm_palabra[grm_fin])) {
            return 0; /* No es */
        }
        grm_inicio++;
        grm_fin--;
    }
    return 1; /* Sí es */
}

int main(int argc, char** argv) {
    /* 1. DECLARACIÓN DE VARIABLES MPI (Con prefijo grm_) */
    int grm_rank;
    int grm_size;
    int grm_estado = MPI_SUCCESS;

    /* 2. INICIALIZACIÓN */
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &grm_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &grm_size);

    /* Verificación estricta de 3 procesadores */
    if (grm_size != 3) {
        if (grm_rank == 0) {
            printf("ERROR: Debe ejecutar con mpirun -np 3\n");
        }
        MPI_Finalize();
        return 1;
    }

    /* 3. DECLARACIÓN DE VARIABLES DE TEXTO Y BÚFERES (Con prefijo grm_) */
    /* Cada proceso tiene su propio texto independiente */
    char grm_texto_asignado[500];
    
    /* Búferes para guardar palíndromos encontrados */
    char grm_mis_palindromos[50][100];
    char grm_paquete_recibido[150][100];
    
    /* Contadores (Con prefijo grm_) */
    int grm_contador_local = 0;
    int grm_contador_recibido = 0;
    int grm_contador_total = 0;
    
    /* Variable auxiliar para bucles y strtok */
    char grm_copia_texto[500];
    char grm_palabra_actual[100];
    char *grm_token;
    int grm_i;
    int grm_j;

    /* Asignación de textos independientes según el rango */
    if (grm_rank == 0) {
        strcpy(grm_texto_asignado, "radar rotor nivel ana oso");
    } else if (grm_rank == 1) {
        strcpy(grm_texto_asignado, "anita lava la tina ala ojo seres");
    } else if (grm_rank == 2) {
        strcpy(grm_texto_asignado, "reconocer civil dabale arroz a la zorra el abad");
    }

    /* ============================================================
     * PROCESO 2 (EL INICIO)
     * Busca y envía al Proceso 1
     * ============================================================ */
    if (grm_rank == 2) {
        printf("[Proceso 2] Iniciando búsqueda...\n");
        
        /* Copia para no destruir el texto original */
        strcpy(grm_copia_texto, grm_texto_asignado);
        grm_token = strtok(grm_copia_texto, " ");

        while (grm_token != NULL) {
            /* Limpiar palabra de caracteres raros si fuera necesario, 
               aquí asumimos texto limpio o usamos strcmp directo si strtok separa bien */
            if (grm_verificar_palindromo(grm_token)) {
                strcpy(grm_mis_palindromos[grm_contador_local], grm_token);
                grm_contador_local++;
            }
            grm_token = strtok(NULL, " ");
        }

        printf("[Proceso 2] Encontré %d palíndromos. Enviando al Proceso 1...\n", grm_contador_local);

        /* Enviar la cantidad de palabras encontradas */
        MPI_Send(&grm_contador_local, 1, MPI_INT, 1, 10, MPI_COMM_WORLD);

        /* Enviar las palabras una por una */
        for (grm_i = 0; grm_i < grm_contador_local; grm_i++) {
            MPI_Send(grm_mis_palindromos[grm_i], 100, MPI_CHAR, 1, 11, MPI_COMM_WORLD);
        }
    }

    /* ============================================================
     * PROCESO 1 (EL PUENTE)
     * Recibe de 2, suma los suyos y envía a 0
     * ============================================================ */
    else if (grm_rank == 1) {
        /* Primero, buscar sus propios palíndromos */
        printf("[Proceso 1] Iniciando búsqueda propia...\n");
        strcpy(grm_copia_texto, grm_texto_asignado);
        grm_token = strtok(grm_copia_texto, " ");

        while (grm_token != NULL) {
            if (grm_verificar_palindromo(grm_token)) {
                strcpy(grm_mis_palindromos[grm_contador_local], grm_token);
                grm_contador_local++;
            }
            grm_token = strtok(NULL, " ");
        }

        /* SEGUNDO: Recibir del Proceso 2 */
        MPI_Recv(&grm_contador_recibido, 1, MPI_INT, 2, 10, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        
        for (grm_i = 0; grm_i < grm_contador_recibido; grm_i++) {
            MPI_Recv(grm_paquete_recibido[grm_i], 100, MPI_CHAR, 2, 11, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        /* TERCERO: Unir todo (Lo recibido + Lo propio) */
        /* Copiar lo recibido al paquete final */
        for (grm_i = 0; grm_i < grm_contador_recibido; grm_i++) {
            strcpy(grm_paquete_recibido[grm_i], grm_paquete_recibido[grm_i]); /* Ya están ahí, pero por seguridad lógica */
        }
        
        /* Agregar los propios al final del paquete */
        grm_contador_total = grm_contador_recibido;
        for (grm_j = 0; grm_j < grm_contador_local; grm_j++) {
            strcpy(grm_paquete_recibido[grm_contador_total], grm_mis_palindromos[grm_j]);
            grm_contador_total++;
        }

        printf("[Proceso 1] Total acumulado: %d. Enviando al Proceso 0...\n", grm_contador_total);

        /* Enviar todo al Proceso 0 */
        MPI_Send(&grm_contador_total, 1, MPI_INT, 0, 20, MPI_COMM_WORLD);
        for (grm_i = 0; grm_i < grm_contador_total; grm_i++) {
            MPI_Send(grm_paquete_recibido[grm_i], 100, MPI_CHAR, 0, 21, MPI_COMM_WORLD);
        }
    }

    /* ============================================================
     * PROCESO 0 (EL RECOLECTOR)
     * Recibe de 1 e imprime reporte
     * ============================================================ */
    else if (grm_rank == 0) {
        /* Recibir paquete del Proceso 1 */
        MPI_Recv(&grm_contador_total, 1, MPI_INT, 1, 20, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        
        for (grm_i = 0; grm_i < grm_contador_total; grm_i++) {
            MPI_Recv(grm_paquete_recibido[grm_i], 100, MPI_CHAR, 1, 21, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        /* Imprimir reporte */
        printf("\n========================================\n");
        printf("REPORTE FINAL DE PALÍNDROMOS\n");
        printf("Estudiante: Gianina Rodriguez Mendez\n");
        printf("========================================\n");
        printf("Total de palíndromos encontrados: %d\n\n", grm_contador_total);

        for (grm_i = 0; grm_i < grm_contador_total; grm_i++) {
            printf("%d. %s\n", grm_i + 1, grm_paquete_recibido[grm_i]);
        }
        printf("========================================\n");
    }

    MPI_Finalize();
    return 0;
}
