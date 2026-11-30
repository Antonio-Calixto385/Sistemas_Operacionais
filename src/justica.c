#define _DEFAULT_SOURCE
#include <pthread.h>
#include <semaphore.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    int id;
    uint64_t solicitacoes;
    uint64_t aquisicoes;
    uint64_t espera_total_us;
    uint64_t espera_max_us;
} ThreadStats;

typedef struct Request {
    int thread_id;
    uint64_t seq;
    pthread_cond_t cond;
    bool granted;
    struct Request *next;
} Request;

static atomic_int stop_flag;
static sem_t resource_sem;
static pthread_mutex_t fifo_mutex=PTHREAD_MUTEX_INITIALIZER;
static Request *fifo_head,*fifo_tail;
static int units_available;
static atomic_int pending_count;
static ThreadStats *stats;
static int thread_count;
static int strategy_fifo;
static pthread_mutex_t stats_mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t order_mutex=PTHREAD_MUTEX_INITIALIZER;
static FILE *order_file;
static uint64_t global_request_seq;

static uint64_t monotonic_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    return (uint64_t)ts.tv_sec*1000000ULL+(uint64_t)ts.tv_nsec/1000;
}

static void update_wait(int id,uint64_t wait_us) {
    pthread_mutex_lock(&stats_mutex);
    stats[id].aquisicoes++;
    stats[id].espera_total_us+=wait_us;
    if (wait_us>stats[id].espera_max_us) stats[id].espera_max_us=wait_us;
    pthread_mutex_unlock(&stats_mutex);
}

static void grant_waiters(void) {
    while (units_available>0 && fifo_head) {
        Request *r=fifo_head;
        fifo_head=r->next;
        if (!fifo_head) fifo_tail=NULL;
        units_available--;
        r->granted=true;
        pthread_cond_signal(&r->cond);
    }
}

static bool fifo_acquire(int id,uint64_t *wait_us,uint64_t seq) {
    Request r={.thread_id=id,.seq=seq,.granted=false,.next=NULL};
    pthread_cond_init(&r.cond,NULL);
    uint64_t start=monotonic_us();
    pthread_mutex_lock(&fifo_mutex);
    atomic_fetch_add(&pending_count,1);
    if (fifo_tail) fifo_tail->next=&r;
    else fifo_head=&r;
    fifo_tail=&r;
    grant_waiters();
    while (!r.granted) pthread_cond_wait(&r.cond,&fifo_mutex);
    atomic_fetch_add(&pending_count,-1);
    pthread_mutex_unlock(&fifo_mutex);
    *wait_us=monotonic_us()-start;
    pthread_cond_destroy(&r.cond);
    return true;
}

static void fifo_release(void) {
    pthread_mutex_lock(&fifo_mutex);
    units_available++;
    grant_waiters();
    pthread_mutex_unlock(&fifo_mutex);
}

static void *worker(void *arg) {
    int id=(int)(intptr_t)arg;
    uint64_t seq=0;
    for (;;) {
        if (atomic_load(&stop_flag)) break;
        uint64_t start=monotonic_us();
        pthread_mutex_lock(&stats_mutex);
        stats[id].solicitacoes++;
        pthread_mutex_unlock(&stats_mutex);

        uint64_t wait_us=0;
        seq++;
        if (strategy_fifo) {
            pthread_mutex_lock(&order_mutex);
            if (!order_file) order_file=fopen("resultados/ordem.csv","w");
            if (!order_file) order_file=fopen("ordem.csv","w");
            if (ftell(order_file)==0)
                fprintf(order_file,"tipo,sequencia,thread\n");
            uint64_t solicitacao=++global_request_seq;
            fprintf(order_file,"solicitacao,%llu,%d\n",(unsigned long long)solicitacao,id+1);
            fflush(order_file);
            pthread_mutex_unlock(&order_mutex);
            fifo_acquire(id,&wait_us,seq);
            pthread_mutex_lock(&order_mutex);
            fprintf(order_file,"aquisicao,%llu,%d\n",(unsigned long long)solicitacao,id+1);
            fflush(order_file);
            pthread_mutex_unlock(&order_mutex);
        } else {
            atomic_fetch_add(&pending_count,1);
            sem_wait(&resource_sem);
            atomic_fetch_sub(&pending_count,1);
            wait_us=monotonic_us()-start;
            if (atomic_load(&stop_flag)) {
                usleep(10000);
                sem_post(&resource_sem);
                pthread_mutex_lock(&stats_mutex);
                stats[id].aquisicoes++;
                stats[id].espera_total_us+=wait_us;
                if (wait_us>stats[id].espera_max_us) stats[id].espera_max_us=wait_us;
                pthread_mutex_unlock(&stats_mutex);
                break;
            }
        }

        update_wait(id,wait_us);
        usleep(10000);
        if (strategy_fifo) fifo_release();
        else sem_post(&resource_sem);
    }
    return NULL;
}

