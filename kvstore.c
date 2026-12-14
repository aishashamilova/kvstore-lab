#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char key[65];
    char value[4097];
} Record;

static int find(Record *store, int count, const char *key){
    for ( int i = 0; i<count; i++){
        if (strcmp(store[i].key,key) == 0){
            return i;
        }
    }
    return -1;
}

static void sort_store(Record *store, int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = i+1; j < count; j++) {
            if (strcmp(store[i].key, store[j].key) > 0) {
                Record temp = store[i];
                store[i] = store[j];
                store[j] = temp;
            }
        }
    }
}

int main(int argc, char **argv){
    if (argc == 2 && strcmp(argv[1], "--help")==0){
        puts("kvstore --help");
        puts("kvstore run <commands>");
        return 0;
    }

    if (argc != 3 || strcmp(argv[1], "run") != 0) {
        fputs("invalid arguments\n", stderr);
        return 2;
    }

    FILE *file = fopen(argv[2], "r");

    if (file == NULL){
        fputs("cannot open command file\n", stderr);
        return 1;
    }

    Record *store = NULL;
    int count = 0;
    int capacity = 0;
    char line[16386];

    while (fgets(line,sizeof(line), file) != NULL){

        char command[16];
        char key[65];
        char value[4097];

        int arguments = sscanf(line, "%15s %64s %4096s", command, key, value);

        if (arguments < 1){
            continue;
        }

        int index = -1;

        if (arguments >= 2){
            index = find(store, count, key);
        }

        if (strcmp(command, "SET") == 0) {
            if (index == -1) {
                if (count == capacity) {
                    if (capacity == 0) {
                        capacity = 16;
                    }
                    else {
                        capacity = capacity * 2;
                    }
                    
                    Record *new_store = realloc(store, (size_t)capacity * sizeof(Record));
                    
                    if (new_store == NULL) {
                        free(store);
                        fclose(file);
                        return 1;
                    }
                    
                    store = new_store;
                }
                
                index = count;
                count = count + 1;
                strcpy(store[index].key, key);
            }
            strcpy(store[index].value, value);
        }

        else if (strcmp(command, "GET") == 0) {
            if (index == -1) {
                puts("NOT_FOUND");
            }
            else {
                printf("\"%s\"\n", store[index].value);
            }

        }
        
        else if (strcmp(command, "DELETE") == 0) {
            if (index != -1) {
                for (int i = index; i < count - 1; i++) {
                    store[i] = store[i + 1];
                }
                
                count = count - 1;
            }
        }
        else if (strcmp(command, "EXISTS") == 0) {
            if (index == -1){
                puts("false");
                
            }
            else {
                puts("true");
            }
        }
        else if (strcmp(command, "SIZE") == 0) {
            printf("%d\n", count);

        }
        else if (strcmp(command, "LIST") == 0) {
            sort_store(store,count);

            printf("LIST %d\n", count);

            for (int i = 0; i < count; i++){
                printf( "%s \"%s\"\n", store[i].key, store[i].value);
            }

        }
        else if (strcmp(command, "PREFIX")==0) {
            sort_store(store, count);

            int found_count = 0;

            for (int i = 0; i < count; i++){
                if (strncmp(store[i].key, key, strlen(key))==0) {
                    found_count++;
                }
            }

            printf("PREFIX %d\n", found_count);

            for (int i = 0; i<count;i++){
                if (strncmp(store[i].key, key, strlen(key)) == 0){
                    printf("%s \"%s\"\n", store[i].key, store[i].value);
                }
            }
        }


        else if (strcmp(command, "RANGE")==0){
            sort_store(store,count);

            int found_count = 0;

            for (int i = 0; i < count; i++){
                if (strcmp(store[i].key, key) >= 0 && strcmp(store[i].key, value) <= 0) {
                    found_count++;

                }
            }

            printf("RANGE %d\n", found_count);

            for (int i = 0; i < count; i++){
                if (strcmp(store[i].key,key) >= 0 && strcmp(store[i].key, value)<=0){
                    printf("%s \"%s\"\n", store[i].key,store[i].value);
                }
            }
        }

        else if (strcmp(command, "RENAME") == 0) {
            if (index != -1 && strcmp(key, value)!=0){
                int new_index = find(store,count,value);

                if (new_index == -1){
                    strcpy(store[index].key, value);
                }
                else {
                    strcpy(store[new_index].value, store[index].value);

                    for (int i = index; i < count -1; i++){
                        store[i] = store[i+1];
                    }
                    count = count - 1;
                }
            }
        }



    }

    free(store);
    fclose(file);
    return 0;

}