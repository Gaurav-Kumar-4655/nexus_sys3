/* Problems : 
    open file and write ETY (make the mouth
    send data from REQ/RES in the buffer) that means it 
    will be excluding first 3 bytes;

    yahan par jo kuchh aaya hai buffer mein wo file mein write karna hai;
    ear ka kaam sirf message relay karne ka hai;
    
    
*/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <netinet/in.h>

#define BUFLEN 1024

int main(int argc, char *argv[]) {
    int sockfd, len, n, LISTENPORT=atoi(argv[1]);
    char buffer[BUFLEN];
    struct sockaddr_in receiverAddr, senderAddr;

    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("socket system call failed");
        exit(EXIT_FAILURE);
    }

    memset(&receiverAddr, 0, sizeof(receiverAddr));
    memset(&senderAddr, 0, sizeof(senderAddr));

    receiverAddr.sin_family = AF_INET;
    receiverAddr.sin_addr.s_addr = INADDR_ANY;
    receiverAddr.sin_port = htons(LISTENPORT);

    if (bind(sockfd, (const struct sockaddr *)&receiverAddr, sizeof(receiverAddr)) < 0) {
        perror("bind syscall failed");
        exit(EXIT_FAILURE);
    }

    len = sizeof(senderAddr);

    while (1) {
        n = recvfrom(sockfd, buffer, BUFLEN - 1, MSG_WAITALL, (struct sockaddr *)&senderAddr, &len);

        if (n <= 0) {
            perror("recvfrom failed");
            continue;
        }

        buffer[n] = '\0';

        /* 
           file format : 
           [0..2] = "AFR"
           [3..5] = "REQ/RES"
           [6..9] = sender(int)
           [10..13] = receiver(int)
           [14..] = payload
        */
        char eb_name[50];
        snprintf(eb_name, sizeof(eb_name), "%s_eb.txt", argv[1]);
        FILE *fp = fopen(eb_name, "w+");
        if (!fp) {
            perror("File open failed");
            continue;
        }
        fwrite("ETY", 1, 3, fp);
        fwrite(buffer, 1, n, fp);
        fwrite("AFR", 1, 3, fp);
        fflush(fp);
        fclose(fp);
    }

    close(sockfd);
    return 0;
}
