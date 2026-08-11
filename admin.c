#include "header.h"

void adminViewAllComplaints(void) {
    printf("\n--- ALL COMPLAINTS (%d total) ---\n", complaintCount);
    if (complaintCount == 0) { printf("No complaints in the system yet.\n"); return; }
    printComplaintTableHeader();
    for (int i = 0; i < complaintCount; i++) {
        printComplaintRow(&complaints[i]);
    }
}

void adminSearchComplaint(void) {
    char keyword[128];
    printf("\n--- SEARCH COMPLAINT ---\n");
    readNonEmptyString("Enter Complaint ID, citizen name, or email to search: ", keyword, sizeof(keyword));

    int matches = 0;
    printComplaintTableHeader();
    for (int i = 0; i < complaintCount; i++) {
        if (strstr(complaints[i].complaint_id, keyword) != NULL ||
            strstr(complaints[i].citizen_name, keyword) != NULL ||
            strstr(complaints[i].citizen_email, keyword) != NULL) {
            printComplaintRow(&complaints[i]);
            matches++;
        }
    }
    if (matches == 0) printf("No matching complaints found.\n");
}

void adminFilterComplaints(void) {
    printf("\n--- FILTER COMPLAINTS ---\n");
    printf("1. By Status\n2. By Priority\n3. By Category\n4. By Group\n");
    int choice = readIntInRange("Choose filter type: ", 1, 4);

    char filterValue[128] = "";

    switch (choice) {
        case 1: { /* Filter by Status */
            printf("\nSelect Status to filter by:\n");
            printf("1. SUBMITTED\n2. ASSIGNED\n3. ACCEPTED\n4. RESOLVED\n5. CLOSED\n6. REOPENED\n7. REJECTED\n");
            int sChoice = readIntInRange("Choose status: ", 1, 7);
            const char *statuses[] = {"SUBMITTED", "ASSIGNED", "ACCEPTED", "RESOLVED", "CLOSED", "REOPENED", "REJECTED"};
            strcpy(filterValue, statuses[sChoice - 1]);
            break;
        }
        case 2: { /* Filter by Priority */
            printf("\nSelect Priority to filter by:\n");
            printf("1. HIGH\n2. MEDIUM\n3. LOW\n");
            int pChoice = readIntInRange("Choose priority: ", 1, 3);
            const char *priorities[] = {"HIGH", "MEDIUM", "LOW"};
            strcpy(filterValue, priorities[pChoice - 1]);
            break;
        }
        case 3: { /* Filter by Category */
            if (categoryCount == 0) {
                printf("No categories available to filter by.\n");
                return;
            }
            printf("\nSelect Category to filter by:\n");
            for (int i = 0; i < categoryCount; i++) {
                printf("%d. %s\n", i + 1, categories[i].category_name);
            }
            int cChoice = readIntInRange("Choose category: ", 1, categoryCount);
            strcpy(filterValue, categories[cChoice - 1].category_name);
            break;
        }
        case 4: { /* Filter by Group */
            if (groupCount == 0) {
                printf("No investigation groups available to filter by.\n");
                return;
            }
            printf("\nSelect Group to filter by:\n");
            for (int i = 0; i < groupCount; i++) {
                printf("%d. %s - %s\n", i + 1, groups[i].group_id, groups[i].group_name);
            }
            int gChoice = readIntInRange("Choose group: ", 1, groupCount);
            strcpy(filterValue, groups[gChoice - 1].group_id);
            break;
        }
    }

    char targetValUpper[128];
    strncpy(targetValUpper, filterValue, sizeof(targetValUpper) - 1);
    targetValUpper[sizeof(targetValUpper) - 1] = '\0';
    toUpperStr(targetValUpper);

    int matches = 0;
    printComplaintTableHeader();
    for (int i = 0; i < complaintCount; i++) {
        char field[128];
        switch (choice) {
            case 1: strncpy(field, complaints[i].status, sizeof(field) - 1); break;
            case 2: strncpy(field, complaints[i].priority, sizeof(field) - 1); break;
            case 3: strncpy(field, complaints[i].category, sizeof(field) - 1); break;
            default: strncpy(field, complaints[i].group_id, sizeof(field) - 1); break;
        }
        field[sizeof(field) - 1] = '\0';
        toUpperStr(field);

        if (strcmp(field, targetValUpper) == 0) {
            printComplaintRow(&complaints[i]);
            matches++;
        }
    }
    if (matches == 0) printf("No complaints matched that filter.\n");
}

void adminViewComplaintDetails(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }
    printComplaintFull(&complaints[idx]);
}

