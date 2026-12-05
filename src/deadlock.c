#define _DEFAULT_SOURCE
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    char id[32];
    char resources[3][32];
    int resource_count;
    int usage_ms;
} Task;

typedef struct {
    char name[32];
    sem_t semaphore;
} Resource;

typedef struct {
    char task_id[32];
    char held[3][32];
    int held_count;
    char waiting[32];
} TableEntry;

static Resource *resources;
static int resource_count;
static TableEntry *table;
static pthread_mutex_t table_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t event_mutex = PTHREAD_MUTEX_INITIALIZER;
static FILE *event_file;
static struct timespec start_time;
static int completed;
static pthread_barrier_t barrier;
static bool use_barrier;

static long elapsed_ms(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long)((now.tv_sec-start_time.tv_sec)*1000 +
                  (now.tv_nsec-start_time.tv_nsec)/1000000);
}

static void trim(char *s) {
    s[strcspn(s, "\r\n")] = '\0';
}

static void record_event(const char *task, const char *event, const char *resource) {
    pthread_mutex_lock(&event_mutex);
    fprintf(event_file, "%ld,%s,%s,%s\n", elapsed_ms(), task, event, resource);
    fflush(event_file);
    pthread_mutex_unlock(&event_mutex);
}

static int find_resource(const char *name) {
    for (int i=0;i<resource_count;i++)
        if (strcmp(resources[i].name,name)==0) return i;
    return -1;
}

