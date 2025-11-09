#include <stdint.h>

#include <arpa/inet.h> 
#include <string.h>    

int parse_question_domain(unsigned char* question_start, unsigned char* dns_start, char* output)
{
    int out_pos = 0;
    unsigned char* p = question_start;
    int len = 0;

    while (*p != 0) {
        if ((*p & 0xC0) == 0xC0) { // Pointer
            p += 2;
            break; 
        } else {
            int label_len = *p++;
            len += (label_len + 1);
            memcpy(output + out_pos, p, label_len);
            out_pos += label_len;
            p += label_len;
            output[out_pos++] = '.';
        }
    }
    
    if (out_pos > 0) {
        output[out_pos - 1] = '\0'; 
    } else {
        output[0] = '\0';
    }

    return (p - question_start) + 1; 
}

char *resolve_dns(uint16_t tx_id, const char *domain_name, int rec_desired);