void adminSetCategory(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    int activeIdx[MAX_CATEGORIES];
    int activeCount = 0;

    printf("\nAvailable categories:\n");
    for (int i = 0; i < categoryCount; i++) {
        if (strcmp(categories[i].status, "ACTIVE") == 0) {
            activeIdx[activeCount] = i;
            activeCount++;
            printf("%d. %s\n", activeCount, categories[i].category_name);
        }
    }

    if (activeCount == 0) {
        printf("No active categories available.\n");
        return;
    }

    int choice = readIntInRange("Choose category: ", 1, activeCount);
    const char *newCat = categories[activeIdx[choice - 1]].category_name;

    char oldCat[64];
    strncpy(oldCat, complaints[idx].category, sizeof(oldCat) - 1);
    oldCat[sizeof(oldCat)-1] = '\0';

    strncpy(complaints[idx].category, newCat, sizeof(complaints[idx].category) - 1);
    saveComplaints();

    char remark[160];
    snprintf(remark, sizeof(remark), "Category changed from '%s' to '%s'", oldCat, newCat);
    addHistory(id, "CATEGORY_CHANGED", complaints[idx].status, complaints[idx].status, "admin", "ADMIN", remark);
    printf("Category updated to '%s'.\n", newCat);
}

void adminSetPriority(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    printf("1. LOW\n2. MEDIUM\n3. HIGH\n4. CRITICAL\n");
    int choice = readIntInRange("Choose priority: ", 1, 4);
    const char *priorities[] = { "LOW", "MEDIUM", "HIGH", "CRITICAL" };
    const char *newPriority = priorities[choice - 1];

    char oldPriority[16];
    strncpy(oldPriority, complaints[idx].priority, sizeof(oldPriority) - 1);
    oldPriority[sizeof(oldPriority)-1] = '\0';

    strncpy(complaints[idx].priority, newPriority, sizeof(complaints[idx].priority) - 1);
    saveComplaints();

    char remark[160];
    snprintf(remark, sizeof(remark), "Priority changed from %s to %s", oldPriority, newPriority);
    addHistory(id, "PRIORITY_CHANGED", complaints[idx].status, complaints[idx].status, "admin", "ADMIN", remark);
    printf("Priority updated.\n");
}

/* Helper to add officers under a specific investigation group ID */
void addOfficersToGroup(const char *targetGroupId) {
    int gIdx = findGroupIndex(targetGroupId);
    if (gIdx == -1) {
        printf("Investigation group '%s' not found.\n", targetGroupId);
        return;
    }

    printf("\nRegistered Investigation Officers:\n");
    printf("%-8s %-14s %-20s %-10s %-8s\n", "ID", "Username", "Name", "Group", "Status");
    printf("------------------------------------------------------------------\n");
    for (int i = 0; i < memberCount; i++) {
        printf("%-8s %-14s %-20.20s %-10s %-8s\n",
               members[i].member_id, members[i].username, members[i].name,
               members[i].group_id, members[i].status);
    }

    printf("\nAdding officers under Group %s (%s):\n", targetGroupId, groups[gIdx].group_name);
    printf("Enter Officer IDs one by one (e.g. M001). Type 'done' or press ENTER when finished.\n");

    int addedCount = 0;
    while (1) {
        char officerId[32];
        readOptionalString("Enter Officer ID to add to group: ", officerId, sizeof(officerId));
        if (strlen(officerId) == 0 || strcmp(officerId, "done") == 0 || strcmp(officerId, "DONE") == 0) {
            break;
        }

        int mIdx = findMemberIndex(officerId);
        if (mIdx == -1) {
            printf("Officer ID '%s' not found. Please try again.\n", officerId);
            continue;
        }

        strncpy(members[mIdx].group_id, targetGroupId, sizeof(members[mIdx].group_id) - 1);
        if (strcmp(groups[gIdx].leader_id, "NONE") != 0) {
            strncpy(members[mIdx].leader_id, groups[gIdx].leader_id, sizeof(members[mIdx].leader_id) - 1);
        }
        addedCount++;
        printf(" -> Officer %s (%s) added under Group %s.\n",
               members[mIdx].member_id, members[mIdx].name, targetGroupId);
    }

    if (addedCount > 0) {
        saveTeamMembers();
        printf("\nSuccessfully added %d Investigation Officer(s) under Group %s (%s).\n",
               addedCount, targetGroupId, groups[gIdx].group_name);
    } else {
        printf("No officers were added under Group %s.\n", targetGroupId);
    }
}