static int compare_names(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

static void update_table(const char *task, const char *held, bool add_held,
                         const char *waiting) {
    pthread_mutex_lock(&table_mutex);
    TableEntry *entry = NULL;
    for (int i=0;i<resource_count+64;i++) {
        if (table[i].task_id[0]=='\0') break;
        if (strcmp(table[i].task_id,task)==0) { entry=&table[i]; break; }
    }
    if (!entry) {
        for (int i=0;i<resource_count+64;i++) {
            if (table[i].task_id[0]=='\0') { entry=&table[i]; strcpy(entry->task_id,task); break; }
        }
    }
    entry->waiting[0]='\0';
    if (held && add_held) strcpy(entry->held[entry->held_count++],held);
    if (waiting) strcpy(entry->waiting,waiting);
    pthread_mutex_unlock(&table_mutex);
}

static void remove_held(const char *task, const char *held) {
    pthread_mutex_lock(&table_mutex);
    for (int i=0;i<resource_count+64;i++) {
        if (strcmp(table[i].task_id,task)==0) {
            for (int j=0;j<table[i].held_count;j++) {
                if (strcmp(table[i].held[j],held)==0) {
                    memmove(&table[i].held[j], &table[i].held[j+1],
                            (table[i].held_count-j-1)*sizeof(table[i].held[0]));
                    table[i].held_count--;
                    break;
                }
            }
            break;
        }
    }
    pthread_mutex_unlock(&table_mutex);
}

static void *task_thread(void *arg) {
    Task *task=(Task *)arg;
    char order[3][32];
    memcpy(order,task->resources,task->resource_count*sizeof(order[0]));
    /* ordem alfabética aplicada em main para a estratégia global */

    for (int i=0;i<task->resource_count;i++) {
        int ri=find_resource(order[i]);
        record_event(task->id,"solicitou",order[i]);
        update_table(task->id,NULL,false,order[i]);
        sem_wait(&resources[ri].semaphore);
        update_table(task->id,order[i],true,NULL);
        record_event(task->id,"adquiriu",order[i]);
        if (use_barrier && i==0) {
            pthread_barrier_wait(&barrier);
        }
    }

    usleep((useconds_t)task->usage_ms*1000);

    for (int i=task->resource_count-1;i>=0;i--) {
        int ri=find_resource(order[i]);
        remove_held(task->id,order[i]);
        record_event(task->id,"liberou",order[i]);
        sem_post(&resources[ri].semaphore);
    }
    __sync_fetch_and_add(&completed,1);
    return NULL;
}

static int load_resources(const char *path) {
    FILE *f=fopen(path,"r");
    if (!f) { perror(path); return -1; }
    char line[512];
    fgets(line,sizeof(line),f);
    int n=0;
    Resource tmp[128];
    int units_tmp[128];
    while (fgets(line,sizeof(line),f)) {
        trim(line);
        char *comma=strchr(line,',');
        if (!comma) continue;
        *comma='\0';
        int units=atoi(comma+1);
        snprintf(tmp[n].name,sizeof(tmp[n].name),"%s",line);
        units_tmp[n]=units;
        n++;
    }
    fclose(f);
    resources=malloc((size_t)n*sizeof(Resource));
    for (int i=0;i<n;i++) {
        strcpy(resources[i].name,tmp[i].name);
        sem_init(&resources[i].semaphore,0,(unsigned)units_tmp[i]);
    }
    resource_count=n;
    return n;
}

static int load_tasks(const char *path, Task **tasks_out) {
    FILE *f=fopen(path,"r");
    if (!f) { perror(path); return -1; }
    char line[512];
    fgets(line,sizeof(line),f);
    Task *tasks=calloc(128,sizeof(Task));
    int n=0;
    while (fgets(line,sizeof(line),f)) {
        trim(line);
        char *p=strchr(line,',');
        if (!p) continue;
        *p='\0';
        snprintf(tasks[n].id,sizeof(tasks[n].id),"%s",line);
        char *q=strchr(p+1,',');
        if (!q) continue;
        *q='\0';
        char *list=p+1;
        tasks[n].resource_count=0;
        char *token=strtok(list,";");
        while (token && tasks[n].resource_count<3) {
            strncpy(tasks[n].resources[tasks[n].resource_count++],token,31);
            token=strtok(NULL,";");
        }
        tasks[n].usage_ms=atoi(q+1);
        n++;
    }
    fclose(f);
    *tasks_out=tasks;
    return n;
}

static void print_table(void) {
    for (int i=0;i<resource_count+64;i++) {
        if (table[i].task_id[0]=='\0') break;
        printf("%s possui",table[i].task_id);
        if (table[i].held_count==0) printf(" nenhum recurso");
        for (int j=0;j<table[i].held_count;j++)
            printf("%s%s",j?", ":" ",table[i].held[j]);
        if (table[i].waiting[0])
            printf(" e aguarda %s",table[i].waiting);
        printf("\n");
    }
}

static void write_table_csv(void) {
    FILE *f=fopen("resultados/tabela_estado.csv","w");
    if (!f) f=fopen("tabela_estado.csv","w");
    if (!f) return;
    fprintf(f,"tarefa,possui,aguarda\n");
    for (int i=0;i<resource_count+64;i++) {
        if (table[i].task_id[0]=='\0') break;
        fprintf(f,"%s,",table[i].task_id);
        for (int j=0;j<table[i].held_count;j++)
            fprintf(f,"%s%s",j?";":"",table[i].held[j]);
        fprintf(f,",%s\n",table[i].waiting);
    }
    fclose(f);
}

int main(int argc,char **argv) {
    if (argc<4) {
        fprintf(stderr,"Uso: %s recursos.csv tarefas.csv --estrategia solicitacao|global [--barreira] [--timeout s]\n",argv[0]);
        return 1;
    }
    bool global=false;
    use_barrier=false;
    int timeout_s=5;
    for (int i=3;i<argc;i++) {
        if (strcmp(argv[i],"--estrategia")==0 && i+1<argc) {
            global=(strcmp(argv[++i],"global")==0);
        } else if (strcmp(argv[i],"--barreira")==0) use_barrier=true;
        else if (strcmp(argv[i],"--timeout")==0 && i+1<argc) timeout_s=atoi(argv[++i]);
    }
    if (load_resources(argv[1])<0) return 1;
    Task *tasks=NULL;
    int task_count=load_tasks(argv[2],&tasks);
    if (task_count<0) return 1;

    table=calloc((size_t)(resource_count+64),sizeof(TableEntry));
    event_file=fopen("resultados/eventos.csv","w");
    if (!event_file) event_file=fopen("eventos.csv","w");
    fprintf(event_file,"instante_ms,tarefa,evento,recurso\n");
    fflush(event_file);
    clock_gettime(CLOCK_MONOTONIC,&start_time);

    pthread_t *threads=malloc((size_t)task_count*sizeof(pthread_t));
    if (use_barrier) pthread_barrier_init(&barrier,NULL,(unsigned)task_count);

    for (int i=0;i<task_count;i++) {
        if (global) qsort(tasks[i].resources,tasks[i].resource_count,sizeof(tasks[i].resources[0]),compare_names);
        pthread_create(&threads[i],NULL,task_thread,&tasks[i]);
    }

    long deadline=(long)timeout_s*1000;
    while (elapsed_ms()<deadline && completed<task_count) {
        usleep(10000);
    }
    if (completed<task_count) {
        print_table();
        write_table_csv();
        for (int i=0;i<task_count;i++) pthread_cancel(threads[i]);
        fclose(event_file);
        for (int i=0;i<resource_count;i++) sem_destroy(&resources[i].semaphore);
        free(tasks);free(threads);free(resources);free(table);
        return 2;
    }
    for (int i=0;i<task_count;i++) pthread_join(threads[i],NULL);
    fclose(event_file);
    for (int i=0;i<resource_count;i++) sem_destroy(&resources[i].semaphore);
    if (use_barrier) pthread_barrier_destroy(&barrier);
    free(tasks);free(threads);free(resources);free(table);
    return 0;
}
