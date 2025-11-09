#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "resolver.c"

int main(void)
{
    int sockfd;
    struct sockaddr_in serv_addr, client_addr;
    unsigned char request_buffer[BUFFER_SIZE];
    unsigned char response_buffer[BUFFER_SIZE];
    socklen_t client_len = sizeof(client_addr);

    srand(time(NULL));

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(DNS_PORT);

    if (bind(sockfd, (const struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        perror("bind failed");
        fprintf(stderr, "Error: Failed to bind to port 53. Are you running as root (or with sudo)?\n");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("DNS server listening on port %d...\n", DNS_PORT);

    while (1)
    {
        memset(request_buffer, 0, BUFFER_SIZE);
        memset(response_buffer, 0, BUFFER_SIZE);

        ssize_t n = recvfrom(sockfd, request_buffer, BUFFER_SIZE, 0,
                             (struct sockaddr *)&client_addr, &client_len);
        if (n < 0)
        {
            perror("recvfrom failed");
            continue;
        }

        printf("\n--- Received Query from %s:%d ---\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        
        struct DNSHeader *req_header = (struct DNSHeader *)request_buffer;
        unsigned char *qname_ptr = request_buffer + sizeof(struct DNSHeader);

        char domain_name[256];
        int qname_len = parse_domain_name(qname_ptr, request_buffer, domain_name);

        struct DNSQuestionTail *qtail = (struct DNSQuestionTail *)(qname_ptr + qname_len);
        int question_section_len = qname_len + sizeof(struct DNSQuestionTail);

        uint16_t client_tx_id = ntohs(req_header->id);
        uint16_t client_flags = ntohs(req_header->flags);
        int rec_desired = (client_flags & 0x0100) ? 1 : 0; 

        if (ntohs(req_header->qdcount) != 1 || (client_flags & 0x8000))
        {
            fprintf(stderr, "Ignoring non-standard query.\n");
            continue;
        }

        printf("Resolving: %s (Type: %u, Class: %u)\n",
               domain_name, ntohs(qtail->qtype), ntohs(qtail->qclass));

        
        uint16_t server_tx_id = rand() & 0xFFFF;
        char *resolved_ip = resolve_dns(server_tx_id, domain_name, rec_desired);

        struct DNSHeader *resp_header = (struct DNSHeader *)response_buffer;
        unsigned char *resp_ptr = response_buffer + sizeof(struct DNSHeader);

        memcpy(resp_ptr, qname_ptr, question_section_len);
        resp_ptr += question_section_len;

        resp_header->id = htons(client_tx_id); 
        uint16_t resp_flags = 0x8000;          
        resp_flags |= (client_flags & 0x0100); 
        resp_flags |= 0x0080;                  

        resp_header->qdcount = htons(1);

        if (resolved_ip != NULL)
        {
            printf("Resolution success: %s\n", resolved_ip);
            resp_flags |= 0x0000;
            resp_header->ancount = htons(1);

            *resp_ptr++ = 0xC0;
            *resp_ptr++ = 0x0C;

            struct ResourceRecordTail *rr_tail = (struct ResourceRecordTail *)resp_ptr;
            rr_tail->type = htons(1);     
            rr_tail->class = htons(1);    
            rr_tail->ttl = htonl(60);     
            rr_tail->rdlength = htons(4); 
            resp_ptr += sizeof(struct ResourceRecordTail);

            inet_pton(AF_INET, resolved_ip, resp_ptr);
            resp_ptr += 4;

            free(resolved_ip);
        }
        else
        {
            printf("Resolution failed (NXDOMAIN)\n");
            resp_flags |= 0x0003;
            resp_header->ancount = htons(0);
        }

        resp_header->flags = htons(resp_flags);
        resp_header->nscount = 0;
        resp_header->arcount = 0;

        int response_size = resp_ptr - response_buffer;

        sendto(sockfd, response_buffer, response_size, 0,
               (const struct sockaddr *)&client_addr, client_len);
    }

    close(sockfd);
    return 0;
}