/* ---- Register Investigation Officer (Requirement 1) ---- */
void adminRegisterInvestigationOfficer(void) {
    printf("\n--- REGISTER INVESTIGATION OFFICER ---\n");
    if (memberCount >= MAX_MEMBERS) {
        printf("Officer storage limit reached (%d max).\n", MAX_MEMBERS);
        return;
    }

    TeamMember m;
    memset(&m, 0, sizeof(m));
    char username[64];
    readNonEmptyString("Username: ", username, sizeof(username));
    if (usernameTakenAnyStaff(username)) {
        printf("Error: Username '%s' is already taken.\n", username);
        return;
    }
    strncpy(m.username, username, sizeof(m.username) - 1);
    readNonEmptyString("Password: ", m.password, sizeof(m.password));
    readNonEmptyString("Full Name: ", m.name, sizeof(m.name));
    readValidEmail("Email: ", m.email, sizeof(m.email));
    readNonEmptyString("Phone: ", m.phone, sizeof(m.phone));

    /* Prompt for investigation group selection */
    printf("\nAvailable Investigation Groups:\n");
    printf("%-8s %-28s %-10s\n", "ID", "Group Name", "Leader");
    printf("--------------------------------------------------\n");
    for (int i = 0; i < groupCount; i++) {
        if (strcmp(groups[i].status, "ACTIVE") == 0) {
            printf("%-8s %-28.28s %-10s\n", groups[i].group_id, groups[i].group_name, groups[i].leader_id);
        }
    }
    if (groupCount == 0) printf("No active investigation groups available.\n");

    char groupId[16];
    readOptionalString("\nEnter Group ID to add this officer to (press ENTER for NONE): ", groupId, sizeof(groupId));
    if (strlen(groupId) == 0) strcpy(groupId, "NONE");

    genMemberId(m.member_id);
    if (strcmp(groupId, "NONE") != 0) {
        int gIdx = findGroupIndex(groupId);
        if (gIdx == -1) {
            printf("Group '%s' not found. Registering officer without a group (NONE).\n", groupId);
            strcpy(m.group_id, "NONE");
            strcpy(m.leader_id, "NONE");
        } else {
            strncpy(m.group_id, groupId, sizeof(m.group_id) - 1);
            if (strcmp(groups[gIdx].leader_id, "NONE") != 0) {
                strncpy(m.leader_id, groups[gIdx].leader_id, sizeof(m.leader_id) - 1);
            } else {
                strcpy(m.leader_id, "NONE");
            }
        }
    } else {
        strcpy(m.group_id, "NONE");
        strcpy(m.leader_id, "NONE");
    }

    strcpy(m.status, "ACTIVE");
    members[memberCount++] = m;
    saveTeamMembers();
    printf("Investigation Officer registered successfully!\n");
    printf("Officer ID: %s | Username: %s | Group: %s | Leader: %s\n",
           m.member_id, m.username, m.group_id, m.leader_id);
}

/* ---- Group Officers into Team (Requirement 2) ---- */
void adminGroupOfficersToTeam(void) {
    printf("\n--- GROUP INVESTIGATION OFFICERS INTO A TEAM ---\n");
    if (groupCount == 0) {
        printf("No investigation teams exist yet. Please create a team first.\n");
        return;
    }

    printf("\nActive Investigation Teams:\n");
    printf("%-8s %-28s %-10s %-8s\n", "ID", "Team Name", "Leader", "Status");
    printf("----------------------------------------------------------\n");
    for (int i = 0; i < groupCount; i++) {
        if (strcmp(groups[i].status, "ACTIVE") == 0) {
            printf("%-8s %-28.28s %-10s %-8s\n",
                   groups[i].group_id, groups[i].group_name, groups[i].leader_id, groups[i].status);
        }
    }

    char groupId[16];
    readNonEmptyString("\nEnter Investigation Team ID (e.g. G001): ", groupId, sizeof(groupId));
    addOfficersToGroup(groupId);
}

