void managerMenu(int connectionFD);
int loginManager(int connectionFD, int mngID, char *password);
void changeStatus(int connectionFD);
void assignLoanApplication(int connectionFD);
void readFeedBack(int connectionFD);
int changeMNGPassword(int connectionFD, int mngID);

char readBuffer[4096], writeBuffer[4096];   

void managerMenu(int connectionFD)
{
    struct Employee manager;
    int mngID, response = 0;
    char password[20];
    char newPassword[20];
    int choice;

label1:
    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "\nEnter Manager ID: ");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));

    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    mngID = atoi(readBuffer);

    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "Enter password: ");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));

    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    strcpy(password, readBuffer);


    // if(!sessionCheck(mngID))
    // {
    //     printf("Manager %d already logged in!\n", mngID);
    //     return;
    // }

    int loginResult = loginManager(connectionFD, mngID, password);
    if(loginResult == 1)
    {
        bzero(writeBuffer, sizeof(writeBuffer));
        bzero(readBuffer, sizeof(readBuffer));
        printf("Manager whose ID: %d logged In\n", mngID);
        strcpy(writeBuffer, "\nLogin Successfully^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));

        while(1)
        {
            bzero(writeBuffer, sizeof(writeBuffer));
            strcpy(writeBuffer, MNGMENU);
            write(connectionFD, writeBuffer, sizeof(writeBuffer));

            bzero(readBuffer, sizeof(readBuffer));
            read(connectionFD, readBuffer, sizeof(readBuffer));
            choice = atoi(readBuffer);

            printf("Manager entered: %d\n", choice);
            switch(choice)
            {
                case 1:
                    // Activate/Deactivate Customer Accounts
                    changeStatus(connectionFD);
                    break;
                case 2:
                    // Assign Loan Application Processes to Employees
                    assignLoanApplication(connectionFD);
                    break;
                case 3:
                    // Review Customer Feedback
                    readFeedBack(connectionFD);
                    break;
                case 4:
                    // Change Password
                    response = changeMNGPassword(connectionFD, mngID);
                    if(!response)
                    {
                        bzero(writeBuffer, sizeof(writeBuffer));
                        strcpy(writeBuffer, "Unable to change password\n^");
                        write(connectionFD, writeBuffer, sizeof(writeBuffer));
                        read(connectionFD, readBuffer, sizeof(readBuffer));
                    }   
                    else
                    {
                        bzero(writeBuffer, sizeof(writeBuffer));
                        bzero(readBuffer, sizeof(readBuffer));
                        strcpy(writeBuffer,"Password changed successfully. Please login again with the new password^");
                        write(connectionFD, writeBuffer, sizeof(writeBuffer));
                        read(connectionFD, readBuffer, sizeof(readBuffer));
                        // Release session lock and end session to force fresh login
                        logout(connectionFD, mngID);
                        return;
                    }
                    break;
                case 5:
                    // Logout
                    printf("Manager Logged out!\n");
                    logout(connectionFD, mngID);
                    return ;
                default:
                    printf("Invalid choice\n");
            }
        }
    }
    else if(loginResult == -1)
    {
        bzero(writeBuffer, sizeof(writeBuffer));
        bzero(readBuffer, sizeof(readBuffer));
        strcpy(writeBuffer, "\nAlready logged in from another terminal^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        return;
    }
    else
    {
        bzero(writeBuffer, sizeof(writeBuffer));
        bzero(readBuffer, sizeof(readBuffer));
        strcpy(writeBuffer, "\nInvalid ID or Password^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));  // Read acknowledgment
        
        // Show retry/exit menu
        bzero(writeBuffer, sizeof(writeBuffer));
        strcpy(writeBuffer, "1. Try Again\n2. Return to Login As menu\nEnter your choice: ");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        
        bzero(readBuffer, sizeof(readBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        int retryChoice = atoi(readBuffer);
        
        if(retryChoice == 1) {
            goto label1;
        } else {
            // Exit
            return;
        }
    }
}

// ==================== Login Manager ======================
int loginManager(int connectionFD, int mngID, char *password)
{
    struct Employee mng;
    int file = open(EMPPATH, O_RDWR | O_CREAT, 0644);

    if (file == -1) {
        printf("Error opening file!\n");
        return 0;
    }

    sema = initializeSemaphore(mngID);

    setupSignalHandlers();

    if (sem_trywait(sema) == -1) {
        printf("Manager %d is already logged in!\n", mngID);
        close(file);
        return -1;
    }

    lseek(file, 0, SEEK_SET);
    while(read(file, &mng, sizeof(mng)) != 0)
    {
        if (mng.empID == mngID && strcmp(mng.password, crypt(password, HASHKEY)) == 0 && mng.role == 0) {
            close(file);
            return 1;
        }
    }

    // sem_post(sema);

    snprintf(semName, 50, "/sem_%d", mngID);

    sem_t *sema = sem_open(semName, 0);
    if (sema != SEM_FAILED) {
        sem_post(sema);
        sem_close(sema); 
        sem_unlink(semName);    
    }


    close(file);
    return 0;
}

// ==================== Activate/Deactivate Customer Accounts ====================
void changeStatus(int connectionFD)
{
    printf("Entering changeStatus flow for Manager...\n");
    int file = open(CUSPATH, O_CREAT | O_RDWR, 0644);
    if(file == -1)
    {
        printf("Error opening customers file in changeStatus\n");
        bzero(writeBuffer, sizeof(writeBuffer));
        strcpy(writeBuffer, "Internal error. Try again later.^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        bzero(readBuffer, sizeof(readBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        return;
    }
    struct Customer cs;

    int accNo, choice;

    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "Enter Account Number: ");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));

    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    accNo = atoi(readBuffer);
    printf("Manager provided account number for changeStatus: %d\n", accNo);

    // Find the most recent (last) record for this account
    printf("changeStatus: scanning customers file for acc=%d...\n", accNo);
    off_t lastOffset = -1;
    struct Customer latest;

    // Determine number of records safely using file size
    off_t fileSize = lseek(file, 0, SEEK_END);
    if (fileSize < 0) fileSize = 0;
    if (fileSize % (off_t)sizeof(struct Customer) != 0) {
        printf("changeStatus: WARNING customers file size (%ld) not multiple of record size (%zu)\n", (long)fileSize, sizeof(struct Customer));
    }
    size_t totalRecords = (size_t)(fileSize / (off_t)sizeof(struct Customer));
    lseek(file, 0, SEEK_SET);

    for (size_t i = 0; i < totalRecords; i++) {
        off_t currentOffset = (off_t)i * (off_t)sizeof(struct Customer);
        lseek(file, currentOffset, SEEK_SET);
        ssize_t rb = read(file, &cs, sizeof(cs));
        if (rb != sizeof(cs)) {
            printf("changeStatus: short read at record %zu (rb=%zd)\n", i, rb);
            break;
        }
        if (cs.accountNumber == accNo) {
            lastOffset = currentOffset;
            latest = cs;
        }
    }

    printf("changeStatus: scan done. found=%s, lastOffset=%ld, totalRecords=%zu\n", lastOffset==-1?"no":"yes", (long)lastOffset, totalRecords);

    if(lastOffset == -1)
    {
        close(file);
        bzero(readBuffer, sizeof(readBuffer));
        bzero(writeBuffer, sizeof(writeBuffer));
        printf("Manager entered invalid account number: %d\n", accNo);
        strcpy(writeBuffer, "Invalid account number^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        return ;
    }

    // Show current status and options (caret-terminated block)
    bzero(writeBuffer, sizeof(writeBuffer));
    sprintf(writeBuffer, "Current status: %s\n1. Deactivate\n2. Activate^", latest.activeStatus == 1 ? "Active" : "Deactivated");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer)); // ack

    // Ask for desired status (plain prompt)
    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "Enter your choice: ");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    printf("changeStatus: sent choice prompt to client.\n");

    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    choice = atoi(readBuffer);
    printf("changeStatus: received choice=%d\n", choice);

    if(choice == 1)
    {
        latest.activeStatus = 0;
        lseek(file, lastOffset, SEEK_SET);
        write(file, &latest, sizeof(latest));
        fsync(file);
        close(file);

        printf("Manager deactivated customer %d (status=%d)\n", accNo, latest.activeStatus);

        bzero(readBuffer, sizeof(readBuffer));
        bzero(writeBuffer, sizeof(writeBuffer));
        strcpy(writeBuffer, "Status Changed Successfully^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        return ;
    }
    else if(choice == 2)
    {
        latest.activeStatus = 1;
        lseek(file, lastOffset, SEEK_SET);
        write(file, &latest, sizeof(latest));
        fsync(file);
        close(file);

        printf("Manager activated customer %d (status=%d)\n", accNo, latest.activeStatus);

        bzero(readBuffer, sizeof(readBuffer));
        bzero(writeBuffer, sizeof(writeBuffer));
        strcpy(writeBuffer, "Status Changed Successfully^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        return ;
    }
    else
    {
        bzero(readBuffer, sizeof(readBuffer));
        bzero(writeBuffer, sizeof(writeBuffer));
        strcpy(writeBuffer, "Invalid choice^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        close(file);
        return;
    }
    close(file);
    bzero(readBuffer, sizeof(readBuffer));
    bzero(writeBuffer, sizeof(writeBuffer));
    printf("Manager entered invalid account number: %d\n", accNo);
    strcpy(writeBuffer, "Invalid account number^");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    return ;
}

// ==================== Read Feedback =========================
void readFeedBack(int connectionFD)
{
    struct FeedBack fb;
    char tempBuffer[4096];

    int file = open(FEEDPATH, O_RDONLY);
    if(file == -1)
    {
        printf("Error in opening file\n");
    }

    bzero(tempBuffer, sizeof(tempBuffer));

    // Robust scan handling mixed formats (with and without accountNumber prefix)
    off_t endPos = lseek(file, 0, SEEK_END);
    if (endPos < 0) endPos = 0;
    off_t pos = 0;
    const size_t REC_OLD = sizeof(struct FeedBack);            // 1024 bytes
    const size_t REC_NEW = (sizeof(int) + 1024);               // 4 + 1024 bytes

    while (pos < endPos) {
        size_t remaining = (size_t)(endPos - pos);

        // Try NEW format first when possible
        if (remaining >= REC_NEW) {
            char blockNew[1028];
            lseek(file, pos, SEEK_SET);
            ssize_t rb = read(file, blockNew, REC_NEW);
            if (rb == (ssize_t)REC_NEW) {
                // Feedback text would start at offset 4; expect it to begin with known values
                char c0 = blockNew[4];
                if (c0 == 'G' || c0 == 'B' || c0 == 'W') {
                    // Append up to first '\0' or 1024 bytes
                    size_t len = 0;
                    while (len < 1024 && blockNew[4 + len] != '\0') len++;
                    strncat(tempBuffer, &blockNew[4], len);
                    strcat(tempBuffer, "\n");
                    pos += (off_t)REC_NEW;
                    continue;
                }
            }
        }

        // Fallback to OLD format
        if (remaining >= REC_OLD) {
            char blockOld[1024];
            lseek(file, pos, SEEK_SET);
            ssize_t rb = read(file, blockOld, REC_OLD);
            if (rb == (ssize_t)REC_OLD) {
                // Expect feedback to begin directly
                size_t len = 0;
                while (len < 1024 && blockOld[len] != '\0') len++;
                strncat(tempBuffer, blockOld, len);
                strcat(tempBuffer, "\n");
                pos += (off_t)REC_OLD;
                continue;
            } else {
                break; // short read, stop
            }
        }

        // Not enough bytes for any known record; stop
        break;
    }
    strcat(tempBuffer, "^");
    printf("Manager reading customers feedback\n");
    bzero(writeBuffer, sizeof(writeBuffer));
    bzero(readBuffer, sizeof(readBuffer));
    strcpy(writeBuffer, tempBuffer);
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
}

// ==================== Assign Loan Application Processes to Employees ====================
void assignLoanApplication(int connectionFD)
{
    struct LoanDetails ld;
    int file = open(LOANPATH, O_CREAT | O_RDWR, 0644);
    if(file == -1)
    {
        printf("Error in opening file\n");
        return ;
    }

    // Printing Unassigned loan application
    while(read(file, &ld, sizeof(ld)) != 0)
    {
        if(ld.empID == -1)
        {
            bzero(readBuffer, sizeof(readBuffer));
            bzero(writeBuffer, sizeof(writeBuffer));
            sprintf(writeBuffer, "Loan ID: %d\nAccount Number: %d\nLoan Amount: %d^", ld.loanID, ld.accountNumber, ld.loanAmount);
            write(connectionFD, writeBuffer, sizeof(writeBuffer));
            read(connectionFD, readBuffer, sizeof(readBuffer));
        }
    }
    lseek(file, 0, SEEK_SET);

    // Locking
    int lID, eID;

    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "Enter Loan ID: ");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    
    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    lID = atoi(readBuffer);

    int srcOffset = -1, sourceFound = 0;
    while (read(file, &ld, sizeof(ld)) != 0)
    {
        if(ld.loanID == lID)
        {
            srcOffset = lseek(file, -sizeof(struct LoanDetails), SEEK_CUR);
            sourceFound = 1;
        }
        if(sourceFound)
            break;
    }
    if(srcOffset == -1)
    {
        bzero(writeBuffer, sizeof(writeBuffer));
        bzero(readBuffer, sizeof(readBuffer));
        sprintf(writeBuffer, "Invalid loan ID^");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        return;
    }
    
    struct flock fl1 = {F_WRLCK, SEEK_SET, srcOffset, sizeof(struct LoanDetails), getpid()};
    int result = fcntl(file, F_SETLK, &fl1);

    if(result != -1)
    {

        bzero(writeBuffer, sizeof(writeBuffer));
        strcpy(writeBuffer, "Enter Employee ID: ");
        write(connectionFD, writeBuffer, sizeof(writeBuffer));

        bzero(readBuffer, sizeof(readBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
        eID = atoi(readBuffer);

        ld.empID = eID;
        ld.status = 1; // Pending
        printf("Manager assigned employee %d loan application\n", eID);
        write(file, &ld, sizeof(ld));

        fl1.l_type = F_UNLCK;
        fl1.l_whence = SEEK_SET;
        fl1.l_start = srcOffset;
        fl1.l_len = sizeof(struct LoanDetails);
        fl1.l_pid = getpid();

        fcntl(file, F_UNLCK, &fl1);
    }
    else
    {
        bzero(writeBuffer, sizeof(writeBuffer));
        bzero(readBuffer, sizeof(readBuffer));
        sprintf(writeBuffer, "Employee already assigned for given %d loan ID^", lID);
        write(connectionFD, writeBuffer, sizeof(writeBuffer));
        read(connectionFD, readBuffer, sizeof(readBuffer));
    }
    close(file);
    
    bzero(readBuffer, sizeof(readBuffer));
    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "^");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
}

// ==================== Change Password ====================
int changeMNGPassword(int connectionFD, int mngID)
{
    char newPassword[20];

    struct Employee m;
    int file = open(EMPPATH, O_CREAT | O_RDWR, 0644);
    
    lseek(file, 0, SEEK_SET);

    int srcOffset = -1, sourceFound = 0;

    while (read(file, &m, sizeof(m)) != 0)
    {
        if(m.empID == mngID)
        {
            srcOffset = lseek(file, -sizeof(struct Employee), SEEK_CUR);
            sourceFound = 1;
        }
        if(sourceFound)
            break;
    }

    struct flock fl1 = {F_WRLCK, SEEK_SET, srcOffset, sizeof(struct Employee), getpid()};
    fcntl(file, F_SETLKW, &fl1);

    bzero(writeBuffer, sizeof(writeBuffer));
    strcpy(writeBuffer, "Enter password: ");
    write(connectionFD, writeBuffer, sizeof(writeBuffer));
    
    bzero(readBuffer, sizeof(readBuffer));
    read(connectionFD, readBuffer, sizeof(readBuffer));
    strcpy(newPassword, readBuffer);

    strcpy(m.password, crypt(newPassword, HASHKEY));
    write(file, &m, sizeof(m));

    fl1.l_type = F_UNLCK;
    fl1.l_whence = SEEK_SET;
    fl1.l_start = srcOffset;
    fl1.l_len = sizeof(struct Employee);
    fl1.l_pid = getpid();

    fcntl(file, F_UNLCK, &fl1);
    close(file);

    printf("Manager %d changed password\n", mngID);
    return 1;

}