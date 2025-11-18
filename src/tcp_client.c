#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <unistd.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
#endif

#include "../include/protocol.h"

#ifdef _WIN32
static WSADATA wsaData;
#endif

void cleanup(SOCKET sockfd) {
    #ifdef _WIN32
        closesocket(sockfd);
        WSACleanup();
    #else
        close(sockfd);
    #endif
}

int send_message(int sockfd, const char* message) {
    char buffer[BUFFER_SIZE];
    snprintf(buffer, sizeof(buffer), "%s\n", message);
    int bytes_sent = send(sockfd, buffer, strlen(buffer), 0);
    
    if (bytes_sent > 0) {
        printf("Client sent: %s", buffer);
    }
    
    return bytes_sent;
}

int receive_message(int sockfd, char* buffer, size_t buffer_size) {
    memset(buffer, 0, buffer_size);
    
    #ifdef _WIN32
        // Set timeout
        DWORD timeout = TIMEOUT_SECONDS * 1000;
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));
    #else
        struct timeval timeout;
        timeout.tv_sec = TIMEOUT_SECONDS;
        timeout.tv_usec = 0;
        setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    #endif

    int bytes_received = recv(sockfd, buffer, buffer_size - 1, 0);
    
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        char* newline = strchr(buffer, '\n');
        if (newline) *newline = '\0';
        newline = strchr(buffer, '\r');
        if (newline) *newline = '\0';
        printf("Client received: %s\n", buffer);
    } else if (bytes_received == 0) {
        printf("Server disconnected\n");
    } else {
        printf("Receive timeout or error\n");
    }
    
    return bytes_received;
}

SOCKET connect_to_server(const char* hostname) {
    #ifdef _WIN32
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            fprintf(stderr, "WSAStartup failed\n");
            return INVALID_SOCKET;
        }
    #endif

    SOCKET sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == INVALID_SOCKET) {
        fprintf(stderr, "Socket creation failed\n");
        return INVALID_SOCKET;
    }

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(atoi(PORT));
    
    if (inet_pton(AF_INET, hostname, &server_addr.sin_addr) <= 0) {
        // Try to resolve hostname
        struct hostent* he = gethostbyname(hostname);
        if (he == NULL) {
            fprintf(stderr, "Invalid address/Address not supported\n");
            cleanup(sockfd);
            return INVALID_SOCKET;
        }
        memcpy(&server_addr.sin_addr, he->h_addr_list[0], he->h_length);
    }

    printf("Connecting to server %s:%s...\n", hostname, PORT);
    
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "Connection failed\n");
        cleanup(sockfd);
        return INVALID_SOCKET;
    }

    printf("Connected to server successfully!\n");
    return sockfd;
}

void test_commands(SOCKET sockfd) {
    const char* test_commands[] = {
        CMD_PING,
        CMD_GET_STATUS,
        CMD_GET_TEMP,
        "SET_VALUE:100",
        "INVALID_COMMAND",
        NULL
    };

    char buffer[BUFFER_SIZE];
    
    for (int i = 0; test_commands[i] != NULL; i++) {
        printf("\n--- Testing: %s ---\n", test_commands[i]);
        
        if (send_message(sockfd, test_commands[i]) <= 0) {
            printf("Send failed\n");
            break;
        }
        
        if (receive_message(sockfd, buffer, sizeof(buffer)) <= 0) {
            printf("No response received\n");
            break;
        }
        
        #ifdef _WIN32
            Sleep(1000);
        #else
            sleep(1);
        #endif
    }
}

void interactive_mode(SOCKET sockfd) {
    char buffer[BUFFER_SIZE];
    char input[BUFFER_SIZE];
    
    printf("\n=== Interactive Mode ===\n");
    printf("Enter commands (type 'quit' to exit):\n");
    
    while (1) {
        printf("> ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        // Remove newline
        input[strcspn(input, "\n")] = 0;
        
        if (strcmp(input, "quit") == 0) {
            break;
        }
        
        if (strlen(input) == 0) {
            continue;
        }
        
        if (send_message(sockfd, input) <= 0) {
            printf("Send failed\n");
            break;
        }
        
        if (receive_message(sockfd, buffer, sizeof(buffer)) <= 0) {
            printf("No response received\n");
            break;
        }
    }
}

int main(int argc, char* argv[]) {
    const char* hostname = "127.0.0.1"; // default to localhost
    
    if (argc > 1) {
        hostname = argv[1];
    }

    SOCKET sockfd = connect_to_server(hostname);
    if (sockfd == INVALID_SOCKET) {
        return 1;
    }

    // Run automated tests first
    test_commands(sockfd);
    
    // Then enter interactive mode
    interactive_mode(sockfd);

    printf("Closing connection...\n");
    cleanup(sockfd);
    return 0;
}