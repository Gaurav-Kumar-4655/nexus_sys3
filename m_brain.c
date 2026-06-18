#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

#define FLAG_LEN 3
#define BUF_SIZE 1024

static size_t read_n(FILE *fp, void *buf, size_t n) {
    size_t got = 0;
    while (got < n) {
        size_t r = fread((char*)buf + got, 1, n - got, fp);
        if (r == 0) break;
        got += r;
    }
    return got;
}

int main(int argc, char *argv[])
{
    pid_t pid_ear, pid_mouth, pid_ui;
    const char *ear_prog = "./ear";
    const char *mouth_prog = "./mouth";
    const char *ui_prog = "./ui";
    
    char eb_name[128], ub_name[128], bm_name[128], bu_name[128];
    snprintf(eb_name, sizeof(eb_name), "%s_eb.txt", argv[1]);
    snprintf(ub_name, sizeof(ub_name), "%s_ub.txt", argv[1]);
    snprintf(bm_name, sizeof(bm_name), "%s_bm.txt", argv[1]);
    snprintf(bu_name, sizeof(bu_name), "%s_bu.txt", argv[1]);

    // create children pehle
    pid_ear = fork();
    if (pid_ear < 0) {
        perror("fork ear");
        return 1;
    }
    if (pid_ear == 0) {
        // ear
        char *const args[] = { (char *)ear_prog, argv[1], NULL };
        execv(ear_prog, args);
        perror("execv ear");
        return 1;
    }

    pid_mouth = fork();
    if (pid_mouth < 0) {
        perror("fork mouth");
        return 1;
    }
    if (pid_mouth == 0) {
        // mouth
        char *const args[] = { (char *)mouth_prog, NULL };
        execv(mouth_prog, args);
        perror("execv mouth");
        return 1;
    }

    pid_ui = fork();
    if (pid_ui < 0) {
        perror("fork ui");
        return 1;
    }
    if (pid_ui == 0) {
        // ui
        char *const args[] = { (char *)ui_prog, NULL };
        execv(ui_prog, args);
        perror("execv ui");
        return 1;
    }

    // parent process (brain)
    
    while (1) {
        FILE *eb_fp = fopen(eb_name, "r+");   // ear->brain file
        FILE *ub_fp = fopen(ub_name, "r+");   // user->brain file
        if (!eb_fp || !ub_fp) {
            if (eb_fp) fclose(eb_fp);
            if (ub_fp) fclose(ub_fp);
            // If files not created yet, sleep and retry
            sleep(20); 
            continue;
        }

        // 3 char flags at offset 0
        char eb_flag[FLAG_LEN + 1] = {0};
        char ub_flag[FLAG_LEN + 1] = {0};

        rewind(eb_fp);
        rewind(ub_fp);

        read_n(eb_fp, eb_flag, FLAG_LEN);
        read_n(ub_fp, ub_flag, FLAG_LEN);
        eb_flag[FLAG_LEN] = '\0';
        ub_flag[FLAG_LEN] = '\0';

        // If ear signalled AFR (mtlb content hai), handle ear->brain
        if (strcmp(eb_flag, "AFR") == 0) {
            // reopen for reading full content from start
            rewind(eb_fp);

            char op_flag[FLAG_LEN + 1] = {0};
            read_n(eb_fp, op_flag, FLAG_LEN);
            op_flag[FLAG_LEN] = '\0';

            if (strcmp(op_flag, "REQ") == 0) {
                /* Format of eb.txt:
                   0..2: op_flag "AFR"
                   3..5: msg_type "REQ"
                   6..9: sender (int)
                   10..13: receiver (int)
                   14..: finally payload hoga
                 */
                int sender = 0, receiver = 0;
                if (read_n(eb_fp, &sender, sizeof(int)) != sizeof(int) ||
                    read_n(eb_fp, &receiver, sizeof(int)) != sizeof(int)) {
                    fprintf(stderr, "eb.txt missing sender/receiver\n");
                } else {
                    // read payload into buffer until EOF
                    char buffer[BUF_SIZE];
                    size_t payload_len = 0;
                    int ch;
                    while ((ch = fgetc(eb_fp)) != EOF && payload_len < BUF_SIZE) {
                        buffer[payload_len++] = (char)ch;
                    }

                    // reverse payload
                    for (size_t a = 0, b = (payload_len ? payload_len - 1 : 0); a < b; ++a, --b) {
                        char tmp = buffer[a]; buffer[a] = buffer[b]; buffer[b] = tmp;
                    }

                    // write response to bm.txt 
                    FILE *bm_fp = fopen(bm_name, "w+");
                    if (!bm_fp) {
                        perror("open %s_bm.txt");
                    } else {
                        // write op_flag, msg_type, receiver, sender, payload 
                        char file_status[FLAG_LEN + 1] = "ETY";
                        fwrite(file_status, 1, FLAG_LEN, bm_fp);
                        // set msg_type to RES
                        char op_res[FLAG_LEN + 1] = "RES";
                        fwrite(op_res, 1, FLAG_LEN, bm_fp);
                        fwrite(&receiver, sizeof(int), 1, bm_fp);
                        fwrite(&sender, sizeof(int), 1, bm_fp);
                        if (payload_len > 0) fwrite(buffer, 1, payload_len, bm_fp);

                        // set file flag to AFR (answer ready) 
                        rewind(bm_fp);
                        char afr[FLAG_LEN + 1] = "AFR";
                        fwrite(afr, 1, FLAG_LEN, bm_fp);
                        fflush(bm_fp);
                        fclose(bm_fp);
                    }
                }
            } else if (strcmp(op_flag, "RES") == 0) {
                // ear wrote a RES: copy the payload from eb to bu and set FUL
                // skip op_flag and msg_type
                fseek(eb_fp, FLAG_LEN*2, SEEK_SET);
                // skip sender/receiver 
                fseek(eb_fp, sizeof(int)*2, SEEK_CUR);
                FILE *bu_fp = fopen(bu_name, "w+");
                if (!bu_fp) {
                    perror("open %s_bu.txt");
                } else {
                    // copy rest of eb_fp to bu_fp 
                    int ch;
                    while ((ch = fgetc(eb_fp)) != EOF) {
                        fputc(ch, bu_fp);
                    }
                    // set file status to AFR at start
                    rewind(bu_fp);
                    char afr[FLAG_LEN + 1] = "AFR";
                    fwrite(afr, 1, FLAG_LEN, bu_fp);
                    fflush(bu_fp);
                    fclose(bu_fp);
                }
            }

            // finished, mark eb as ETY
            rewind(eb_fp);
            char ety[FLAG_LEN + 1] = "ETY";
            fwrite(ety, 1, FLAG_LEN, eb_fp);
            fflush(eb_fp);
        }
        // If user buffer signalled AFR (UI to send)
        else if (strcmp(ub_flag, "AFR") == 0) {
            /* ub.txt layout:
               0..2: op_flag "AFR"
               3..5: msg_type "URQ"
               6..9: sender 
               10..13: receiver
               14..: finally message
            */
            rewind(ub_fp);
            // skip first 3 bytes (flag)
            fseek(ub_fp, FLAG_LEN, SEEK_SET);

            int receiver = 0;
            if (read_n(ub_fp, &receiver, sizeof(int)) != sizeof(int)) {
                fprintf(stderr, "ub.txt missing receiver\n");
            } else {
                // read message 
                char buffer[BUF_SIZE];
                size_t msg_len = 0;
                int ch;
                while ((ch = fgetc(ub_fp)) != EOF && msg_len < BUF_SIZE) {
                    buffer[msg_len++] = (char)ch;
                }

                // create bm.txt with REQ for ear/network
                FILE *bm_fp = fopen(bm_name, "w+");
                if (!bm_fp) {
                    perror("open bm.txt for REQ");
                } else {
                    char ety[FLAG_LEN + 1] = "ETY";
                    fwrite(ety, 1, FLAG_LEN, bm_fp);         // file status
                    char req[FLAG_LEN + 1] = "REQ";
                    fwrite(req, 1, FLAG_LEN, bm_fp);         // op flag
                    int port;
                    fread(&port, 1, 4, ub_fp);
                    fwrite(&port, 1, 4, bm_fp);
                    fread(&port, 1, 4, ub_fp);
                    fwrite(&port, 1, 4, bm_fp);
                    // write message payload
                    if (msg_len > 0) fwrite(buffer, 1, msg_len, bm_fp);
                    // mark AFR (answer ready hai) so ear can pick
                    rewind(bm_fp);
                    char afr[FLAG_LEN + 1] = "AFR";
                    fwrite(afr, 1, FLAG_LEN, bm_fp);
                    fflush(bm_fp);
                    fclose(bm_fp);
                }
            }

            // mark ub as ETY
            rewind(ub_fp);
            char ety[FLAG_LEN + 1] = "ETY";
            fwrite(ety, 1, FLAG_LEN, ub_fp);
            fflush(ub_fp);
        }

        fclose(eb_fp);
        fclose(ub_fp);

        
        sleep(20); 

        
        int status;
        pid_t w = waitpid(-1, &status, WNOHANG);
        if (w > 0) {
            
        }
    }

    wait(NULL); 
    return 0;
}
    
