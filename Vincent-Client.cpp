#include <iostream> 
#include <cstring> 
#include <fstream>
#include <string>
#include <unistd.h> 
#include <sys/socket.h> 
#include <netinet/in.h>
#include <arpa/inet.h>

bool sendstub(int clientSocket, char command[]) {
    
    int commandLength = strlen(command);
    ssize_t sent = send(clientSocket, command, strlen(command)+1, 0); 
    //Check if the message was sent properly
    if (sent == -1) {
      perror("send error!\n");
      close(clientSocket);
    }
    
    return true;
}

int main() {

    int clientSocket; 
    clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); 
    if (clientSocket == -1) { 
        std::cout << "Could not create client socket" << std::endl; 
        return 0;
    }

    sockaddr_in SvrAddr{};
    SvrAddr.sin_family = AF_INET; 
    SvrAddr.sin_addr.s_addr = INADDR_ANY;
    SvrAddr.sin_port = htons(5000);
    SvrAddr.sin_addr.s_addr = inet_addr("172.16.5.12");

    //Connect to the remote server
    if ((connect(clientSocket, (struct sockaddr *)&SvrAddr, sizeof(SvrAddr))) == -1) { 
        close(clientSocket);
        std::cout << "ERROR: Connection attempted failed" << std::endl; 
        perror("connect");
        return 0; 
    }

    while (true) {
        
        char command[200];
        std::cout << "";
        if (!std::cin.getline(command, sizeof(command))) {
            break;
        }

        if (!sendstub(clientSocket, command)) {
            break;
        }

        char reply[1024];
        ssize_t replySize = recv(clientSocket, reply, sizeof(reply) - 1, 0);
        if (replySize > 0) {
            reply[replySize] = '\0';
            std::cout << "" << reply << '\n';
        } else if (replySize == 0) {
            std::cout << "Server closed the connection\n";
        } else {
            perror("recv");
        }

        //Save the command to the file
        std::ofstream file("commands.txt", std::ios::app);
        if (!file) {
            perror("Could not open commands.txt");
        } else {
            file << command << '\n';
            file << reply << '\n';
        }

        //Put a space between after the first response is recieved
        std::cout << ""  << std::endl;

    }

    close(clientSocket);
    return 0;
}