/* ---- Manage Groups ---- */
void adminManageGroups(void) {
    int running = 1;
    while (running) {
        printf("\n--- MANAGE INVESTIGATION TEAMS (GROUPS) ---\n");
        printf("1. List Investigation Teams\n2. Add Investigation Team\n3. Edit Investigation Team\n4. Group Officers into Team\n5. Activate/Deactivate Team\n6. Back\n");
        int choice = readIntInRange("Choose: ", 1, 6);
        switch (choice) {
            case 1: {
                printf("\n%-8s %-28s %-10s %-8s\n", "ID", "Team Name", "Leader", "Status");
                for (int i = 0; i < groupCount; i++) {
                    printf("%-8s %-28.28s %-10s %-8s\n",
                           groups[i].group_id, groups[i].group_name, groups[i].leader_id, groups[i].status);
                }
                if (groupCount == 0) printf("No investigation teams yet.\n");
                break;
            }
            case 2: {
                if (groupCount >= MAX_GROUPS) { printf("Team limit reached.\n"); break; }
                Group g;
                memset(&g, 0, sizeof(g));
                genGroupId(g.group_id);
                readNonEmptyString("Team Name: ", g.group_name, sizeof(g.group_name));
                readOptionalString("Description: ", g.description, sizeof(g.description));
                strcpy(g.leader_id, "NONE");
                strcpy(g.status, "ACTIVE");
                groups[groupCount++] = g;
                saveGroups();
                printf("Investigation Team created with ID %s.\n", g.group_id);

                char addOfficers[8];
                readOptionalString("Would you like to add officers under this group now? (y/n): ", addOfficers, sizeof(addOfficers));
                if (addOfficers[0] == 'y' || addOfficers[0] == 'Y') {
                    addOfficersToGroup(g.group_id);
                }
                break;
            }
            case 3: {
                char id[16];
                readNonEmptyString("Enter Team ID: ", id, sizeof(id));
                int idx = findGroupIndex(id);
                if (idx == -1) { printf("Team not found.\n"); break; }
                char newName[128];
                readOptionalString("New Team Name (blank = keep current): ", newName, sizeof(newName));
                if (strlen(newName) > 0) strncpy(groups[idx].group_name, newName, sizeof(groups[idx].group_name) - 1);
                char newDesc[256];
                readOptionalString("New Description (blank = keep current): ", newDesc, sizeof(newDesc));
                if (strlen(newDesc) > 0) strncpy(groups[idx].description, newDesc, sizeof(groups[idx].description) - 1);
                saveGroups();
                printf("Investigation Team updated.\n");
                break;
            }
            case 4: {
                adminGroupOfficersToTeam();
                break;
            }
            case 5: {
                char id[16];
                readNonEmptyString("Enter Team ID: ", id, sizeof(id));
                int idx = findGroupIndex(id);
                if (idx == -1) { printf("Team not found.\n"); break; }
                if (strcmp(groups[idx].status, "ACTIVE") == 0) strcpy(groups[idx].status, "INACTIVE");
                else strcpy(groups[idx].status, "ACTIVE");
                saveGroups();
                printf("Team status is now %s.\n", groups[idx].status);
                break;
            }
            default: running = 0; break;
        }
    }
}

