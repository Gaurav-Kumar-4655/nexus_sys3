#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>

#define BUFLEN 1024
#define FLAG_LEN 3

int main(int argc, char *argv[]) {

    /*if (argc < 2) {
        fprintf(stderr, "Usage: %s <port_prefix>\n", argv[0]);
        return 1;
    }
*/
    int sockfd;
    struct sockaddr_in addr;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(1);
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;   // send to local machine

    char bm_name[128];
    snprintf(bm_name, sizeof(bm_name), "%s_bm.txt", argv[1]);

    while (1) {

        FILE *fp = fopen(bm_name, "r+");
        if (!fp) {
            usleep(200000);
            continue;
        }

        // Read file flag
        char flag[FLAG_LEN + 1] = {0};
        fread(flag, 1, FLAG_LEN, fp);

        if (strcmp(flag, "AFR") != 0) {
            fclose(fp);
            usleep(200000);
            continue;
        }

        // Read op flag (REQ/RES) 
        //char op[FLAG_LEN + 1] = {0};
        //fread(op, 1, FLAG_LEN, fp);

        //int sender = 0;
        int receiver = 0;
        //fread(&sender, sizeof(int), 1, fp);
        fseek(fp, 10, SEEK_SET);
        fread(&receiver, sizeof(int), 1, fp);

        // Set receiver port 
        addr.sin_port = htons(receiver);

        // Read payload 
        char msg[BUFLEN];
        fseek(fp, 3, SEEK_SET);
        int len = fread(msg, 1, BUFLEN, fp);

        // Mark bm as ETY 
        rewind(fp);
        fwrite("ETY", 1, 3, fp);
        fflush(fp);
        fclose(fp);

        // Send UDP packet
        sendto(sockfd, msg, len, 0, (struct sockaddr *)&addr, sizeof(addr));
    }

    close(sockfd);
    return 0;
}
    
