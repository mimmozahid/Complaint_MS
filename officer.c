#include "header.h"

void leaderViewGroupComplaints(int leaderIdx) {
    const char *myGroup = leaders[leaderIdx].group_id;
    printf("\n--- COMPLAINTS FOR GROUP %s ---\n", myGroup);
    int found = 0;
    printComplaintTableHeader();
    for (int i = 0; i < complaintCount; i++) {
        if (strcmp(complaints[i].group_id, myGroup) == 0) {
            printComplaintRow(&complaints[i]);
            found++;
        }
    }
    if (!found) printf("No complaints assigned to your group yet.\n");
}

void leaderAcceptComplaint(int leaderIdx) {
    const char *myGroup = leaders[leaderIdx].group_id;
    char id[16];
    readNonEmptyString("\nEnter Complaint ID to accept: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].group_id, myGroup) != 0) {
        printf("Access denied: this complaint does not belong to your group.\n");
        return;
    }
    if (strcmp(complaints[idx].status, STATUS_ASSIGNED) != 0) {
        printf("Only complaints with status ASSIGNED can be accepted. Current status: %s\n",
               complaints[idx].status);
        return;
    }

    strcpy(complaints[idx].status, STATUS_ACCEPTED);
    getCurrentTimestamp(complaints[idx].accepted_at, sizeof(complaints[idx].accepted_at));
    saveComplaints();
    addHistory(id, "ACCEPTED", STATUS_ASSIGNED, STATUS_ACCEPTED,
               leaders[leaderIdx].username, "GROUP_LEADER", "Complaint accepted for investigation");
    printf("Complaint %s accepted.\n", id);
}

void leaderViewAcceptedComplaints(int leaderIdx) {
    const char *myGroup = leaders[leaderIdx].group_id;
    printf("\n--- ACCEPTED / IN-PROGRESS COMPLAINTS FOR YOUR GROUP ---\n");
    int found = 0;
    printComplaintTableHeader();
    for (int i = 0; i < complaintCount; i++) {
        if (strcmp(complaints[i].group_id, myGroup) == 0 &&
            (strcmp(complaints[i].status, STATUS_ACCEPTED) == 0 ||
             strcmp(complaints[i].status, STATUS_UNDER_INVESTIGATION) == 0 ||
             strcmp(complaints[i].status, STATUS_IN_PROGRESS) == 0)) {
            printComplaintRow(&complaints[i]);
            found++;
        }
    }
    if (!found) printf("No accepted/in-progress complaints right now.\n");
}

void leaderAssignComplaintToMember(int leaderIdx) {
    const char *myGroup = leaders[leaderIdx].group_id;
    char id[16], memberId[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }

    if (strcmp(complaints[idx].group_id, myGroup) != 0) {
        printf("Access denied: this complaint does not belong to your group.\n");
        return;
    }
    if (strcmp(complaints[idx].status, STATUS_ACCEPTED) != 0 &&
        strcmp(complaints[idx].status, STATUS_UNDER_INVESTIGATION) != 0) {
        printf("Complaint must be ACCEPTED before assigning to a member. Current status: %s\n",
               complaints[idx].status);
        return;
    }

    printf("Members in your group:\n");
    for (int i = 0; i < memberCount; i++) {
        if (strcmp(members[i].leader_id, leaders[leaderIdx].leader_id) == 0 &&
            strcmp(members[i].status, "ACTIVE") == 0) {
            printf("  %s - %s\n", members[i].member_id, members[i].name);
        }
    }
    readNonEmptyString("Enter Member ID to assign: ", memberId, sizeof(memberId));
    int mIdx = findMemberIndex(memberId);
    if (mIdx == -1 || strcmp(members[mIdx].leader_id, leaders[leaderIdx].leader_id) != 0) {
        printf("That member is not part of your team.\n");
        return;
    }

    char oldStatus[32];
    strncpy(oldStatus, complaints[idx].status, sizeof(oldStatus) - 1);
    oldStatus[sizeof(oldStatus)-1] = '\0';

    strncpy(complaints[idx].member_id, memberId, sizeof(complaints[idx].member_id) - 1);
    strcpy(complaints[idx].status, STATUS_UNDER_INVESTIGATION);
    saveComplaints();

    char remark[256];
    snprintf(remark, sizeof(remark), "Assigned to team member %s (%s)", memberId, members[mIdx].name);
    addHistory(id, "MEMBER_ASSIGNED", oldStatus, STATUS_UNDER_INVESTIGATION,
               leaders[leaderIdx].username, "GROUP_LEADER", remark);
    printf("Complaint %s assigned to member %s.\n", id, memberId);
}