/* ---- Manage Team Leaders ---- */
void adminManageTeamLeaders(void) {
    int running = 1;
    while (running) {
        printf("\n--- MANAGE TEAM LEADERS ---\n");
        printf("1. List Leaders\n2. Add Leader\n3. Assign Leader to Group\n4. Activate/Deactivate Leader\n5. Back\n");
        int choice = readIntInRange("Choose: ", 1, 5);
        switch (choice) {
            case 1: {
                printf("\n%-8s %-14s %-20s %-8s %-8s\n", "ID", "Username", "Name", "Group", "Status");
                for (int i = 0; i < leaderCount; i++) {
                    printf("%-8s %-14s %-20.20s %-8s %-8s\n",
                           leaders[i].leader_id, leaders[i].username, leaders[i].name,
                           leaders[i].group_id, leaders[i].status);
                }
                if (leaderCount == 0) printf("No team leaders yet.\n");
                break;
            }
            case 2: {
                if (leaderCount >= MAX_LEADERS) { printf("Leader limit reached.\n"); break; }
                TeamLeader l;
                memset(&l, 0, sizeof(l));
                char username[64];
                readNonEmptyString("Username: ", username, sizeof(username));
                if (usernameTakenAnyStaff(username)) { printf("That username is already taken.\n"); break; }
                strncpy(l.username, username, sizeof(l.username) - 1);
                readNonEmptyString("Password: ", l.password, sizeof(l.password));
                readNonEmptyString("Full Name: ", l.name, sizeof(l.name));
                readValidEmail("Email: ", l.email, sizeof(l.email));
                readNonEmptyString("Phone: ", l.phone, sizeof(l.phone));

                genLeaderId(l.leader_id);
                strcpy(l.status, "ACTIVE");

                printf("\nSelect Investigation Group to assign this leader to:\n");
                printf("0. NONE (Do not assign to a group yet)\n");
                int validGroups[MAX_GROUPS];
                int validCount = 0;
                for (int i = 0; i < groupCount; i++) {
                    if (strcmp(groups[i].status, "ACTIVE") == 0) {
                        validGroups[validCount++] = i;
                        int hasLeader = (strcmp(groups[i].leader_id, "NONE") != 0 && strlen(groups[i].leader_id) > 0);
                        printf("%d. %s - %s %s\n",
                               validCount,
                               groups[i].group_id,
                               groups[i].group_name,
                               hasLeader ? "(Has Leader Assigned)" : "(No Leader Assigned)");
                    }
                }

                int gChoice = readIntInRange("Choose group (0 for NONE): ", 0, validCount);
                if (gChoice == 0) {
                    strcpy(l.group_id, "NONE");
                    leaders[leaderCount++] = l;
                    saveTeamLeaders();
                    printf("Team leader created with ID %s (Unassigned).\n", l.leader_id);
                } else {
                    int gIdx = validGroups[gChoice - 1];
                    strncpy(l.group_id, groups[gIdx].group_id, sizeof(l.group_id) - 1);
                    leaders[leaderCount++] = l;
                    saveTeamLeaders();

                    strncpy(groups[gIdx].leader_id, l.leader_id, sizeof(groups[gIdx].leader_id) - 1);
                    saveGroups();

                    /* Sync group members under this group with new leader_id */
                    for (int m = 0; m < memberCount; m++) {
                        if (strcmp(members[m].group_id, groups[gIdx].group_id) == 0) {
                            strncpy(members[m].leader_id, l.leader_id, sizeof(members[m].leader_id) - 1);
                        }
                    }
                    saveTeamMembers();

                    printf("Team leader created with ID %s and linked to group %s (%s).\n",
                           l.leader_id, groups[gIdx].group_id, groups[gIdx].group_name);
                }
                break;
            }
            case 3: {
                if (leaderCount == 0) { printf("No team leaders available.\n"); break; }
                printf("\nSelect Team Leader to assign/reassign:\n");
                for (int i = 0; i < leaderCount; i++) {
                    printf("%d. %s - %s (Current Group: %s)\n",
                           i + 1, leaders[i].leader_id, leaders[i].name, leaders[i].group_id);
                }
                int lChoice = readIntInRange("Choose leader: ", 1, leaderCount);
                int lIdx = lChoice - 1;

                printf("\nSelect Investigation Group to assign to:\n");
                printf("0. NONE (Remove group assignment)\n");
                int validGroups[MAX_GROUPS];
                int validCount = 0;
                for (int i = 0; i < groupCount; i++) {
                    if (strcmp(groups[i].status, "ACTIVE") == 0) {
                        validGroups[validCount++] = i;
                        int hasLeader = (strcmp(groups[i].leader_id, "NONE") != 0 && strlen(groups[i].leader_id) > 0);
                        printf("%d. %s - %s %s\n",
                               validCount,
                               groups[i].group_id,
                               groups[i].group_name,
                               hasLeader ? "(Has Leader Assigned)" : "(No Leader Assigned)");
                    }
                }
                int gChoice = readIntInRange("Choose group (0 for NONE): ", 0, validCount);

                /* Clear previous group's leader_id if leader was assigned elsewhere */
                if (strcmp(leaders[lIdx].group_id, "NONE") != 0) {
                    int prevG = findGroupIndex(leaders[lIdx].group_id);
                    if (prevG != -1 && strcmp(groups[prevG].leader_id, leaders[lIdx].leader_id) == 0) {
                        strcpy(groups[prevG].leader_id, "NONE");
                        for (int m = 0; m < memberCount; m++) {
                            if (strcmp(members[m].group_id, groups[prevG].group_id) == 0) {
                                strcpy(members[m].leader_id, "NONE");
                            }
                        }
                    }
                }

                if (gChoice == 0) {
                    strcpy(leaders[lIdx].group_id, "NONE");
                    saveTeamLeaders();
                    saveGroups();
                    saveTeamMembers();
                    printf("Leader %s (%s) is now unassigned.\n", leaders[lIdx].leader_id, leaders[lIdx].name);
                } else {
                    int gIdx = validGroups[gChoice - 1];
                    strncpy(leaders[lIdx].group_id, groups[gIdx].group_id, sizeof(leaders[lIdx].group_id) - 1);
                    strncpy(groups[gIdx].leader_id, leaders[lIdx].leader_id, sizeof(groups[gIdx].leader_id) - 1);

                    /* Update members under this group */
                    for (int m = 0; m < memberCount; m++) {
                        if (strcmp(members[m].group_id, groups[gIdx].group_id) == 0) {
                            strncpy(members[m].leader_id, leaders[lIdx].leader_id, sizeof(members[m].leader_id) - 1);
                        }
                    }
                    saveTeamLeaders();
                    saveGroups();
                    saveTeamMembers();

                    printf("Leader %s (%s) assigned to group %s (%s).\n",
                           leaders[lIdx].leader_id, leaders[lIdx].name,
                           groups[gIdx].group_id, groups[gIdx].group_name);
                }
                break;
            }
            case 4: {
                char id[16];
                readNonEmptyString("Leader ID: ", id, sizeof(id));
                int idx = findLeaderIndex(id);
                if (idx == -1) { printf("Leader not found.\n"); break; }
                if (strcmp(leaders[idx].status, "ACTIVE") == 0) strcpy(leaders[idx].status, "INACTIVE");
                else strcpy(leaders[idx].status, "ACTIVE");
                saveTeamLeaders();
                printf("Leader status is now %s.\n", leaders[idx].status);
                break;
            }
            default: running = 0; break;
        }
    }
}

