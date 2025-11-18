#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <unistd.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
#endif

#include "../include/protocol.h"

#ifdef _WIN32
static WSADATA wsaData;
#endif

void cleanup(SOCKET server_socket) {
    #ifdef _WIN32
        closesocket(server_socket);
        WSACleanup();
    #else
        close(server_socket);
    #endif
}

char* process_request(const char* request) {
    static char response[BUFFER_SIZE];
    
    printf("Server received: %s\n", request);
    
    if (strcmp(request, CMD_PING) == 0) {
        strcpy(response, RSP_PONG);
    }
    else if (strcmp(request, CMD_GET_STATUS) == 0) {
        strcpy(response, RSP_STATUS_OK);
    }
    else if (strcmp(request, CMD_GET_TEMP) == 0) {
        // Simulate temperature reading
        float temp = 20.0 + ((float)rand() / RAND_MAX) * 10.0;
        snprintf(response, sizeof(response), "%s%.1f", RSP_TEMP_PREFIX, temp);
    }
    else if (strncmp(request, CMD_SET_VALUE, strlen(CMD_SET_VALUE)) == 0) {
        printf("Setting value: %s\n", request + strlen(CMD_SET_VALUE));
        strcpy(response, RSP_ACK);
    }
    else {
        strcpy(response, RSP_ERROR);
    }
    
    return response;
}

int send_message(int sockfd, const char* message) {
    char buffer[BUFFER_SIZE];
    snprintf(buffer, sizeof(buffer), "%s\n", message);
    int bytes_sent = send(sockfd, buffer, strlen(buffer), 0);
    
    if (bytes_sent > 0) {
        printf("Server sent: %s", buffer);
    }
    
    return bytes_sent;
}

int receive_message(int sockfd, char* buffer, size_t buffer_size) {
    memset(buffer, 0, buffer_size);
    int bytes_received = recv(sockfd, buffer, buffer_size - 1, 0);
    
    if (bytes_received > 0) {
        // Remove newline characters
        buffer[bytes_received] = '\0';
        char* newline = strchr(buffer, '\n');
        if (newline) *newline = '\0';
        newline = strchr(buffer, '\r');
        if (newline) *newline = '\0';
    }
    
    return bytes_received;
}

void setup_tcp_server(void) {
    #ifdef _WIN32
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            fprintf(stderr, "WSAStartup failed\n");
            exit(1);
        }
    #endif

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        fprintf(stderr, "Socket creation failed\n");
        cleanup(server_socket);
        exit(1);
    }

    // Set socket options
    int opt = 1;
    #ifdef _WIN32
        setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    #else
        setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    #endif

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(atoi(PORT));

    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "Bind failed\n");
        cleanup(server_socket);
        exit(1);
    }

    if (listen(server_socket, 5) == SOCKET_ERROR) {
        fprintf(stderr, "Listen failed\n");
        cleanup(server_socket);
        exit(1);
    }

    printf("TCP Server listening on port %s\n", PORT);
    printf("Commands available: PING, GET_STATUS, GET_TEMP, SET_VALUE:<value>\n");

    while (1) {
        struct sockaddr_in client_addr;
        #ifdef _WIN32
            int client_addr_len = sizeof(client_addr);
        #else
            socklen_t client_addr_len = sizeof(client_addr);
        #endif

        SOCKET client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_addr_len);
        if (client_socket == INVALID_SOCKET) {
            fprintf(stderr, "Accept failed\n");
            continue;
        }

        printf("Client connected: %s:%d\n", 
               inet_ntoa(client_addr.sin_addr), 
               ntohs(client_addr.sin_port));

        char buffer[BUFFER_SIZE];
        int bytes_received;

        while ((bytes_received = receive_message(client_socket, buffer, sizeof(buffer))) > 0) {
            char* response = process_request(buffer);
            if (send_message(client_socket, response) <= 0) {
                break;
            }
        }

        if (bytes_received == 0) {
            printf("Client disconnected\n");
        } else {
            fprintf(stderr, "Receive error\n");
        }

        #ifdef _WIN32
            closesocket(client_socket);
        #else
            close(client_socket);
        #endif
    }

    cleanup(server_socket);
}

int main() {
    srand((unsigned int)time(NULL));
    setup_tcp_server();
    return 0;
}