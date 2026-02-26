#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>

#define AMOUNT_OF_NUMBERS 50

typedef struct Node{
    int data;
    struct Node* next;
}Node;

typedef struct Stack{
    Node* top;
    sem_t sem_t1, sem_t2;

}Stack;

int isEmpty(Stack* stack){
    return stack->top==NULL;
}

void push(Stack* stack, int value){
    Node* new_node= malloc(sizeof(Node));
    new_node->data=value;
    if(isEmpty(stack)){
        new_node->next=NULL;
        stack->top=new_node;
    }else{
        new_node->next=stack->top;
        stack->top=new_node;
    }
}

void pop(Stack* stack){
    if(!isEmpty(stack)){
        Node* new_node=stack->top;
        stack->top=stack->top->next;
        free(new_node);
    }
}

void* first_thread(void* args){
    Stack* stack = (Stack*)args;
    

    int last_number=0;
    for(int i=0;i<AMOUNT_OF_NUMBERS;i++){
    
        sem_wait(&stack->sem_t1);

        push(stack,last_number);
        last_number+=2;

        sem_post(&stack->sem_t2);
    }
    
    pthread_exit(NULL);
}

void* second_thread(void* args){
    Stack* stack = (Stack*)args;
    

    int last_number=1;
    for(int i=0;i<AMOUNT_OF_NUMBERS;i++){

        sem_wait(&stack->sem_t2);

        push(stack,last_number);
        last_number+=2;
        
        sem_post(&stack->sem_t1);
    }
    
    pthread_exit(NULL);
}

void summary(Stack* stack){
    //FILE* results = fopen("./results", "a");
    Node* currentNode = stack->top;

    int counted_elements=0;
    int correct_value= AMOUNT_OF_NUMBERS*2-1;
    int errors=0;
     while (currentNode != NULL) {
        counted_elements++;
        //fprintf(results, "%d ,", currentNode->data);
        printf("%d ,",currentNode->data);
        if(currentNode->data!=correct_value){
            errors++;
        }
        correct_value--;
        currentNode = currentNode->next; 
    }
    printf("\nCounted elements: %d",counted_elements);
    printf("\nErrors: %d\n",errors);


   //fclose(results);
}

int main(){
    Stack stack;
    stack.top=NULL;

    sem_init(&stack.sem_t1, 0, 1);
    sem_init(&stack.sem_t2, 0, 0);

    pthread_t first, second;

    pthread_create(&first, NULL, first_thread, &stack);
    pthread_create(&second, NULL, second_thread, &stack);
    pthread_join(first, NULL);
    pthread_join(second, NULL);

    summary(&stack);

    sem_destroy(&stack.sem_t1);
    sem_destroy(&stack.sem_t2);
    

    while(!isEmpty(&stack)){
        pop(&stack);
    }


    return 0;
}