/* ---- Manage Team Members ---- */
void adminManageTeamMembers(void) {
    int running = 1;
    while (running) {
        printf("\n--- MANAGE TEAM MEMBERS ---\n");
        printf("1. List Members\n2. Add Member\n3. Reassign Member (group/leader)\n4. Activate/Deactivate Member\n5. Back\n");
        int choice = readIntInRange("Choose: ", 1, 5);
        switch (choice) {
            case 1: {
                printf("\n%-8s %-14s %-18s %-8s %-8s %-8s\n", "ID", "Username", "Name", "Group", "Leader", "Status");
                for (int i = 0; i < memberCount; i++) {
                    printf("%-8s %-14s %-18.18s %-8s %-8s %-8s\n",
                           members[i].member_id, members[i].username, members[i].name,
                           members[i].group_id, members[i].leader_id, members[i].status);
                }
                if (memberCount == 0) printf("No team members yet.\n");
                break;
            }
            case 2: {
                if (memberCount >= MAX_MEMBERS) { printf("Member limit reached.\n"); break; }
                TeamMember m;
                memset(&m, 0, sizeof(m));
                char username[64];
                readNonEmptyString("Username: ", username, sizeof(username));
                if (usernameTakenAnyStaff(username)) { printf("That username is already taken.\n"); break; }
                strncpy(m.username, username, sizeof(m.username) - 1);
                readNonEmptyString("Password: ", m.password, sizeof(m.password));
                readNonEmptyString("Full Name: ", m.name, sizeof(m.name));
                readValidEmail("Email: ", m.email, sizeof(m.email));
                readNonEmptyString("Phone: ", m.phone, sizeof(m.phone));

                char leaderId[16];
                readNonEmptyString("Leader ID this member reports to: ", leaderId, sizeof(leaderId));
                int lIdx = findLeaderIndex(leaderId);
                if (lIdx == -1) { printf("Leader not found. Member not created.\n"); break; }

                genMemberId(m.member_id);
                strncpy(m.leader_id, leaderId, sizeof(m.leader_id) - 1);
                strncpy(m.group_id, leaders[lIdx].group_id, sizeof(m.group_id) - 1);
                strcpy(m.status, "ACTIVE");
                members[memberCount++] = m;
                saveTeamMembers();
                printf("Team member created with ID %s in group %s under leader %s.\n",
                       m.member_id, m.group_id, leaderId);
                break;
            }
            case 3: {
                char memberId[16], leaderId[16];
                readNonEmptyString("Member ID: ", memberId, sizeof(memberId));
                int mIdx = findMemberIndex(memberId);
                if (mIdx == -1) { printf("Member not found.\n"); break; }
                readNonEmptyString("New Leader ID: ", leaderId, sizeof(leaderId));
                int lIdx = findLeaderIndex(leaderId);
                if (lIdx == -1) { printf("Leader not found.\n"); break; }
                strncpy(members[mIdx].leader_id, leaderId, sizeof(members[mIdx].leader_id) - 1);
                strncpy(members[mIdx].group_id, leaders[lIdx].group_id, sizeof(members[mIdx].group_id) - 1);
                saveTeamMembers();
                printf("Member %s reassigned to leader %s (group %s).\n",
                       memberId, leaderId, members[mIdx].group_id);
                break;
            }
            case 4: {
                char id[16];
                readNonEmptyString("Member ID: ", id, sizeof(id));
                int idx = findMemberIndex(id);
                if (idx == -1) { printf("Member not found.\n"); break; }
                if (strcmp(members[idx].status, "ACTIVE") == 0) strcpy(members[idx].status, "INACTIVE");
                else strcpy(members[idx].status, "ACTIVE");
                saveTeamMembers();
                printf("Member status is now %s.\n", members[idx].status);
                break;
            }
            default: running = 0; break;
        }
    }
}

