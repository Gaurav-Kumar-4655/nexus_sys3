#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX 1024

int main(int argc, char *argv[]) {
    int systemid, choice = 0;
    char message[MAX];
    char lines[MAX];
    FILE *fp;
    char f_name[50];
    int sender = atoi(argv[1]);
    
    sprintf(f_name, "%s_ub.txt",argv[1]);
    while (1) {
        printf("\nSelect Service :\n1) Send Message\n2) View Message\n3) Exit\n> ");
        scanf("%d", &choice);
        getchar(); // consume newline

        if (choice == 1) {
            // Reset buffers
            memset(lines, 0, sizeof(lines));

            printf("Whom to send (receiver id): ");
            scanf("%d", &systemid);
            getchar();

            printf("Type message (empty line to finish):\n");
            while (1) {
                fgets(message, sizeof(message), stdin);
                if (message[0] == '\n') break;
                strcat(lines, message);
            }
            
            fp = fopen(f_name, "w");
            if (!fp) {
                printf("Error opening %s_bu.txt: ", argv[1]);
                continue;
            }

            fwrite("ETY", 1, 3, fp);
            fwrite("URQ", 1, 3, fp);
            fwrite(&sender, sizeof(int), 1, fp);
            fwrite(&systemid, sizeof(int), 1, fp);
            fwrite(lines, 1, strlen(lines), fp);
            rewind(fp);
            fwrite("AFR", 1, 3, fp);
            fclose(fp);
            printf("\nMessage sent to %d!\n", systemid);
        }

        else if (choice == 2) {
            printf("\nReading message from %s_bu.txt...\n",argv[1]);
            sprintf(f_name, "%s_bu.txt",argv[1]);
            fp = fopen(f_name, "r+");
            if (!fp) {
                printf("Error opening %s_bu.txt: ", argv[1]);
                continue;
            }

            char flag[4] = {0};
            fread(flag, 1, 3, fp);

            if (strcmp(flag, "AFR") != 0) {
                printf("No new message. Flag = %s\n", flag);
                fclose(fp);
                continue;
            }

            printf("\n--- Incoming Message ---\n");

            // skip file_status, msg_type, s_port, r_port
            fseek(fp, 14, SEEK_SET);

            while (fgets(message, sizeof(message), fp)) {
                printf("%s", message);
            }

            printf("\n--- End ---\n");
            rewind(fp);
            fwrite("ETY", 1, 3, fp);
            fclose(fp);
            
            /*
            fp = fopen(f_name, "w");
            if (fp) {
                fwrite("ETY", 1, 3, fp);
                fclose(fp);
            }
            */
        }

        else if (choice == 3) {
            printf("Exiting UI...\n");
            break;
        }

        else {
            printf("Invalid choice!\n");
        }
    }

    return 0;
}
    
