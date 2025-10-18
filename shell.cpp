#include <iostream>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <vector>
#include <string>
#include <fcntl.h>
#include <unistd.h>

#include "Tokenizer.h"

// all the basic colours for a shell prompt
#define RED     "\033[1;31m"
#define GREEN	"\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE	"\033[1;34m"
#define WHITE	"\033[1;37m"
#define NC      "\033[0m"

using namespace std;

int main () {
    char buf[999];
    string cwd = getcwd(buf, sizeof(buf));
    string prevwd = "";
    vector<int> bgs;
    for (;;) {
        // need date/time, username, and absolute path to current dir
        time_t timestamp;
        time(&timestamp);
        string time = ctime(&timestamp);

        cout << YELLOW << time.substr(0, time.length() - 1) << " " << getenv("USER") << ":" << cwd << "$" << NC << " ";

        for(size_t i = 0; i < bgs.size(); i++){
            if(waitpid(bgs[i], 0, WNOHANG) == bgs[i]){
                bgs.erase(bgs.begin() + i);
                i--;
            }
        }
        
        // get user inputted command
        string input;
        getline(cin, input);

        if (input == "exit") {  // print exit message and break out of infinite loop
            cout << RED << "Now exiting shell..." << endl << "Goodbye" << NC << endl;
            break;
        }

        // get tokenized commands from user input
        Tokenizer tknr(input);
        if (tknr.hasError()) {  // continue to next prompt if input had an error
            continue;
        }

        // // print out every command token-by-token on individual lines
        // // prints to cerr to avoid influencing autograder
        // for (auto cmd : tknr.commands) {
        //     for (auto str : cmd->args) {
        //         cerr << "|" << str << "| ";
        //     }
        //     if (cmd->hasInput()) {
        //         cerr << "in< " << cmd->in_file << " ";
        //     }
        //     if (cmd->hasOutput()) {
        //         cerr << "out> " << cmd->out_file << " ";
        //     }
        //     cerr << endl;
        // }

        // // i think i can lowk safely delete this after implementations -------------------------------------------
        // if(tknr.commands.at(0)->hasInput()){
        //     cout << "trueIn" << endl;
        // }
        // if(tknr.commands.at(0)->hasOutput()){
        //     cout << "trueOut" << endl;
        // }

        if(tknr.commands.at(0)->args[0] == "cd"){
            string directory = tknr.commands.at(0)->args[1];
            if(directory == "-"){
                chdir(prevwd.c_str());
            }
            else{
                chdir(directory.c_str());
            }
            prevwd = cwd;
            cwd = getcwd(buf, sizeof(buf));
            continue;
        }

        // fork to create child
        pid_t pid = fork();
        if (pid < 0) {  // error check
            perror("fork");
            exit(2);
        }

        if (pid == 0) {  // if child, exec to run command
            // run single commands with no arguments
            // char* args[] = {(char*) tknr.commands.at(0)->args.at(0).c_str(), nullptr};

            size_t arraysize = 999;
            // size_t place = 0;
            char** args = new char*[arraysize];

            for(size_t j = 0; j < tknr.commands.size(); j++){

                // there are more commands
                if(j < tknr.commands.size() - 1){
                    int fd[2];
                    if(pipe(fd) < 0){
                        perror("pipe");
                        exit(2);
                    }

                    pid_t pid = fork();
                    if (pid < 0){
                        perror("fork");
                        exit(2);
                    }
                    
                    // child
                    if(pid == 0){
                        //execute first command and send output to pipe
                        if(dup2(fd[1], 1) < 0){
                            perror("stdout dup2");
                            exit(2);
                        }
                        close(fd[0]);

                        if(tknr.commands.at(j)->hasOutput()){
                            string filename = tknr.commands.at(j)->out_file;
                            int file = open(filename.c_str(), O_WRONLY|O_CREAT|O_TRUNC, S_IWUSR|S_IRUSR);
                            if(file < 0){
                                perror("open output file");
                                exit(2);
                            }
                            if(dup2(file, 1) < 0){
                                perror("stdout dup2");
                                exit(2);
                            }
                            close(file);
                        }

                        if(tknr.commands.at(j)->hasInput()){
                            string filename = tknr.commands.at(j)->in_file;
                            int file = open(filename.c_str(), O_RDONLY, S_IWUSR|S_IRUSR);
                            if(file < 0){
                                perror("open input file");
                                exit(2);
                            }
                            if(dup2(file, 0) < 0){
                                perror("stdin dup2");
                                exit(2);
                            }
                            close(file);
                        }

                        for(size_t i = 0; i < tknr.commands.at(j)->args.size(); i++){
                            args[i] = (char*) tknr.commands.at(j)->args.at(i).c_str();
                        }
                        args[tknr.commands.at(j)->args.size()] = nullptr;

                        if (execvp(args[0], args) < 0) {  // error check
                            perror("execvp");
                            exit(2);
                        }

                    } // parent
                    else {
                        if(!tknr.commands.at(0)->isBackground()){
                            int status = 0;
                            waitpid(pid, &status, 0);
                            if (status > 1) {
                                exit(status);
                            }
                        }
                        
                        if(dup2(fd[0], 0) < 0){
                            perror("stdin dup2");
                            exit(2);
                        }
                        close(fd[1]);
                    }
                }
                else{

                    if(tknr.commands.at(j)->hasOutput()){
                        string filename = tknr.commands.at(j)->out_file;
                        int file = open(filename.c_str(), O_WRONLY|O_CREAT|O_TRUNC, S_IWUSR|S_IRUSR);
                        if(file < 0){
                            perror("open output file");
                            exit(2);
                        }
                        if(dup2(file, 1) < 0){
                            perror("stdout dup2");
                            exit(2);
                        }
                        close(file);
                    }

                    if(tknr.commands.at(j)->hasInput()){
                        string filename = tknr.commands.at(j)->in_file;
                        int file = open(filename.c_str(), O_RDONLY, S_IWUSR|S_IRUSR);
                        if(file < 0){
                            perror("open input file");
                            exit(2);
                        }
                        if(dup2(file, 0) < 0){
                            perror("stdin dup2");
                            exit(2);
                        }
                        close(file);
                    }

                    for(size_t i = 0; i < tknr.commands.at(j)->args.size(); i++){
                        args[i] = (char*) tknr.commands.at(j)->args.at(i).c_str();
                        // place++;
                    }
                    args[tknr.commands.at(j)->args.size()] = nullptr;
                }
            }

            if (execvp(args[0], args) < 0) {  // error check
                perror("execvp");
                exit(2);
            }

            delete[] args;
            args = nullptr;
        }
        else {  // if parent, wait for child to finish
            if(tknr.commands.at(0)->isBackground()){
                bgs.push_back(pid);
            }
            else{
                int status = 0;
                waitpid(pid, &status, 0);
                if (status > 1) {  // exit if child didn't exec properly
                    exit(status);
                }
            }
        }
    }
}