void adminAssignComplaintToGroup(void) {
    char id[16], groupId[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].status, STATUS_SUBMITTED) != 0 &&
        strcmp(complaints[idx].status, STATUS_REOPENED) != 0) {
        printf("This complaint cannot be assigned from its current status (%s).\n", complaints[idx].status);
        return;
    }

    printf("Active groups:\n");
    for (int i = 0; i < groupCount; i++) {
        if (strcmp(groups[i].status, "ACTIVE") == 0) {
            printf("  %s - %s\n", groups[i].group_id, groups[i].group_name);
        }
    }
    readNonEmptyString("Enter Group ID to assign: ", groupId, sizeof(groupId));
    int gIdx = findGroupIndex(groupId);
    if (gIdx == -1) { printf("Group not found.\n"); return; }

    char oldStatus[32];
    strncpy(oldStatus, complaints[idx].status, sizeof(oldStatus) - 1);
    oldStatus[sizeof(oldStatus)-1] = '\0';

    strncpy(complaints[idx].group_id, groupId, sizeof(complaints[idx].group_id) - 1);
    strcpy(complaints[idx].status, STATUS_ASSIGNED);
    getCurrentTimestamp(complaints[idx].assigned_at, sizeof(complaints[idx].assigned_at));
    saveComplaints();

    addHistory(id, "ASSIGNED", oldStatus, STATUS_ASSIGNED, "admin", "ADMIN",
               "Complaint assigned to a group");
    printf("Complaint %s assigned to group %s.\n", id, groupId);
}

void adminReassignComplaint(void) {
    char id[16], groupId[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].status, STATUS_RESOLVED) == 0 ||
        strcmp(complaints[idx].status, STATUS_VERIFIED) == 0 ||
        strcmp(complaints[idx].status, STATUS_CLOSED) == 0 ||
        strcmp(complaints[idx].status, STATUS_SUBMITTED) == 0) {
        printf("Complaints in status %s cannot be reassigned this way.\n", complaints[idx].status);
        return;
    }

    readNonEmptyString("Enter new Group ID: ", groupId, sizeof(groupId));
    int gIdx = findGroupIndex(groupId);
    if (gIdx == -1) { printf("Group not found.\n"); return; }

    char oldStatus[32], oldGroup[16];
    strncpy(oldStatus, complaints[idx].status, sizeof(oldStatus) - 1);
    oldStatus[sizeof(oldStatus)-1] = '\0';
    strncpy(oldGroup, complaints[idx].group_id, sizeof(oldGroup) - 1);
    oldGroup[sizeof(oldGroup)-1] = '\0';

    strncpy(complaints[idx].group_id, groupId, sizeof(complaints[idx].group_id) - 1);
    strcpy(complaints[idx].member_id, "NONE");
    strcpy(complaints[idx].status, STATUS_ASSIGNED);
    getCurrentTimestamp(complaints[idx].assigned_at, sizeof(complaints[idx].assigned_at));
    saveComplaints();

    char remark[160];
    snprintf(remark, sizeof(remark), "Reassigned from group %s to group %s", oldGroup, groupId);
    addHistory(id, "REASSIGNED", oldStatus, STATUS_ASSIGNED, "admin", "ADMIN", remark);
    printf("Complaint %s reassigned to group %s.\n", id, groupId);
}

void adminVerifyResolution(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].status, STATUS_RESOLVED) != 0) {
        printf("Only complaints with status RESOLVED can be verified. Current status: %s\n",
               complaints[idx].status);
        return;
    }

    printComplaintFull(&complaints[idx]);
    char confirm[8];
    readOptionalString("Verify this resolution as satisfactory? (y/n): ", confirm, sizeof(confirm));
    if (confirm[0] != 'y' && confirm[0] != 'Y') { printf("Verification cancelled.\n"); return; }

    strcpy(complaints[idx].status, STATUS_VERIFIED);
    saveComplaints();
    addHistory(id, "VERIFIED", STATUS_RESOLVED, STATUS_VERIFIED, "admin", "ADMIN",
               "Resolution verified by administrator");
    printf("Complaint %s marked as VERIFIED. You may now close it.\n", id);
}

void adminCloseComplaint(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].status, STATUS_VERIFIED) != 0) {
        printf("Only VERIFIED complaints can be closed. Current status: %s\n", complaints[idx].status);
        return;
    }

    strcpy(complaints[idx].status, STATUS_CLOSED);
    getCurrentTimestamp(complaints[idx].closed_at, sizeof(complaints[idx].closed_at));
    saveComplaints();
    addHistory(id, "CLOSED", STATUS_VERIFIED, STATUS_CLOSED, "admin", "ADMIN", "Complaint closed by administrator");
    printf("Complaint %s has been CLOSED.\n", id);
}

void adminReopenComplaint(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].status, STATUS_CLOSED) != 0) {
        printf("Only CLOSED complaints can be reopened. Current status: %s\n", complaints[idx].status);
        return;
    }

    char reason[256];
    readNonEmptyString("Reason for reopening: ", reason, sizeof(reason));

    strcpy(complaints[idx].status, STATUS_REOPENED);
    saveComplaints();
    addHistory(id, "REOPENED", STATUS_CLOSED, STATUS_REOPENED, "admin", "ADMIN", reason);
    printf("Complaint %s has been REOPENED. It can now be reassigned to a group.\n", id);
}

void adminViewComplaintHistory(void) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }
    printHistoryForComplaint(id);
}

