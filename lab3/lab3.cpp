#include <stdio.h>
#include <string>
#include <iostream>
#include <unistd.h>
#include <wait.h>
#include <sstream>
#include <vector>


using namespace std;

void displayHelp(){
    cout << "\n----HELP----\n";
    cout << "Commands:\n";
    cout << "Help\n";
    cout << "Run program <params>\n";
    cout << "Bg program <params>\n";
    cout << "Exit\n\n";
}

std::vector<char*> stringToCharVector(const std::string& str) {
    std::vector<char*> result;
    std::istringstream stream(str);
    vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        tokens.push_back(token);
    }

    for(auto& str: tokens){
        result.push_back(&str[0]);
    }

    result.push_back(nullptr);

    return result;

}

void runProgram(string params){
    std::vector<char*> args = stringToCharVector(params);

    pid_t pid = fork();
    if (pid==0){
        execvp(args[0], args.data());
        perror("exec failed");
        exit(1);
    }else if(pid>0){
        waitpid(pid,nullptr,0);
    }else{
        perror("fork failed");
    }
}

void BgProgram(string params){
    std::vector<char*> args = stringToCharVector(params);
    pid_t pid = fork();
    if(pid==0){
        execvp(args[0],args.data());
        perror("exec failed");
        exit(1);
    }else if(pid>0){
        cout <<"Started in background, PID: "<<pid<<endl;

    }else{
        perror("fork failed");
    }
}

int main(){
    int work = 1;
    signal(SIGCHLD, SIG_IGN);
    while(work){
        cout << "Enter command: ";
        string line;
        cin >> line;
        if(!line.find("Help")|| !line.find("help")){
            displayHelp();
        }else if(!line.find("Pwd") || !line.find("pwd")){
            system("pwd");
            cout << "\n\n";
        }else if(!line.find("Run")||!line.find("run")){
            string program;
            cin >> program;
            if(program=="program"){
                string params;
                getline(cin, params);
                runProgram(params);
            }else cout << "Invalid command, use: Help\n";
            
        }else if(!line.find("Bg")||!line.find("bg")){
            string program;
            cin >> program;
            if(program=="program"){
                string params;
                getline(cin, params);
                BgProgram(params);
            }else cout << "Invalid command, use: Help\n";
            
        }else if(!line.find("Exit")||!line.find("exit")){
            work=0;
        }else cout << "Invalid command, use: Help\n";
            
    }
}