void leaderViewTeamMembers(int leaderIdx) {
    printf("\n--- YOUR TEAM MEMBERS ---\n");
    printf("%-8s %-14s %-20s %-8s\n", "ID", "Username", "Name", "Status");
    int found = 0;
    for (int i = 0; i < memberCount; i++) {
        if (strcmp(members[i].leader_id, leaders[leaderIdx].leader_id) == 0) {
            printf("%-8s %-14s %-20.20s %-8s\n",
                   members[i].member_id, members[i].username, members[i].name, members[i].status);
            found++;
        }
    }
    if (!found) printf("You have no team members yet. Ask the administrator to add some.\n");
}

/* Shared helper: verifies the complaint belongs to the leader's group and
 * is currently active (not resolved/closed), returning its index or -1. */
static int leaderOwnedActiveComplaint(int leaderIdx, const char *id) {
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return -1; }
    if (strcmp(complaints[idx].group_id, leaders[leaderIdx].group_id) != 0) {
        printf("Access denied: this complaint does not belong to your group.\n");
        return -1;
    }
    if (strcmp(complaints[idx].status, STATUS_CLOSED) == 0 ||
        strcmp(complaints[idx].status, STATUS_VERIFIED) == 0) {
        printf("This complaint is already %s and cannot be updated here.\n", complaints[idx].status);
        return -1;
    }
    return idx;
}

void leaderUpdateInvestigation(int leaderIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = leaderOwnedActiveComplaint(leaderIdx, id);
    if (idx == -1) return;

    char note[256];
    readNonEmptyString("Investigation update note: ", note, sizeof(note));
    addHistory(id, "INVESTIGATION_UPDATE", complaints[idx].status, complaints[idx].status,
               leaders[leaderIdx].username, "GROUP_LEADER", note);
    printf("Investigation update recorded.\n");
}

void leaderAddFindings(int leaderIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = leaderOwnedActiveComplaint(leaderIdx, id);
    if (idx == -1) return;

    readNonEmptyString("Findings: ", complaints[idx].findings, sizeof(complaints[idx].findings));
    saveComplaints();
    addHistory(id, "FINDINGS_ADDED", complaints[idx].status, complaints[idx].status,
               leaders[leaderIdx].username, "GROUP_LEADER", "Findings updated by group leader");
    printf("Findings saved.\n");
}

void leaderAddResolutionDetails(int leaderIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = leaderOwnedActiveComplaint(leaderIdx, id);
    if (idx == -1) return;

    readNonEmptyString("Resolution details: ", complaints[idx].resolution, sizeof(complaints[idx].resolution));
    saveComplaints();
    addHistory(id, "RESOLUTION_DETAILS_ADDED", complaints[idx].status, complaints[idx].status,
               leaders[leaderIdx].username, "GROUP_LEADER", "Resolution details added by group leader");
    printf("Resolution details saved.\n");
}

void leaderMarkResolved(int leaderIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = leaderOwnedActiveComplaint(leaderIdx, id);
    if (idx == -1) return;

    if (strlen(complaints[idx].resolution) == 0) {
        printf("Please add resolution details before marking this complaint resolved.\n");
        char resolution[512];
        readNonEmptyString("Resolution details: ", resolution, sizeof(resolution));
        strncpy(complaints[idx].resolution, resolution, sizeof(complaints[idx].resolution) - 1);
    }

    char oldStatus[32];
    strncpy(oldStatus, complaints[idx].status, sizeof(oldStatus) - 1);
    oldStatus[sizeof(oldStatus)-1] = '\0';

    strcpy(complaints[idx].status, STATUS_RESOLVED);
    getCurrentTimestamp(complaints[idx].resolved_at, sizeof(complaints[idx].resolved_at));
    saveComplaints();

    addHistory(id, "RESOLVED", oldStatus, STATUS_RESOLVED,
               leaders[leaderIdx].username, "GROUP_LEADER", "Complaint marked resolved by group leader");
    printf("Complaint %s marked as RESOLVED. Awaiting admin verification.\n", id);
}

void leaderViewHistory(int leaderIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }
    if (strcmp(complaints[idx].group_id, leaders[leaderIdx].group_id) != 0) {
        printf("Access denied: this complaint does not belong to your group.\n");
        return;
    }
    printHistoryForComplaint(id);
}

