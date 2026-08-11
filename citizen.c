#include "header.h"




void printComplaintTableHeader(void) {
    printf("%-12s %-18s %-14s %-10s %-22s %-8s\n",
           "ID", "Citizen", "Category", "Priority", "Status", "Group");
    printf("--------------------------------------------------------------------------------------\n");
}

void printComplaintRow(const Complaint *c) {
    printf("%-12s %-18.18s %-14.14s %-10s %-22s %-8s\n",
           c->complaint_id, c->citizen_name, c->category, c->priority, c->status, c->group_id);
}

void printComplaintFull(const Complaint *c) {
    printf("\n----------------------------------------------------------------------\n");
    printf("Complaint ID     : %s\n", c->complaint_id);
    printf("Citizen Name     : %s\n", c->citizen_name);
    printf("Citizen Email    : %s\n", c->citizen_email);
    printf("Citizen Phone    : %s\n", c->citizen_phone);
    printf("Category         : %s\n", c->category);
    printf("Description      : %s\n", c->description);
    printf("Priority         : %s\n", c->priority);
    printf("Status           : %s\n", c->status);
    printf("Assigned Group   : %s\n", c->group_id);
    printf("Assigned Member  : %s\n", c->member_id);
    printf("Findings         : %s\n", strlen(c->findings) ? c->findings : "(none yet)");
    printf("Resolution       : %s\n", strlen(c->resolution) ? c->resolution : "(none yet)");
    printf("Submitted At     : %s\n", c->submitted_at);
    printf("Assigned At      : %s\n", strlen(c->assigned_at) ? c->assigned_at : "-");
    printf("Accepted At      : %s\n", strlen(c->accepted_at) ? c->accepted_at : "-");
    printf("Resolved At      : %s\n", strlen(c->resolved_at) ? c->resolved_at : "-");
    printf("Closed At        : %s\n", strlen(c->closed_at) ? c->closed_at : "-");
    printf("----------------------------------------------------------------------\n");
}

void printHistoryForComplaint(const char *complaintId) {
    int found = 0;
    printf("\n%-10s %-22s %-20s %-20s %-14s %-10s\n",
           "HistID", "Action", "Old->New Status", "Timestamp", "By", "Role");
    printf("--------------------------------------------------------------------------------------------------\n");
    for (int i = 0; i < historyCount; i++) {
        if (strcmp(historyLog[i].complaint_id, complaintId) == 0) {
            found = 1;
            char transition[80];
            snprintf(transition, sizeof(transition), "%s->%s", historyLog[i].old_status, historyLog[i].new_status);
            printf("%-10s %-22.22s %-20.20s %-20s %-14.14s %-10s\n",
                   historyLog[i].history_id, historyLog[i].action, transition,
                   historyLog[i].timestamp, historyLog[i].performed_by, historyLog[i].performed_role);
            if (strlen(historyLog[i].remarks) > 0) {
                printf("    Remarks: %s\n", historyLog[i].remarks);
            }
        }
    }
    if (!found) {
        printf("(no history recorded for this complaint)\n");
    }
}


void submitComplaint(void) {
    if (complaintCount >= MAX_COMPLAINTS) {
        printf("Sorry, the system has reached its complaint storage capacity.\n");
        return;
    }

    printf("\n--- SUBMIT A NEW COMPLAINT ---\n");
    Complaint c;
    memset(&c, 0, sizeof(c));

    readNonEmptyString("Name: ", c.citizen_name, sizeof(c.citizen_name));
    readValidEmail("Email: ", c.citizen_email, sizeof(c.citizen_email));
    readNonEmptyString("Phone: ", c.citizen_phone, sizeof(c.citizen_phone));

    /* Show available categories to help the citizen, selection by number */
    if (categoryCount > 0) {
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
        if (activeCount > 0) {
            int choice = readIntInRange("Choose category: ", 1, activeCount);
            strncpy(c.category, categories[activeIdx[choice - 1]].category_name, sizeof(c.category) - 1);
        } else {
            readNonEmptyString("Category: ", c.category, sizeof(c.category));
        }
    } else {
        readNonEmptyString("Category: ", c.category, sizeof(c.category));
    }
    readNonEmptyString("Complaint Description: ", c.description, sizeof(c.description));

    /* Save/find the citizen record (kept for record-keeping purposes) */
    int found = -1;
    for (int i = 0; i < citizenCount; i++) {
        if (strcmp(citizens[i].email, c.citizen_email) == 0) { found = i; break; }
    }
    if (found == -1 && citizenCount < MAX_CITIZENS) {
        Citizen newCitizen;
        memset(&newCitizen, 0, sizeof(newCitizen));
        genCitizenId(newCitizen.citizen_id);
        strncpy(newCitizen.name, c.citizen_name, sizeof(newCitizen.name) - 1);
        strncpy(newCitizen.email, c.citizen_email, sizeof(newCitizen.email) - 1);
        strncpy(newCitizen.phone, c.citizen_phone, sizeof(newCitizen.phone) - 1);
        citizens[citizenCount++] = newCitizen;
        saveCitizens();
    }

    genComplaintId(c.complaint_id);
    strcpy(c.priority, "MEDIUM");
    strcpy(c.status, STATUS_SUBMITTED);
    strcpy(c.group_id, "NONE");
    strcpy(c.member_id, "NONE");
    getCurrentTimestamp(c.submitted_at, sizeof(c.submitted_at));

    complaints[complaintCount++] = c;
    saveComplaints();

    addHistory(c.complaint_id, "SUBMITTED", "-", STATUS_SUBMITTED, c.citizen_name, "CITIZEN",
               "Complaint submitted by citizen");

    printf("\nYour complaint has been submitted successfully!\n");
    printf("Your Complaint ID is: %s\n", c.complaint_id);
    printf("Please keep this ID safe -- you will need it to track your complaint.\n");
}

void trackComplaint(void) {
    char id[16];
    printf("\n--- TRACK COMPLAINT ---\n");
    readNonEmptyString("Enter your Complaint ID (e.g. CMP-000001): ", id, sizeof(id));

    int idx = findComplaintIndex(id);
    if (idx == -1) {
        printf("No complaint found with ID '%s'.\n", id);
        return;
    }
    printComplaintFull(&complaints[idx]);

    char viewHist[8];
    readOptionalString("View full history for this complaint? (y/n): ", viewHist, sizeof(viewHist));
    if (viewHist[0] == 'y' || viewHist[0] == 'Y') {
        printHistoryForComplaint(id);
    }
}