void adminGenerateReports(void) {
    printf("\n--- REPORTS / STATISTICS ---\n");
    printf("Total Complaints        : %d\n", complaintCount);

    int statusCounts[9] = {0};
    const char *statusNames[9] = {
        STATUS_SUBMITTED, STATUS_ASSIGNED, STATUS_ACCEPTED, STATUS_UNDER_INVESTIGATION,
        STATUS_IN_PROGRESS, STATUS_RESOLVED, STATUS_VERIFIED, STATUS_CLOSED, STATUS_REOPENED
    };
    int priorityCounts[4] = {0};
    const char *priorityNames[4] = { "LOW", "MEDIUM", "HIGH", "CRITICAL" };

    for (int i = 0; i < complaintCount; i++) {
        for (int s = 0; s < 9; s++) {
            if (strcmp(complaints[i].status, statusNames[s]) == 0) statusCounts[s]++;
        }
        for (int p = 0; p < 4; p++) {
            if (strcmp(complaints[i].priority, priorityNames[p]) == 0) priorityCounts[p]++;
        }
    }

    printf("\nBy Status:\n");
    for (int s = 0; s < 9; s++) {
        printf("  %-22s : %d\n", statusNames[s], statusCounts[s]);
    }

    printf("\nBy Priority:\n");
    for (int p = 0; p < 4; p++) {
        printf("  %-10s : %d\n", priorityNames[p], priorityCounts[p]);
    }

    printf("\nBy Group (open workload):\n");
    for (int g = 0; g < groupCount; g++) {
        int count = 0;
        for (int i = 0; i < complaintCount; i++) {
            if (strcmp(complaints[i].group_id, groups[g].group_id) == 0 &&
                strcmp(complaints[i].status, STATUS_CLOSED) != 0) {
                count++;
            }
        }
        printf("  %-28s : %d open\n", groups[g].group_name, count);
    }

    printf("\nBy Category:\n");
    for (int c = 0; c < categoryCount; c++) {
        int count = 0;
        for (int i = 0; i < complaintCount; i++) {
            if (strcmp(complaints[i].category, categories[c].category_name) == 0) count++;
        }
        if (count > 0) printf("  %-28s : %d\n", categories[c].category_name, count);
    }

    printf("\nStaff Summary: %d Admin(s), %d Group(s), %d Leader(s), %d Member(s)\n",
           adminCount, groupCount, leaderCount, memberCount);
    printf("Total Citizens on record: %d\n", citizenCount);
}

void adminMenu(int adminIdx) {
    int running = 1;
    while (running) {
        clearScreenSoft();
        printf("=== ADMIN DASHBOARD (%s) ===\n", admins[adminIdx].name);
        printf(" 1. View All Complaints\n");
        printf(" 2. Search Complaint\n");
        printf(" 3. Filter Complaints\n");
        printf(" 4. View Complaint Details\n");
        printf(" 5. Set Category\n");
        printf(" 6. Set Priority\n");
        printf(" 7. Manage Investigation Teams (Groups)\n");
        printf(" 8. Manage Team Leaders\n");
        printf(" 9. Register Investigation Officer\n");
        printf("10. Group Officers into Investigation Team\n");
        printf("11. Assign Investigation Responsibility to Team\n");
        printf("12. Manage & Reassign Officers\n");
        printf("13. Reassign Complaint\n");
        printf("14. Verify Resolution\n");
        printf("15. Close Complaint\n");
        printf("16. Reopen Complaint\n");
        printf("17. View Complaint History\n");
        printf("18. Reports/Statistics\n");
        printf("19. Logout\n");

        int choice = readIntInRange("Choose an option: ", 1, 19);
        switch (choice) {
            case 1: adminViewAllComplaints(); break;
            case 2: adminSearchComplaint(); break;
            case 3: adminFilterComplaints(); break;
            case 4: adminViewComplaintDetails(); break;
            case 5: adminSetCategory(); break;
            case 6: adminSetPriority(); break;
            case 7: adminManageGroups(); break;
            case 8: adminManageTeamLeaders(); break;
            case 9: adminRegisterInvestigationOfficer(); break;
            case 10: adminGroupOfficersToTeam(); break;
            case 11: adminAssignComplaintToGroup(); break;
            case 12: adminManageTeamMembers(); break;
            case 13: adminReassignComplaint(); break;
            case 14: adminVerifyResolution(); break;
            case 15: adminCloseComplaint(); break;
            case 16: adminReopenComplaint(); break;
            case 17: adminViewComplaintHistory(); break;
            case 18: adminGenerateReports(); break;
            case 19: running = 0; printf("Logging out...\n"); break;
        }
        if (running) pause_screen();
    }
}
