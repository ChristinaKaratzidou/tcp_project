#ifndef PROTOCOL_H
#define PROTOCOL_H

#define PORT "5000"
#define BUFFER_SIZE 1024
#define MAX_RETRIES 3
#define TIMEOUT_SECONDS 5

// Protocol commands and responses
#define CMD_PING "PING"
#define RSP_PONG "PONG"
#define CMD_GET_STATUS "GET_STATUS"
#define RSP_STATUS_OK "STATUS:OK"
#define CMD_GET_TEMP "GET_TEMP"
#define RSP_TEMP_PREFIX "TEMP:"
#define CMD_SET_VALUE "SET_VALUE:"
#define RSP_ACK "ACK"
#define RSP_ERROR "ERROR"

// Function prototypes
void setup_tcp_server(void);
void setup_tcp_client(void);
int send_message(int sockfd, const char* message);
int receive_message(int sockfd, char* buffer, size_t buffer_size);
char* process_request(const char* request);

#endif