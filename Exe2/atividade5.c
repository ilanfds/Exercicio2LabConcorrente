/* Disciplina: Programacao Concorrente */
/* Prof.: Silvana Rossetto */
/* Atividade 5: Sincronizacao condicional - impressao de multiplos de 1000 */

#include <stdio.h>
#include <stdlib.h> 
#include <pthread.h>

long int soma = 0; //variavel compartilhada entre as threads
int nthreads_global = 0; //numero de threads (para calcular valor final)
pthread_mutex_t mutex; //variavel de lock para exclusao mutua
pthread_cond_t cond_multiplo; //variavel de condicao: multiplo de 1000 alcancado
pthread_cond_t cond_impresso; //variavel de condicao: valor foi impresso
int multiplo_alcancado = 0; //flag: indica se um multiplo de 1000 foi alcancado
int valor_impresso = 1; //flag: indica se o valor ja foi impresso (inicia como 1)
long int multiplo_a_imprimir = 0; //guarda o valor exato do multiplo a ser impresso

//funcao executada pelas threads
void *ExecutaTarefa (void *arg) {
  long int id = (long int) arg;
  printf("Thread : %ld esta executando...\n", id);

  for (int i=0; i<100000; i++) {
     //--entrada na SC
     pthread_mutex_lock(&mutex);

     //--SC (seção critica)
     soma++; //incrementa a variavel compartilhada

     //verifica se alcancou um multiplo de 1000
     if (soma % 1000 == 0) {
        multiplo_a_imprimir = soma; //guarda o valor exato do multiplo
        multiplo_alcancado = 1; //sinaliza que um multiplo foi alcancado
        valor_impresso = 0; //marca que o valor ainda nao foi impresso

        //acorda a thread extra para imprimir
        pthread_cond_signal(&cond_multiplo);

        //espera a thread extra imprimir o valor antes de continuar
        while (!valor_impresso) {
           pthread_cond_wait(&cond_impresso, &mutex);
        }
     }

     //--saida da SC
     pthread_mutex_unlock(&mutex);
  }
  printf("Thread : %ld terminou!\n", id);
  pthread_exit(NULL);
}

//funcao executada pela thread de log
void *extra (void *args) {
  printf("Extra : esta executando...\n");

  long int ultimo_impresso = 0;
  long int valor_final = nthreads_global * 100000; //cada thread incrementa 100000 vezes

  while (1) {
     pthread_mutex_lock(&mutex);

     //espera ate que um multiplo de 1000 seja alcancado
     while (!multiplo_alcancado) {
        pthread_cond_wait(&cond_multiplo, &mutex);
     }

     //imprime o valor do multiplo (guardado em multiplo_a_imprimir)
     if (multiplo_a_imprimir > ultimo_impresso) {
        printf("soma = %ld\n", multiplo_a_imprimir);
        ultimo_impresso = multiplo_a_imprimir;
     }

     //marca que o valor foi impresso
     multiplo_alcancado = 0;
     valor_impresso = 1;

     //acorda todas as threads que estao esperando
     pthread_cond_broadcast(&cond_impresso);

     //verifica se ja imprimiu o ultimo multiplo (valor final)
     int terminou = (soma >= valor_final);

     pthread_mutex_unlock(&mutex);

     //termina quando alcanca o valor final
     if (terminou) break;
  }

  printf("Extra : terminou!\n");
  pthread_exit(NULL);
}

//fluxo principal
int main(int argc, char *argv[]) {
   pthread_t *tid; //identificadores das threads no sistema
   int nthreads; //qtde de threads (passada linha de comando)

   //--le e avalia os parametros de entrada
   if(argc<2) {
      printf("Digite: %s <numero de threads>\n", argv[0]);
      return 1;
   }
   nthreads = atoi(argv[1]);
   nthreads_global = nthreads; //armazena em variavel global para thread extra

   //--aloca as estruturas
   tid = (pthread_t*) malloc(sizeof(pthread_t)*(nthreads+1));
   if(tid==NULL) {puts("ERRO--malloc"); return 2;}

   //--inicilaiza o mutex (lock de exclusao mutua)
   pthread_mutex_init(&mutex, NULL);

   //--inicializa as variaveis de condicao
   pthread_cond_init(&cond_multiplo, NULL);
   pthread_cond_init(&cond_impresso, NULL);

   //--cria as threads
   for(long int t=0; t<nthreads; t++) {
     if (pthread_create(&tid[t], NULL, ExecutaTarefa, (void *)t)) {
       printf("--ERRO: pthread_create()\n"); exit(-1);
     }
   }

   //--cria thread de log
   if (pthread_create(&tid[nthreads], NULL, extra, NULL)) {
      printf("--ERRO: pthread_create()\n"); exit(-1);
   }

   //--espera todas as threads terminarem
   for (int t=0; t<nthreads+1; t++) {
     if (pthread_join(tid[t], NULL)) {
         printf("--ERRO: pthread_join() \n"); exit(-1); 
     } 
   } 

   //--finaliza as variaveis de sincronizacao
   pthread_mutex_destroy(&mutex);
   pthread_cond_destroy(&cond_multiplo);
   pthread_cond_destroy(&cond_impresso);

   printf("Valor final de 'soma' = %ld\n", soma);

   return 0;
}