int main(int argc,char **argv) {
    char *strategy=NULL;
    int units=1,duration_s=10;
    thread_count=5;
    for (int i=1;i<argc;i++) {
        if (!strcmp(argv[i],"--estrategia") && i+1<argc) strategy=argv[++i];
        else if (!strcmp(argv[i],"--threads") && i+1<argc) thread_count=atoi(argv[++i]);
        else if (!strcmp(argv[i],"--unidades") && i+1<argc) units=atoi(argv[++i]);
        else if (!strcmp(argv[i],"--duracao") && i+1<argc) duration_s=atoi(argv[++i]);
    }
    if (!strategy) {
        fprintf(stderr,"Uso: %s --estrategia semaforo|fifo --threads N --unidades U --duracao s\n",argv[0]);
        return 1;
    }
    strategy_fifo=!strcmp(strategy,"fifo");
    sem_init(&resource_sem,0,units);
    units_available=units;
    atomic_init(&stop_flag,0);
    atomic_init(&pending_count,0);
    stats=calloc((size_t)thread_count,sizeof(ThreadStats));

    pthread_t *threads=malloc((size_t)thread_count*sizeof(pthread_t));
    for (int i=0;i<thread_count;i++) pthread_create(&threads[i],NULL,worker,(void *)(intptr_t)i);
    sleep((unsigned)duration_s);
    atomic_store(&stop_flag,1);

    if (strategy_fifo) {
        pthread_mutex_lock(&fifo_mutex);
        grant_waiters();
        pthread_mutex_unlock(&fifo_mutex);
    } else {
        for (int i=0;i<thread_count+units;i++) sem_post(&resource_sem);
    }
    for (int i=0;i<thread_count;i++) pthread_join(threads[i],NULL);

    FILE *tf=fopen("resultados/threads.csv","w");
    if (!tf) tf=fopen("threads.csv","w");
    fprintf(tf,"thread,solicitacoes,aquisicoes,espera_media_ms,espera_max_ms\n");
    uint64_t total_acq=0;
    for (int i=0;i<thread_count;i++) {
        double media=stats[i].aquisicoes ?
            (double)stats[i].espera_total_us/stats[i].aquisicoes/1000.0 : 0.0;
        fprintf(tf,"%d,%llu,%llu,%.3f,%.3f\n",i+1,
                (unsigned long long)stats[i].solicitacoes,
                (unsigned long long)stats[i].aquisicoes,
                media,(double)stats[i].espera_max_us/1000.0);
        total_acq+=stats[i].aquisicoes;
    }
    fclose(tf);

    FILE *rf=fopen("resultados/resumo_b.csv","a");
    if (!rf) rf=fopen("resumo_b.csv","a");
    FILE *check=fopen("resultados/resumo_b.csv","r");
    if (check) {
        fseek(check,0,SEEK_END);
        if (ftell(check)==0) {
            fprintf(rf,"estrategia,threads,unidades,duracao_s,pendentes,vazao\n");
        }
        fclose(check);
    }
    fprintf(rf,"%s,%d,%d,%d,%d,%.3f\n",strategy,thread_count,units,duration_s,
            atomic_load(&pending_count),(double)total_acq/duration_s);
    fclose(rf);

    sem_destroy(&resource_sem);
    if (order_file) fclose(order_file);
    free(threads);free(stats);
    return 0;
}
