#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define AMOUNT_OF_NUMBERS 50

typedef struct Node{
    int data;
    struct Node* next;
}Node;

typedef struct Stack{
    Node* top;
    pthread_mutex_t lock;
    pthread_cond_t condition;
    int turn;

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
        pthread_mutex_lock(&stack->lock);
        while(stack->turn!=1){
            pthread_cond_wait(&stack->condition, &stack->lock);
        }

        push(stack,last_number);
        last_number+=2;
        stack->turn=2;
        pthread_cond_signal(&stack->condition);
        pthread_mutex_unlock(&stack->lock);
    }
    
    pthread_exit(NULL);
}

void* second_thread(void* args){
    Stack* stack = (Stack*)args;
    

    int last_number=1;
    for(int i=0;i<AMOUNT_OF_NUMBERS;i++){
        pthread_mutex_lock(&stack->lock);
        while(stack->turn!=2){
            pthread_cond_wait(&stack->condition, &stack->lock);
        }
        push(stack,last_number);
        last_number+=2;
        stack->turn=1;
        pthread_cond_signal(&stack->condition);
        pthread_mutex_unlock(&stack->lock);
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
    stack.turn=1;

    pthread_mutex_init(&stack.lock, NULL);
    pthread_cond_init(&stack.condition, NULL);

    pthread_t first, second;

    pthread_create(&first, NULL, first_thread, &stack);
    pthread_create(&second, NULL, second_thread, &stack);
    pthread_join(first, NULL);
    pthread_join(second, NULL);

    summary(&stack);

    pthread_mutex_destroy(&stack.lock);
    pthread_cond_destroy(&stack.condition);

    while(!isEmpty(&stack)){
        pop(&stack);
    }


    return 0;
}