#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <netdb.h>
#include <dlfcn.h>
#define MAX_QUEUE 10

using namespace std;

#define ROWS_SIZE 12

struct Row{
    int blackDots = 0;
    int whiteDots = 0;
    int place[4] = {0};
};

struct places{
    int place[4] ={0};
};

class Board{
    private:
    Row rows[ROWS_SIZE];
    int currentRow = 0;
    int answer[4] = {0};

    public:
    void print(){
        for(int i=ROWS_SIZE-1; i>=0; i--){
            int printedDots = 0;
            for(int j=0; j<rows[i].blackDots;j++){
                cout <<"b ";
                printedDots++;
            }
            for(int j=0;j<rows[i].whiteDots;j++){
                cout <<"w ";
                printedDots++;
            }
            for(int j=printedDots; j<4; j++){
                cout << "  ";

            }
            cout << i+1 << " ";
            if(i<9) cout<<" ";
            for(int j=0; j<4; j++){
                cout<< rows[i].place[j] << " ";
            }
            cout << endl;
        }
    }

    void setRow(struct places p){
        int visited[4] = {0};
        for(int i=0;i<4;i++){
            rows[currentRow].place[i]=p.place[i];
            if(p.place[i]==answer[i]){
                rows[currentRow].blackDots+=1;
                visited[i] = 1;
            }else{
                for(int j=0;j<4;j++){
                    if(p.place[i]==answer[j] && !visited[j]){
                        visited[j]=1;
                        rows[currentRow].whiteDots+=1;
                    }
                }
            }
        }
    }

    void setAnswer(){
        for(int j=0;j<4;j++){
            int randomNum = rand() % 6 + 1;
            answer[j] = randomNum;
        }
    }

    void increaseRow(){
        currentRow++;
    }

    bool win(){
        if(rows[currentRow].blackDots==4){
            return true;
        }else return false;
        
    }

    char getBlackDots(){
        return rows[currentRow].blackDots;
    }

    char getWhiteDots(){
        return rows[currentRow].whiteDots;
    }
};


int coder(){ //KODER aka mechanika gry
    char buffer[1024];
    memset(buffer, 0, 1024);
    gethostname(buffer, 1024); 
    struct addrinfo hints, *result = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
   hints.ai_flags = AI_PASSIVE;
    int err_code = getaddrinfo(NULL, "2137", &hints, &result);
    if (err_code != 0)
    {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err_code));
        return 1;
    }

    int sockfd = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (sockfd == -1)
    {
        fprintf(stderr, "socket: %s\n", strerror(errno));
        return 1;
    }

    int yes=1;

    if (setsockopt(sockfd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes) == -1) {
    perror("setsockopt");
    exit(1);
    }    

    if (bind(sockfd, result->ai_addr, result->ai_addrlen) == -1)
    {
        fprintf(stderr, "bind: %s\n", strerror(errno));
        return 1;
    }

    if (listen(sockfd, MAX_QUEUE) == -1)
    {
        fprintf(stderr, "listen: %s\n", strerror(errno));
        return 1;
    }

    struct sockaddr_storage caller_address;
    memset(&caller_address, 0, sizeof(caller_address));
    socklen_t addr_size = sizeof(caller_address);
    int caller_sockfd = accept(sockfd, (struct sockaddr*)&caller_address, &addr_size);
    if (caller_sockfd == -1)
    {
        fprintf(stderr, "accept: %s\n", strerror(errno));
        return 1;
    }

    Board game;
    game.setAnswer();
    game.print();

    char rightGuess[8];
    char receivedGuesses[4];
    struct places guessedPlaces;
    for(int i=0; i<ROWS_SIZE; i++){
        
        recv(caller_sockfd, receivedGuesses, 4, 0);

        cout << "\nROUND " << i+1 << endl;
        for(int j=0;j<4;j++){
            guessedPlaces.place[j] = receivedGuesses[j];
        }

        game.setRow(guessedPlaces);
        game.print();

        if(game.win()){
            cout << "\nGAME END\n";
            break;
        }
        sleep(1);
        rightGuess[0] = game.getBlackDots(); //black dots
        rightGuess[1] = game.getWhiteDots(); //white dots
        game.increaseRow();
        send(caller_sockfd, rightGuess, 2, 0);  
    }
    
    freeaddrinfo(result);
    close(sockfd);
    close(caller_sockfd);
    return 0;
}

int main(){
    srand(time(0)-1);
    //void *handle = dlopen("./KMlib.so", RTLD_LAZY);
    //void *handle = dlopen("./mateuszlib.so", RTLD_LAZY);
    void *handle = dlopen("./patryklib.so", RTLD_LAZY);
    if (!handle) {
        std::cerr << "Error: " << dlerror() << std::endl;
        return 1;
    }

    int (*decoder)() = (int (*)())dlsym(handle, "decoder");
    if (!decoder) {
        std::cerr << "Error: " << dlerror() << std::endl;
        return 1;
    }

    pid_t cpid = fork();
    if (cpid == -1)
    {
        fprintf(stderr, "fork: %s\n", strerror(errno));
        return 1;
    }
    if (cpid == 0)
    {
        return coder();
    }
    
    return decoder();

    dlclose(handle);
}