void leaderMenu(int leaderIdx) {
    int running = 1;
    while (running) {
        clearScreenSoft();
        printf("=== GROUP LEADER DASHBOARD (%s | Group %s) ===\n",
               leaders[leaderIdx].name, leaders[leaderIdx].group_id);
        printf(" 1. View Group Complaints\n");
        printf(" 2. Accept Complaint\n");
        printf(" 3. View Accepted Complaints\n");
        printf(" 4. Assign Complaint to Member\n");
        printf(" 5. View Team Members\n");
        printf(" 6. Update Investigation\n");
        printf(" 7. Add Findings\n");
        printf(" 8. Add Resolution Details\n");
        printf(" 9. Mark Resolved\n");
        printf("10. View History\n");
        printf("11. Logout\n");

        int choice = readIntInRange("Choose an option: ", 1, 11);
        switch (choice) {
            case 1: leaderViewGroupComplaints(leaderIdx); break;
            case 2: leaderAcceptComplaint(leaderIdx); break;
            case 3: leaderViewAcceptedComplaints(leaderIdx); break;
            case 4: leaderAssignComplaintToMember(leaderIdx); break;
            case 5: leaderViewTeamMembers(leaderIdx); break;
            case 6: leaderUpdateInvestigation(leaderIdx); break;
            case 7: leaderAddFindings(leaderIdx); break;
            case 8: leaderAddResolutionDetails(leaderIdx); break;
            case 9: leaderMarkResolved(leaderIdx); break;
            case 10: leaderViewHistory(leaderIdx); break;
            case 11: running = 0; printf("Logging out...\n"); break;
        }
        if (running) pause_screen();
    }
}


void memberViewMyComplaints(int memberIdx) {
    const char *myId = members[memberIdx].member_id;
    printf("\n--- COMPLAINTS ASSIGNED TO YOU ---\n");
    int found = 0;
    printComplaintTableHeader();
    for (int i = 0; i < complaintCount; i++) {
        if (strcmp(complaints[i].member_id, myId) == 0) {
            printComplaintRow(&complaints[i]);
            found++;
        }
    }
    if (!found) printf("You have no complaints assigned to you yet.\n");
}

void memberViewComplaintDetails(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }
    if (strcmp(complaints[idx].member_id, members[memberIdx].member_id) != 0) {
        printf("Access denied: this complaint is not assigned to you.\n");
        return;
    }
    printComplaintFull(&complaints[idx]);
}

/* Shared helper: verifies the complaint is assigned to this member and
 * still active, returning its index or -1. */
static int memberOwnedActiveComplaint(int memberIdx, const char *id) {
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return -1; }
    if (strcmp(complaints[idx].member_id, members[memberIdx].member_id) != 0) {
        printf("Access denied: this complaint is not assigned to you.\n");
        return -1;
    }
    if (strcmp(complaints[idx].status, STATUS_CLOSED) == 0 ||
        strcmp(complaints[idx].status, STATUS_VERIFIED) == 0 ||
        strcmp(complaints[idx].status, STATUS_RESOLVED) == 0) {
        printf("This complaint is already %s and cannot be updated here.\n", complaints[idx].status);
        return -1;
    }
    return idx;
}

void memberStartInvestigation(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = memberOwnedActiveComplaint(memberIdx, id);
    if (idx == -1) return;

    if (strcmp(complaints[idx].status, STATUS_UNDER_INVESTIGATION) != 0) {
        printf("This complaint is not awaiting investigation start (current status: %s).\n",
               complaints[idx].status);
        return;
    }

    strcpy(complaints[idx].status, STATUS_IN_PROGRESS);
    saveComplaints();
    addHistory(id, "INVESTIGATION_STARTED", STATUS_UNDER_INVESTIGATION, STATUS_IN_PROGRESS,
               members[memberIdx].username, "GROUP_MEMBER", "Investigation started by team member");
    printf("Investigation started for complaint %s.\n", id);
}

void memberUpdateProgress(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = memberOwnedActiveComplaint(memberIdx, id);
    if (idx == -1) return;

    char note[256];
    readNonEmptyString("Progress update note: ", note, sizeof(note));
    addHistory(id, "PROGRESS_UPDATE", complaints[idx].status, complaints[idx].status,
               members[memberIdx].username, "GROUP_MEMBER", note);
    printf("Progress update recorded.\n");
}

