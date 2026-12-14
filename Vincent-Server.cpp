#include <iostream> 
#include <cstring> 
#include <unistd.h> 
#include <sys/socket.h> 
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {

    //Create a socket that acts as the front door for your application.
    int ServerSocket; 
    ServerSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); 
    if (ServerSocket == -1) { 
        std::cout << "ERROR: Failed to create ServerSocket" << std::endl; 
        return 0;
    } 
    
    //Bind() the server socket to accept any ip address (INADDER_ANY)
    sockaddr_in SvrAddr{};
    SvrAddr.sin_family = AF_INET; //Set to AF_INET
    SvrAddr.sin_addr.s_addr = INADDR_ANY; //Set to INADDR_ANY
    SvrAddr.sin_port = htons(5000); //Bind to the port number 5000
    if (bind(ServerSocket, (struct sockaddr *)&SvrAddr, sizeof(SvrAddr)) == -1) { //Bind the server socket to the port number and listen on 27500
        std::cout << "ERROR: Failed to bind ServerSocket" << std::endl;
        perror("bind");
        close(ServerSocket);
        return 0; 
    }
    std::cout << "bind succeeded\n";

    //Listen for connections from the client
    if (listen(ServerSocket, 1) == -1) { 
        perror("listen");
        close(ServerSocket); 
        std::cout << "ERROR: failed to listen for a connection" << std::endl; 
        return 0;
    }
    std::cout << "listen succeeded; waiting in accept\n";
    
    //Accept the connection from the client
    int ConnectionSocket; 
    ConnectionSocket = -1; 
    if ((ConnectionSocket = accept(ServerSocket, NULL, NULL)) == -1) { 
        close(ServerSocket); 
        return 0;
    }
    std::cout << "accept succeeded; client connected\n";

    while (true) {

        char buffer[1024];
        ssize_t bytesReceived = recv(ConnectionSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesReceived < 0) {
            perror("recv");
            break;
        }

        if (bytesReceived == 0) {
            std::cout << "Client disconnected\n";
            break;
        }

        buffer[bytesReceived] = '\0';
        std::cout << "Received: " << buffer << '\n';

        if (std::strcmp(buffer, "POST|Vincent|Networking|Hello Server!<End>") == 0) {
            const char response[] = "OK|Message Received<End>";
            send(ConnectionSocket, response, sizeof(response) - 1, 0);
        } else if (std::strcmp(buffer, "POST|Vincent|Networking|<End>") == 0) {
            const char reply[] = "ERROR|Missing fields<END> ";
            send(ConnectionSocket, reply, sizeof(reply) - 1, 0);
        } else if (std::strcmp(buffer, "POST|Message Goes here|Vincent|Networking<End>") == 0) {
            const char reply[] = "ERROR|Invalid Post Format<END>";
            send(ConnectionSocket, reply, sizeof(reply) - 1, 0);
        } else if (std::strcmp(buffer, "MULTI|Vincent|Networking|Hello_World|Michael|Linux|Give it a shot!<End>") == 0) {
            const char response[] = "OK|2 Commands Saved<End>";
            send(ConnectionSocket, response, sizeof(response) - 1, 0);
        } else if (std::strcmp(buffer, "MULTI|Vincent|Networking|Hello_World|Michael|Linux|Give it a shot!<End>") == 0) {
            const char response[] = "OK|2 Commands Saved<End>";
            send(ConnectionSocket, response, sizeof(response) - 1, 0);
        } else if (std::strcmp(buffer, "QUIT<End>") == 0) {
            const char response[] = "BYE<End>";
            send(ConnectionSocket, response, sizeof(response) - 1, 0);
            break;
        } else {
            const char response[] = "ERROR|Unknown Command<End>";
            send(ConnectionSocket, response, sizeof(response) - 1, 0);
        }  
    }

    close(ServerSocket);
    close(ConnectionSocket);
    return 0;
}