void memberAddFindings(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = memberOwnedActiveComplaint(memberIdx, id);
    if (idx == -1) return;

    readNonEmptyString("Findings: ", complaints[idx].findings, sizeof(complaints[idx].findings));
    saveComplaints();
    addHistory(id, "FINDINGS_ADDED", complaints[idx].status, complaints[idx].status,
               members[memberIdx].username, "GROUP_MEMBER", "Findings updated by team member");
    printf("Findings saved.\n");
}

void memberAddActionDetails(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = memberOwnedActiveComplaint(memberIdx, id);
    if (idx == -1) return;

    char action[256];
    readNonEmptyString("Action/work details: ", action, sizeof(action));
    addHistory(id, "ACTION_DETAILS", complaints[idx].status, complaints[idx].status,
               members[memberIdx].username, "GROUP_MEMBER", action);
    printf("Action details recorded.\n");
}

void memberAddResolutionRemarks(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = memberOwnedActiveComplaint(memberIdx, id);
    if (idx == -1) return;

    readNonEmptyString("Resolution remarks: ", complaints[idx].resolution, sizeof(complaints[idx].resolution));
    saveComplaints();
    addHistory(id, "RESOLUTION_REMARKS_ADDED", complaints[idx].status, complaints[idx].status,
               members[memberIdx].username, "GROUP_MEMBER", "Resolution remarks added by team member");
    printf("Resolution remarks saved.\n");
}

void memberMarkWorkCompleted(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = memberOwnedActiveComplaint(memberIdx, id);
    if (idx == -1) return;

    if (strlen(complaints[idx].resolution) == 0) {
        printf("Please add resolution remarks before marking work completed.\n");
        char resolution[512];
        readNonEmptyString("Resolution remarks: ", resolution, sizeof(resolution));
        strncpy(complaints[idx].resolution, resolution, sizeof(complaints[idx].resolution) - 1);
    }

    char oldStatus[32];
    strncpy(oldStatus, complaints[idx].status, sizeof(oldStatus) - 1);
    oldStatus[sizeof(oldStatus)-1] = '\0';

    strcpy(complaints[idx].status, STATUS_RESOLVED);
    getCurrentTimestamp(complaints[idx].resolved_at, sizeof(complaints[idx].resolved_at));
    saveComplaints();

    addHistory(id, "RESOLVED", oldStatus, STATUS_RESOLVED,
               members[memberIdx].username, "GROUP_MEMBER", "Work completed and marked resolved by team member");
    printf("Complaint %s marked as RESOLVED. Awaiting leader/admin verification.\n", id);
}

void memberViewHistory(int memberIdx) {
    char id[16];
    readNonEmptyString("\nEnter Complaint ID: ", id, sizeof(id));
    int idx = findComplaintIndex(id);
    if (idx == -1) { printf("Complaint not found.\n"); return; }
    if (strcmp(complaints[idx].member_id, members[memberIdx].member_id) != 0) {
        printf("Access denied: this complaint is not assigned to you.\n");
        return;
    }
    printHistoryForComplaint(id);
}

void memberMenu(int memberIdx) {
    int running = 1;
    while (running) {
        clearScreenSoft();
        printf("=== GROUP MEMBER DASHBOARD (%s | Group %s) ===\n",
               members[memberIdx].name, members[memberIdx].group_id);
        printf(" 1. View My Complaints\n");
        printf(" 2. View Complaint Details\n");
        printf(" 3. Start Investigation\n");
        printf(" 4. Update Progress\n");
        printf(" 5. Add Findings\n");
        printf(" 6. Add Action/Work Details\n");
        printf(" 7. Add Resolution Remarks\n");
        printf(" 8. Mark Work Completed\n");
        printf(" 9. View History\n");
        printf("10. Logout\n");

        int choice = readIntInRange("Choose an option: ", 1, 10);
        switch (choice) {
            case 1: memberViewMyComplaints(memberIdx); break;
            case 2: memberViewComplaintDetails(memberIdx); break;
            case 3: memberStartInvestigation(memberIdx); break;
            case 4: memberUpdateProgress(memberIdx); break;
            case 5: memberAddFindings(memberIdx); break;
            case 6: memberAddActionDetails(memberIdx); break;
            case 7: memberAddResolutionRemarks(memberIdx); break;
            case 8: memberMarkWorkCompleted(memberIdx); break;
            case 9: memberViewHistory(memberIdx); break;
            case 10: running = 0; printf("Logging out...\n"); break;
        }
        if (running) pause_screen();
    }
}
