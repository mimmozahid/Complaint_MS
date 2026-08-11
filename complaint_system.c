/* =====================================================================
 * CITY COMPLAINT MANAGEMENT SYSTEM
 * ---------------------------------------------------------------------
 * A menu-driven CLI application written in C99/ANSI C.
 * All persistent data is stored in plain CSV files and parsed using
 * strtok(), as required. No databases, no JSON/XML, no binary files.
 *
 * Roles:
 *   1. Citizen        - no login, submits & tracks complaints
 *   2. Administrator   - full control over the system
 *   3. Group Leader     - manages complaints for their own group
 *   4. Group Member     - investigates complaints assigned to them
 *
 * Compile with:
 *   gcc -std=c99 -Wall -Wextra -o complaint_system complaint_system.c
 *
 * Run with:
 *   ./complaint_system
 * =====================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

/* ---------------------------------------------------------------------
 * FILE NAMES (all CSV, all in the current working directory)
 * --------------------------------------------------------------------- */
#define ADMIN_FILE      "admins.csv"
#define CITIZEN_FILE    "citizens.csv"
#define COMPLAINT_FILE  "complaints.csv"
#define GROUP_FILE      "groups.csv"
#define LEADER_FILE     "team_leaders.csv"
#define MEMBER_FILE     "team_members.csv"
#define HISTORY_FILE    "complaint_history.csv"
#define CATEGORY_FILE   "categories.csv"

/* ---------------------------------------------------------------------
 * ARRAY CAPACITY LIMITS (simple fixed-size arrays -- beginner friendly)
 * --------------------------------------------------------------------- */
#define MAX_ADMINS      50
#define MAX_CITIZENS    2000
#define MAX_COMPLAINTS  2000
#define MAX_GROUPS      50
#define MAX_LEADERS     50
#define MAX_MEMBERS     300
#define MAX_HISTORY     8000
#define MAX_CATEGORIES  50

#define LINE_LEN   4096
#define SMALL_LEN  64

/* strtok() treats runs of consecutive delimiters as a single delimiter,
 * which means it silently SKIPS empty fields (e.g. two commas in a row
 * for an unset "findings,resolution" pair). Left unhandled, this shifts
 * every following column. EMPTY_MARKER is inserted in place of any
 * empty CSV field before tokenizing so strtok() always sees real
 * (non-empty) tokens; GET_FIELD then converts the marker back to an
 * empty string. See expandEmptyFields() below. */
#define EMPTY_MARKER "\x01"

/* ---------------------------------------------------------------------
 * DATA STRUCTURES
 * --------------------------------------------------------------------- */

typedef struct {
    char admin_id[16];
    char username[64];
    char password[64];
    char name[128];
    char email[128];
    char phone[32];
    char status[16];   /* ACTIVE / INACTIVE */
} Admin;

typedef struct {
    char citizen_id[16];
    char name[128];
    char email[128];
    char phone[32];
} Citizen;

typedef struct {
    char group_id[16];
    char group_name[128];
    char description[256];
    char leader_id[16];   /* "NONE" if unassigned */
    char status[16];      /* ACTIVE / INACTIVE */
} Group;

typedef struct {
    char leader_id[16];
    char username[64];
    char password[64];
    char name[128];
    char email[128];
    char phone[32];
    char group_id[16];
    char status[16];      /* ACTIVE / INACTIVE */
} TeamLeader;

typedef struct {
    char member_id[16];
    char username[64];
    char password[64];
    char name[128];
    char email[128];
    char phone[32];
    char group_id[16];
    char leader_id[16];
    char status[16];      /* ACTIVE / INACTIVE */
} TeamMember;

/* NOTE: the complaint record extends the "suggested" format with a few
 * extra columns (member_id, findings, resolution) which are required
 * for the workflow to actually function end to end. Everything is
 * still plain CSV parsed with strtok(). */
typedef struct {
    char complaint_id[16];
    char citizen_name[128];
    char citizen_email[128];
    char citizen_phone[32];
    char category[64];
    char description[512];
    char priority[16];     /* LOW / MEDIUM / HIGH / CRITICAL */
    char status[32];       /* workflow status, see STATUS_* constants */
    char group_id[16];     /* "NONE" until assigned */
    char member_id[16];    /* "NONE" until assigned to a member */
    char findings[512];
    char resolution[512];
    char submitted_at[32];
    char assigned_at[32];
    char accepted_at[32];
    char resolved_at[32];
    char closed_at[32];
} Complaint;

typedef struct {
    char history_id[16];
    char complaint_id[16];
    char action[64];
    char old_status[32];
    char new_status[32];
    char performed_by[64];
    char performed_role[32];
    char timestamp[32];
    char remarks[256];
} History;

typedef struct {
    char category_id[16];
    char category_name[64];
    char status[16];
} Category;

/* ---------------------------------------------------------------------
 * WORKFLOW STATUS CONSTANTS
 * --------------------------------------------------------------------- */
#define STATUS_SUBMITTED            "SUBMITTED"
#define STATUS_ASSIGNED             "ASSIGNED"
#define STATUS_ACCEPTED             "ACCEPTED"
#define STATUS_UNDER_INVESTIGATION  "UNDER_INVESTIGATION"
#define STATUS_IN_PROGRESS          "IN_PROGRESS"
#define STATUS_RESOLVED             "RESOLVED"
#define STATUS_VERIFIED             "VERIFIED"
#define STATUS_CLOSED               "CLOSED"
#define STATUS_REOPENED             "REOPENED"

/* ---------------------------------------------------------------------
 * GLOBAL IN-MEMORY TABLES
 * --------------------------------------------------------------------- */
static Admin       admins[MAX_ADMINS];
static int         adminCount = 0;

static Citizen     citizens[MAX_CITIZENS];
static int         citizenCount = 0;

static Complaint   complaints[MAX_COMPLAINTS];
static int         complaintCount = 0;

static Group       groups[MAX_GROUPS];
static int         groupCount = 0;

static TeamLeader  leaders[MAX_LEADERS];
static int         leaderCount = 0;

static TeamMember  members[MAX_MEMBERS];
static int         memberCount = 0;

static History      historyLog[MAX_HISTORY];
static int         historyCount = 0;

static Category     categories[MAX_CATEGORIES];
static int         categoryCount = 0;

/* =====================================================================
 * FUNCTION PROTOTYPES
 * ===================================================================== */

/* ---- Generic helpers ---- */
void trimNewline(char *str);
void readLine(char *buffer, int size);
int  readIntInRange(const char *prompt, int minVal, int maxVal);
void readNonEmptyString(const char *prompt, char *buffer, int size);
void readOptionalString(const char *prompt, char *buffer, int size);
int  isValidEmail(const char *email);
void readValidEmail(const char *prompt, char *buffer, int size);
void sanitizeForCSV(char *str);
void expandEmptyFields(char *dest, const char *src, size_t destSize);
void getCurrentTimestamp(char *buffer, int size);
int  fileExists(const char *filename);
void pause_screen(void);
void clearScreen(void);
void clearScreenSoft(void);
void toUpperStr(char *s);
void xorEncrypt(const char *src, char *dest, size_t destSize);
void xorDecrypt(const char *src, char *dest, size_t destSize);

/* ---- First run setup ---- */
void ensureFilesExist(void);

/* ---- Load functions ---- */
void loadAdmins(void);
void loadCitizens(void);
void loadComplaints(void);
void loadGroups(void);
void loadTeamLeaders(void);
void loadTeamMembers(void);
void loadHistory(void);
void loadCategories(void);
void loadAllData(void);

/* ---- Save functions (rewrite whole CSV via temp file + rename) ---- */
void saveAdmins(void);
void saveCitizens(void);
void saveComplaints(void);
void saveGroups(void);
void saveTeamLeaders(void);
void saveTeamMembers(void);
void saveHistory(void);
void saveCategories(void);

/* ---- ID generation ---- */
void genAdminId(char *out);
void genCitizenId(char *out);
void genComplaintId(char *out);
void genGroupId(char *out);
void genLeaderId(char *out);
void genMemberId(char *out);
void genHistoryId(char *out);
void genCategoryId(char *out);

/* ---- Lookup helpers ---- */
int findComplaintIndex(const char *id);
int findGroupIndex(const char *id);
int findLeaderIndex(const char *id);
int findMemberIndex(const char *id);
int findCategoryIndexByName(const char *name);
int usernameTakenAdmin(const char *username);
int usernameTakenLeader(const char *username);
int usernameTakenMember(const char *username);

/* ---- History logging ---- */
void addHistory(const char *complaintId, const char *action, const char *oldStatus,
                 const char *newStatus, const char *performedBy, const char *performedRole,
                 const char *remarks);

/* ---- Authentication ---- */
int loginAdmin(void);
int loginLeader(void);
int loginMember(void);

/* ---- Citizen actions ---- */
void submitComplaint(void);
void trackComplaint(void);

/* ---- Display helpers ---- */
void printComplaintRow(const Complaint *c);
void printComplaintFull(const Complaint *c);
void printComplaintTableHeader(void);

/* ---- Admin dashboard ---- */
void adminMenu(int adminIdx);
void adminViewAllComplaints(void);
void adminSearchComplaint(void);
void adminFilterComplaints(void);
void adminViewComplaintDetails(void);
void adminSetCategory(void);
void adminSetPriority(void);
void adminManageGroups(void);
void adminManageTeamLeaders(void);
void adminManageTeamMembers(void);
void adminRegisterInvestigationOfficer(void);
void addOfficersToGroup(const char *targetGroupId);
void adminGroupOfficersToTeam(void);
void adminAssignComplaintToGroup(void);
void adminReassignComplaint(void);
void adminVerifyResolution(void);
void adminCloseComplaint(void);
void adminReopenComplaint(void);
void adminViewComplaintHistory(void);
void adminGenerateReports(void);

/* ---- Group leader dashboard ---- */
void leaderMenu(int leaderIdx);
void leaderViewGroupComplaints(int leaderIdx);
void leaderAcceptComplaint(int leaderIdx);
void leaderViewAcceptedComplaints(int leaderIdx);
void leaderAssignComplaintToMember(int leaderIdx);
void leaderViewTeamMembers(int leaderIdx);
void leaderUpdateInvestigation(int leaderIdx);
void leaderAddFindings(int leaderIdx);
void leaderAddResolutionDetails(int leaderIdx);
void leaderMarkResolved(int leaderIdx);
void leaderViewHistory(int leaderIdx);

/* ---- Group member dashboard ---- */
void memberMenu(int memberIdx);
void memberViewMyComplaints(int memberIdx);
void memberViewComplaintDetails(int memberIdx);
void memberStartInvestigation(int memberIdx);
void memberUpdateProgress(int memberIdx);
void memberAddFindings(int memberIdx);
void memberAddActionDetails(int memberIdx);
void memberAddResolutionRemarks(int memberIdx);
void memberMarkWorkCompleted(int memberIdx);
void memberViewHistory(int memberIdx);

/* ---- Main menu ---- */
void mainMenu(void);

/* =====================================================================
 * GENERIC HELPER FUNCTION IMPLEMENTATIONS
 * ===================================================================== */

/* Remove trailing \n and \r characters left by fgets() */
void trimNewline(char *str) {
    int len = (int)strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

/* Safely read one line of input using fgets(), stripping the newline. */
void readLine(char *buffer, int size) {
    if (fgets(buffer, size, stdin) != NULL) {
        trimNewline(buffer);
    } else {
        /* EOF or error: clear the error flag and return empty string */
        clearerr(stdin);
        buffer[0] = '\0';
    }
}

/* Prompt repeatedly until the user enters an integer within [minVal, maxVal]. */
int readIntInRange(const char *prompt, int minVal, int maxVal) {
    char buf[SMALL_LEN];
    long val;
    char *endptr;
    while (1) {
        printf("%s", prompt);
        readLine(buf, sizeof(buf));
        if (strlen(buf) == 0) {
            printf("Input cannot be empty. Please try again.\n");
            continue;
        }
        val = strtol(buf, &endptr, 10);
        if (*endptr == '\0' && val >= minVal && val <= maxVal) {
            return (int) val;
        }
        printf("Invalid choice. Please enter a number between %d and %d.\n", minVal, maxVal);
    }
}

/* Prompt repeatedly until the user enters a non-empty string. */
void readNonEmptyString(const char *prompt, char *buffer, int size) {
    while (1) {
        printf("%s", prompt);
        readLine(buffer, size);
        sanitizeForCSV(buffer);
        if (strlen(buffer) > 0) {
            return;
        }
        printf("Input cannot be empty. Please try again.\n");
    }
}

/* Prompt once; empty input is allowed (used for optional fields / edits). */
void readOptionalString(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);
    readLine(buffer, size);
    sanitizeForCSV(buffer);
}

/* Validates if an email address is valid and ends with @gmail.com or @diu.edu.bd */
int isValidEmail(const char *email) {
    if (!email) return 0;
    size_t len = strlen(email);
    if (len == 0) return 0;

    const char *at = strchr(email, '@');
    if (!at) return 0;

    /* Must have a prefix before '@' */
    if (at == email) return 0;

    /* Ensure only one '@' symbol exists */
    if (strchr(at + 1, '@') != NULL) return 0;

    /* Convert domain to lowercase for case-insensitive matching */
    char domainLower[128];
    size_t dLen = strlen(at);
    if (dLen >= sizeof(domainLower)) return 0;

    for (size_t i = 0; i < dLen; i++) {
        domainLower[i] = (char) tolower((unsigned char)at[i]);
    }
    domainLower[dLen] = '\0';

    if (strcmp(domainLower, "@gmail.com") == 0 || strcmp(domainLower, "@diu.edu.bd") == 0) {
        return 1;
    }

    return 0;
}

/* Prompt repeatedly until the user enters a valid email ending with @gmail.com or @diu.edu.bd */
void readValidEmail(const char *prompt, char *buffer, int size) {
    while (1) {
        readNonEmptyString(prompt, buffer, size);
        if (isValidEmail(buffer)) {
            return;
        }
        printf("Invalid email format! Email must be non-empty and end with @gmail.com or @diu.edu.bd.\n");
    }
}

/* Since our CSV parser is a simple strtok()-based parser (no quoting),
 * we must not allow raw commas or newlines inside stored fields.
 * Commas are converted to semicolons so the file stays well-formed. */
void sanitizeForCSV(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == ',') str[i] = ';';
        if (str[i] == '\n' || str[i] == '\r') str[i] = ' ';
    }
}

/* Rewrites src into dest, inserting EMPTY_MARKER wherever a CSV field is
 * empty (a comma immediately followed by another comma, or a comma at
 * the very start/end of the line). This lets strtok() -- which normally
 * collapses consecutive delimiters -- correctly preserve empty fields
 * instead of silently skipping them and shifting every later column. */
void expandEmptyFields(char *dest, const char *src, size_t destSize) {
    size_t n = strlen(src);
    size_t j = 0;

    /* Leading empty field: line starts with a comma (or is empty) */
    if (n == 0 || src[0] == ',') {
        if (j + 1 < destSize) dest[j++] = EMPTY_MARKER[0];
    }

    for (size_t i = 0; i < n && j + 2 < destSize; i++) {
        dest[j++] = src[i];
        if (src[i] == ',' && (i + 1 == n || src[i + 1] == ',')) {
            dest[j++] = EMPTY_MARKER[0];
        }
    }
    dest[j] = '\0';
}

void getCurrentTimestamp(char *buffer, int size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t != NULL) {
        strftime(buffer, size, "%Y-%m-%d %H:%M:%S", t);
    } else {
        snprintf(buffer, size, "UNKNOWN");
    }
}

int fileExists(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (f != NULL) {
        fclose(f);
        return 1;
    }
    return 0;
}

void clearScreen(void) {
#if defined(_WIN32) || defined(_WIN64)
    system("cls");
#else
    printf("\033[H\033[2J");
    fflush(stdout);
#endif
}

void pause_screen(void) {
    printf("\nPress ENTER to continue...");
    char buf[SMALL_LEN];
    readLine(buf, sizeof(buf));
    clearScreen();
}

void clearScreenSoft(void) {
    clearScreen();
}

void toUpperStr(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        s[i] = (char) toupper((unsigned char) s[i]);
    }
}

/* =====================================================================
 * XOR (ExOR) CIPHER FOR USERNAME & PASSWORD ENCRYPTION / DECRYPTION
 * ===================================================================== */
#define XOR_SECRET_KEY "CITY_GOV_XOR_SECRET_KEY_2026"

void xorEncrypt(const char *src, char *dest, size_t destSize) {
    if (!src || !dest || destSize == 0) return;
    size_t keyLen = strlen(XOR_SECRET_KEY);
    size_t srcLen = strlen(src);
    size_t outIdx = 0;

    for (size_t i = 0; i < srcLen && (outIdx + 2) < destSize; i++) {
        unsigned char c = (unsigned char)src[i] ^ (unsigned char)XOR_SECRET_KEY[i % keyLen];
        snprintf(dest + outIdx, destSize - outIdx, "%02X", c);
        outIdx += 2;
    }
    dest[outIdx] = '\0';
}

void xorDecrypt(const char *src, char *dest, size_t destSize) {
    if (!src || !dest || destSize == 0) return;

    const char *hexStr = src;
    if (strncmp(src, "XOR:", 4) == 0) {
        hexStr = src + 4;
    } else {
        /* Legacy un-encrypted plain text fallback */
        strncpy(dest, src, destSize - 1);
        dest[destSize - 1] = '\0';
        return;
    }

    size_t inLen = strlen(hexStr);
    if (inLen == 0 || inLen % 2 != 0) {
        strncpy(dest, src, destSize - 1);
        dest[destSize - 1] = '\0';
        return;
    }

    size_t keyLen = strlen(XOR_SECRET_KEY);
    size_t outIdx = 0;

    for (size_t i = 0; i < inLen && (outIdx + 1) < destSize; i += 2) {
        char hexBuf[3] = { hexStr[i], hexStr[i+1], '\0' };
        char *endptr = NULL;
        unsigned long val = strtoul(hexBuf, &endptr, 16);
        if (*endptr != '\0') {
            strncpy(dest, src, destSize - 1);
            dest[destSize - 1] = '\0';
            return;
        }
        unsigned char c = (unsigned char)val ^ (unsigned char)XOR_SECRET_KEY[outIdx % keyLen];
        dest[outIdx++] = (char)c;
    }
    dest[outIdx] = '\0';
}

/* =====================================================================
 * FIRST-RUN SETUP
 * If any CSV file does not exist yet, create it with the correct
 * header row (and, for a few files, some useful sample data so the
 * system can be tested immediately).
 * ===================================================================== */
void ensureFilesExist(void) {
    FILE *f;

    /* admins.csv -- default admin: admin / admin123 */
    if (!fileExists(ADMIN_FILE)) {
        f = fopen(ADMIN_FILE, "w");
        if (f) {
            char u[128], p[128];
            xorEncrypt("admin", u, sizeof(u));
            xorEncrypt("admin123", p, sizeof(p));
            fprintf(f, "admin_id,username,password,name,email,phone,status\n");
            fprintf(f, "A001,XOR:%s,XOR:%s,System Administrator,admin@city.gov,0100000000,ACTIVE\n", u, p);
            fclose(f);
        }
    }

    /* citizens.csv -- header only, citizens are created as complaints come in */
    if (!fileExists(CITIZEN_FILE)) {
        f = fopen(CITIZEN_FILE, "w");
        if (f) {
            fprintf(f, "citizen_id,name,email,phone\n");
            fclose(f);
        }
    }

    /* groups.csv -- one sample group */
    if (!fileExists(GROUP_FILE)) {
        f = fopen(GROUP_FILE, "w");
        if (f) {
            fprintf(f, "group_id,group_name,description,leader_id,status\n");
            fprintf(f, "G001,Roads and Infrastructure,Handles road; pothole and infrastructure issues,L001,ACTIVE\n");
            fclose(f);
        }
    }

    /* team_leaders.csv -- sample leader: leader1 / leader123, belongs to G001 */
    if (!fileExists(LEADER_FILE)) {
        f = fopen(LEADER_FILE, "w");
        if (f) {
            char u[128], p[128];
            xorEncrypt("leader1", u, sizeof(u));
            xorEncrypt("leader123", p, sizeof(p));
            fprintf(f, "leader_id,username,password,name,email,phone,group_id,status\n");
            fprintf(f, "L001,XOR:%s,XOR:%s,Karim Hasan,leader1@city.gov,0111111111,G001,ACTIVE\n", u, p);
            fclose(f);
        }
    }

    /* team_members.csv -- sample member: member1 / member123, belongs to G001/L001 */
    if (!fileExists(MEMBER_FILE)) {
        f = fopen(MEMBER_FILE, "w");
        if (f) {
            char u[128], p[128];
            xorEncrypt("member1", u, sizeof(u));
            xorEncrypt("member123", p, sizeof(p));
            fprintf(f, "member_id,username,password,name,email,phone,group_id,leader_id,status\n");
            fprintf(f, "M001,XOR:%s,XOR:%s,Rafiq Islam,member1@city.gov,0122222222,G001,L001,ACTIVE\n", u, p);
            fclose(f);
        }
    }

    /* complaints.csv -- extended header (adds member_id, findings, resolution) */
    if (!fileExists(COMPLAINT_FILE)) {
        f = fopen(COMPLAINT_FILE, "w");
        if (f) {
            fprintf(f, "complaint_id,citizen_name,citizen_email,citizen_phone,category,description,"
                       "priority,status,group_id,member_id,findings,resolution,"
                       "submitted_at,assigned_at,accepted_at,resolved_at,closed_at\n");
            fclose(f);
        }
    }

    /* complaint_history.csv -- header only */
    if (!fileExists(HISTORY_FILE)) {
        f = fopen(HISTORY_FILE, "w");
        if (f) {
            fprintf(f, "history_id,complaint_id,action,old_status,new_status,performed_by,"
                       "performed_role,timestamp,remarks\n");
            fclose(f);
        }
    }

    /* categories.csv -- a handful of common city-complaint categories */
    if (!fileExists(CATEGORY_FILE)) {
        f = fopen(CATEGORY_FILE, "w");
        if (f) {
            fprintf(f, "category_id,category_name,status\n");
            fprintf(f, "CAT001,Roads and Potholes,ACTIVE\n");
            fprintf(f, "CAT002,Water Supply,ACTIVE\n");
            fprintf(f, "CAT003,Electricity,ACTIVE\n");
            fprintf(f, "CAT004,Waste Management,ACTIVE\n");
            fprintf(f, "CAT005,Public Safety,ACTIVE\n");
            fprintf(f, "CAT006,Noise Complaint,ACTIVE\n");
            fprintf(f, "CAT007,Illegal Construction,ACTIVE\n");
            fprintf(f, "CAT008,Other,ACTIVE\n");
            fclose(f);
        }
    }
}

/* =====================================================================
 * LOAD FUNCTIONS
 * Every record is parsed strictly using strtok() as required.
 * Helper macro GET_FIELD() copies the next comma-separated token
 * into a destination buffer, safely handling missing trailing fields.
 * ===================================================================== */
#define GET_FIELD(dst) \
    do { \
        token = strtok(NULL, ","); \
        if (token != NULL && strcmp(token, EMPTY_MARKER) != 0) { \
            strncpy((dst), token, sizeof(dst) - 1); \
            (dst)[sizeof(dst) - 1] = '\0'; \
        } else { \
            (dst)[0] = '\0'; \
        } \
    } while (0)

void loadAdmins(void) {
    adminCount = 0;
    FILE *f = fopen(ADMIN_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; } /* skip header */

    int needsSave = 0;
    while (fgets(line, sizeof(line), f) != NULL && adminCount < MAX_ADMINS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        Admin a;
        memset(&a, 0, sizeof(a));
        strncpy(a.admin_id, token, sizeof(a.admin_id) - 1);

        GET_FIELD(a.username);
        GET_FIELD(a.password);
        GET_FIELD(a.name);
        GET_FIELD(a.email);
        GET_FIELD(a.phone);
        GET_FIELD(a.status);

        if (strncmp(a.username, "XOR:", 4) != 0 || strncmp(a.password, "XOR:", 4) != 0) {
            needsSave = 1;
        }

        /* Decrypt username and password using ExOR method */
        char decUser[128], decPass[128];
        xorDecrypt(a.username, decUser, sizeof(decUser));
        xorDecrypt(a.password, decPass, sizeof(decPass));
        strncpy(a.username, decUser, sizeof(a.username) - 1);
        strncpy(a.password, decPass, sizeof(a.password) - 1);

        admins[adminCount++] = a;
    }
    fclose(f);
    if (needsSave) {
        saveAdmins();
    }
}

void loadCitizens(void) {
    citizenCount = 0;
    FILE *f = fopen(CITIZEN_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    while (fgets(line, sizeof(line), f) != NULL && citizenCount < MAX_CITIZENS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        Citizen c;
        memset(&c, 0, sizeof(c));
        strncpy(c.citizen_id, token, sizeof(c.citizen_id) - 1);

        GET_FIELD(c.name);
        GET_FIELD(c.email);
        GET_FIELD(c.phone);

        citizens[citizenCount++] = c;
    }
    fclose(f);
}

void loadGroups(void) {
    groupCount = 0;
    FILE *f = fopen(GROUP_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    while (fgets(line, sizeof(line), f) != NULL && groupCount < MAX_GROUPS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        Group g;
        memset(&g, 0, sizeof(g));
        strncpy(g.group_id, token, sizeof(g.group_id) - 1);

        GET_FIELD(g.group_name);
        GET_FIELD(g.description);
        GET_FIELD(g.leader_id);
        GET_FIELD(g.status);

        groups[groupCount++] = g;
    }
    fclose(f);
}

void loadTeamLeaders(void) {
    leaderCount = 0;
    FILE *f = fopen(LEADER_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    int needsSave = 0;
    while (fgets(line, sizeof(line), f) != NULL && leaderCount < MAX_LEADERS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        TeamLeader l;
        memset(&l, 0, sizeof(l));
        strncpy(l.leader_id, token, sizeof(l.leader_id) - 1);

        GET_FIELD(l.username);
        GET_FIELD(l.password);
        GET_FIELD(l.name);
        GET_FIELD(l.email);
        GET_FIELD(l.phone);
        GET_FIELD(l.group_id);
        GET_FIELD(l.status);

        if (strncmp(l.username, "XOR:", 4) != 0 || strncmp(l.password, "XOR:", 4) != 0) {
            needsSave = 1;
        }

        /* Decrypt username and password using ExOR method */
        char decUser[128], decPass[128];
        xorDecrypt(l.username, decUser, sizeof(decUser));
        xorDecrypt(l.password, decPass, sizeof(decPass));
        strncpy(l.username, decUser, sizeof(l.username) - 1);
        strncpy(l.password, decPass, sizeof(l.password) - 1);

        leaders[leaderCount++] = l;
    }
    fclose(f);
    if (needsSave) {
        saveTeamLeaders();
    }
}

void loadTeamMembers(void) {
    memberCount = 0;
    FILE *f = fopen(MEMBER_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    while (fgets(line, sizeof(line), f) != NULL && memberCount < MAX_MEMBERS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        TeamMember m;
        memset(&m, 0, sizeof(m));
        strncpy(m.member_id, token, sizeof(m.member_id) - 1);

        GET_FIELD(m.username);
        GET_FIELD(m.password);
        GET_FIELD(m.name);
        GET_FIELD(m.email);
        GET_FIELD(m.phone);
        GET_FIELD(m.group_id);
        GET_FIELD(m.leader_id);
        GET_FIELD(m.status);

        /* Decrypt username and password using ExOR method */
        char decUser[128], decPass[128];
        xorDecrypt(m.username, decUser, sizeof(decUser));
        xorDecrypt(m.password, decPass, sizeof(decPass));
        strncpy(m.username, decUser, sizeof(m.username) - 1);
        strncpy(m.password, decPass, sizeof(m.password) - 1);

        members[memberCount++] = m;
    }
    fclose(f);
}

void loadComplaints(void) {
    complaintCount = 0;
    FILE *f = fopen(COMPLAINT_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    while (fgets(line, sizeof(line), f) != NULL && complaintCount < MAX_COMPLAINTS) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        Complaint c;
        memset(&c, 0, sizeof(c));
        strncpy(c.complaint_id, token, sizeof(c.complaint_id) - 1);

        GET_FIELD(c.citizen_name);
        GET_FIELD(c.citizen_email);
        GET_FIELD(c.citizen_phone);
        GET_FIELD(c.category);
        GET_FIELD(c.description);
        GET_FIELD(c.priority);
        GET_FIELD(c.status);
        GET_FIELD(c.group_id);
        GET_FIELD(c.member_id);
        GET_FIELD(c.findings);
        GET_FIELD(c.resolution);
        GET_FIELD(c.submitted_at);
        GET_FIELD(c.assigned_at);
        GET_FIELD(c.accepted_at);
        GET_FIELD(c.resolved_at);
        GET_FIELD(c.closed_at);

        complaints[complaintCount++] = c;
    }
    fclose(f);
}

void loadHistory(void) {
    historyCount = 0;
    FILE *f = fopen(HISTORY_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    while (fgets(line, sizeof(line), f) != NULL && historyCount < MAX_HISTORY) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        History h;
        memset(&h, 0, sizeof(h));
        strncpy(h.history_id, token, sizeof(h.history_id) - 1);

        GET_FIELD(h.complaint_id);
        GET_FIELD(h.action);
        GET_FIELD(h.old_status);
        GET_FIELD(h.new_status);
        GET_FIELD(h.performed_by);
        GET_FIELD(h.performed_role);
        GET_FIELD(h.timestamp);
        GET_FIELD(h.remarks);

        historyLog[historyCount++] = h;
    }
    fclose(f);
}

void loadCategories(void) {
    categoryCount = 0;
    FILE *f = fopen(CATEGORY_FILE, "r");
    if (!f) return;

    char line[LINE_LEN];
    if (fgets(line, sizeof(line), f) == NULL) { fclose(f); return; }

    while (fgets(line, sizeof(line), f) != NULL && categoryCount < MAX_CATEGORIES) {
        trimNewline(line);
        if (strlen(line) == 0) continue;

        char expanded[LINE_LEN * 2];
        expandEmptyFields(expanded, line, sizeof(expanded));

        char *token = strtok(expanded, ",");
        if (token == NULL) continue;

        Category cat;
        memset(&cat, 0, sizeof(cat));
        strncpy(cat.category_id, token, sizeof(cat.category_id) - 1);

        GET_FIELD(cat.category_name);
        GET_FIELD(cat.status);

        categories[categoryCount++] = cat;
    }
    fclose(f);
}

void loadAllData(void) {
    loadAdmins();
    loadCitizens();
    loadGroups();
    loadTeamLeaders();
    loadTeamMembers();
    loadComplaints();
    loadHistory();
    loadCategories();
}

/* =====================================================================
 * SAVE FUNCTIONS
 * Each save function rewrites the ENTIRE CSV file from the in-memory
 * array. To avoid ever leaving a corrupt/half-written file on disk
 * (e.g. if the program crashes mid-write or disk is full), we write
 * to a temporary file first and then atomically rename it over the
 * real file -- this is the "use temporary CSV files when updating
 * existing records" requirement.
 * ===================================================================== */

void saveAdmins(void) {
    const char *tmp = ADMIN_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", ADMIN_FILE); return; }
    fprintf(f, "admin_id,username,password,name,email,phone,status\n");
    for (int i = 0; i < adminCount; i++) {
        char encUser[128], encPass[128];
        char encUserPrefixed[140], encPassPrefixed[140];
        xorEncrypt(admins[i].username, encUser, sizeof(encUser));
        xorEncrypt(admins[i].password, encPass, sizeof(encPass));
        snprintf(encUserPrefixed, sizeof(encUserPrefixed), "XOR:%s", encUser);
        snprintf(encPassPrefixed, sizeof(encPassPrefixed), "XOR:%s", encPass);

        fprintf(f, "%s,%s,%s,%s,%s,%s,%s\n",
                admins[i].admin_id, encUserPrefixed, encPassPrefixed,
                admins[i].name, admins[i].email, admins[i].phone, admins[i].status);
    }
    fclose(f);
    remove(ADMIN_FILE);
    rename(tmp, ADMIN_FILE);
}

void saveCitizens(void) {
    const char *tmp = CITIZEN_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", CITIZEN_FILE); return; }
    fprintf(f, "citizen_id,name,email,phone\n");
    for (int i = 0; i < citizenCount; i++) {
        fprintf(f, "%s,%s,%s,%s\n",
                citizens[i].citizen_id, citizens[i].name, citizens[i].email, citizens[i].phone);
    }
    fclose(f);
    remove(CITIZEN_FILE);
    rename(tmp, CITIZEN_FILE);
}

void saveGroups(void) {
    const char *tmp = GROUP_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", GROUP_FILE); return; }
    fprintf(f, "group_id,group_name,description,leader_id,status\n");
    for (int i = 0; i < groupCount; i++) {
        fprintf(f, "%s,%s,%s,%s,%s\n",
                groups[i].group_id, groups[i].group_name, groups[i].description,
                groups[i].leader_id, groups[i].status);
    }
    fclose(f);
    remove(GROUP_FILE);
    rename(tmp, GROUP_FILE);
}

void saveTeamLeaders(void) {
    const char *tmp = LEADER_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", LEADER_FILE); return; }
    fprintf(f, "leader_id,username,password,name,email,phone,group_id,status\n");
    for (int i = 0; i < leaderCount; i++) {
        char encUser[128], encPass[128];
        char encUserPrefixed[140], encPassPrefixed[140];
        xorEncrypt(leaders[i].username, encUser, sizeof(encUser));
        xorEncrypt(leaders[i].password, encPass, sizeof(encPass));
        snprintf(encUserPrefixed, sizeof(encUserPrefixed), "XOR:%s", encUser);
        snprintf(encPassPrefixed, sizeof(encPassPrefixed), "XOR:%s", encPass);

        fprintf(f, "%s,%s,%s,%s,%s,%s,%s,%s\n",
                leaders[i].leader_id, encUserPrefixed, encPassPrefixed,
                leaders[i].name, leaders[i].email, leaders[i].phone,
                leaders[i].group_id, leaders[i].status);
    }
    fclose(f);
    remove(LEADER_FILE);
    rename(tmp, LEADER_FILE);
}

void saveTeamMembers(void) {
    const char *tmp = MEMBER_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", MEMBER_FILE); return; }
    fprintf(f, "member_id,username,password,name,email,phone,group_id,leader_id,status\n");
    for (int i = 0; i < memberCount; i++) {
        char encUser[128], encPass[128];
        char encUserPrefixed[140], encPassPrefixed[140];
        xorEncrypt(members[i].username, encUser, sizeof(encUser));
        xorEncrypt(members[i].password, encPass, sizeof(encPass));
        snprintf(encUserPrefixed, sizeof(encUserPrefixed), "XOR:%s", encUser);
        snprintf(encPassPrefixed, sizeof(encPassPrefixed), "XOR:%s", encPass);

        fprintf(f, "%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
                members[i].member_id, encUserPrefixed, encPassPrefixed,
                members[i].name, members[i].email, members[i].phone,
                members[i].group_id, members[i].leader_id, members[i].status);
    }
    fclose(f);
    remove(MEMBER_FILE);
    rename(tmp, MEMBER_FILE);
}

void saveComplaints(void) {
    const char *tmp = COMPLAINT_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", COMPLAINT_FILE); return; }
    fprintf(f, "complaint_id,citizen_name,citizen_email,citizen_phone,category,description,"
               "priority,status,group_id,member_id,findings,resolution,"
               "submitted_at,assigned_at,accepted_at,resolved_at,closed_at\n");
    for (int i = 0; i < complaintCount; i++) {
        Complaint *c = &complaints[i];
        fprintf(f, "%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
                c->complaint_id, c->citizen_name, c->citizen_email, c->citizen_phone,
                c->category, c->description, c->priority, c->status, c->group_id,
                c->member_id, c->findings, c->resolution, c->submitted_at,
                c->assigned_at, c->accepted_at, c->resolved_at, c->closed_at);
    }
    fclose(f);
    remove(COMPLAINT_FILE);
    rename(tmp, COMPLAINT_FILE);
}

void saveHistory(void) {
    const char *tmp = HISTORY_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", HISTORY_FILE); return; }
    fprintf(f, "history_id,complaint_id,action,old_status,new_status,performed_by,"
               "performed_role,timestamp,remarks\n");
    for (int i = 0; i < historyCount; i++) {
        History *h = &historyLog[i];
        fprintf(f, "%s,%s,%s,%s,%s,%s,%s,%s,%s\n",
                h->history_id, h->complaint_id, h->action, h->old_status, h->new_status,
                h->performed_by, h->performed_role, h->timestamp, h->remarks);
    }
    fclose(f);
    remove(HISTORY_FILE);
    rename(tmp, HISTORY_FILE);
}

void saveCategories(void) {
    const char *tmp = CATEGORY_FILE ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) { printf("ERROR: could not write %s\n", CATEGORY_FILE); return; }
    fprintf(f, "category_id,category_name,status\n");
    for (int i = 0; i < categoryCount; i++) {
        fprintf(f, "%s,%s,%s\n",
                categories[i].category_id, categories[i].category_name, categories[i].status);
    }
    fclose(f);
    remove(CATEGORY_FILE);
    rename(tmp, CATEGORY_FILE);
}

/* =====================================================================
 * ID GENERATION
 * Each ID type scans the currently loaded records for the highest
 * numeric suffix in use and returns "prefix + (max+1)". This keeps
 * IDs unique even if records are edited/loaded out of order, and
 * avoids collisions without needing a database.
 * ===================================================================== */

void genAdminId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < adminCount; i++) {
        int n = atoi(admins[i].admin_id + 1); /* skip 'A' */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "A%03d", maxNum + 1);
}

void genCitizenId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < citizenCount; i++) {
        int n = atoi(citizens[i].citizen_id + 1); /* skip 'C' */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "C%06d", maxNum + 1);
}

void genComplaintId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < complaintCount; i++) {
        int n = atoi(complaints[i].complaint_id + 4); /* skip "CMP-" */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "CMP-%06d", maxNum + 1);
}

void genGroupId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < groupCount; i++) {
        int n = atoi(groups[i].group_id + 1); /* skip 'G' */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "G%03d", maxNum + 1);
}

void genLeaderId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < leaderCount; i++) {
        int n = atoi(leaders[i].leader_id + 1); /* skip 'L' */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "L%03d", maxNum + 1);
}

void genMemberId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < memberCount; i++) {
        int n = atoi(members[i].member_id + 1); /* skip 'M' */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "M%03d", maxNum + 1);
}

void genHistoryId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < historyCount; i++) {
        int n = atoi(historyLog[i].history_id + 1); /* skip 'H' */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "H%06d", maxNum + 1);
}

void genCategoryId(char *out) {
    int maxNum = 0;
    for (int i = 0; i < categoryCount; i++) {
        int n = atoi(categories[i].category_id + 3); /* skip "CAT" */
        if (n > maxNum) maxNum = n;
    }
    snprintf(out, 16, "CAT%03d", maxNum + 1);
}

/* =====================================================================
 * LOOKUP HELPERS
 * ===================================================================== */

int findComplaintIndex(const char *id) {
    for (int i = 0; i < complaintCount; i++) {
        if (strcmp(complaints[i].complaint_id, id) == 0) return i;
    }
    return -1;
}

int findGroupIndex(const char *id) {
    for (int i = 0; i < groupCount; i++) {
        if (strcmp(groups[i].group_id, id) == 0) return i;
    }
    return -1;
}

int findLeaderIndex(const char *id) {
    for (int i = 0; i < leaderCount; i++) {
        if (strcmp(leaders[i].leader_id, id) == 0) return i;
    }
    return -1;
}

int findMemberIndex(const char *id) {
    for (int i = 0; i < memberCount; i++) {
        if (strcmp(members[i].member_id, id) == 0) return i;
    }
    return -1;
}

int findCategoryIndexByName(const char *name) {
    for (int i = 0; i < categoryCount; i++) {
        if (strcmp(categories[i].category_name, name) == 0) return i;
    }
    return -1;
}

int usernameTakenAdmin(const char *username) {
    for (int i = 0; i < adminCount; i++) {
        if (strcmp(admins[i].username, username) == 0) return 1;
    }
    return 0;
}

int usernameTakenLeader(const char *username) {
    for (int i = 0; i < leaderCount; i++) {
        if (strcmp(leaders[i].username, username) == 0) return 1;
    }
    return 0;
}

int usernameTakenMember(const char *username) {
    for (int i = 0; i < memberCount; i++) {
        if (strcmp(members[i].username, username) == 0) return 1;
    }
    return 0;
}

/* A username must be unique across ALL staff roles (admin/leader/member)
 * since usernames are how a person identifies themselves at the login
 * prompt, and we want no ambiguity. */
int usernameTakenAnyStaff(const char *username) {
    return usernameTakenAdmin(username) || usernameTakenLeader(username) || usernameTakenMember(username);
}

/* =====================================================================
 * HISTORY LOGGING
 * ===================================================================== */
void addHistory(const char *complaintId, const char *action, const char *oldStatus,
                 const char *newStatus, const char *performedBy, const char *performedRole,
                 const char *remarks) {
    if (historyCount >= MAX_HISTORY) {
        printf("WARNING: history log is full, this action was not recorded.\n");
        return;
    }
    History h;
    memset(&h, 0, sizeof(h));
    genHistoryId(h.history_id);
    strncpy(h.complaint_id, complaintId, sizeof(h.complaint_id) - 1);
    strncpy(h.action, action, sizeof(h.action) - 1);
    strncpy(h.old_status, oldStatus, sizeof(h.old_status) - 1);
    strncpy(h.new_status, newStatus, sizeof(h.new_status) - 1);
    strncpy(h.performed_by, performedBy, sizeof(h.performed_by) - 1);
    strncpy(h.performed_role, performedRole, sizeof(h.performed_role) - 1);
    getCurrentTimestamp(h.timestamp, sizeof(h.timestamp));
    strncpy(h.remarks, remarks, sizeof(h.remarks) - 1);

    historyLog[historyCount++] = h;
    saveHistory();
}

/* =====================================================================
 * AUTHENTICATION
 * Each function prompts for username/password, checks against the
 * in-memory table, and requires status == ACTIVE. Returns the index
 * of the logged-in record, or -1 if authentication failed.
 * ===================================================================== */

int loginAdmin(void) {
    char username[64], password[64];
    readNonEmptyString("Username: ", username, sizeof(username));
    readNonEmptyString("Password: ", password, sizeof(password));

    for (int i = 0; i < adminCount; i++) {
        if (strcmp(admins[i].username, username) == 0 &&
            strcmp(admins[i].password, password) == 0) {
            if (strcmp(admins[i].status, "ACTIVE") != 0) {
                printf("This admin account is INACTIVE. Contact the system owner.\n");
                return -1;
            }
            return i;
        }
    }
    printf("Invalid username or password.\n");
    return -1;
}

int loginLeader(void) {
    char username[64], password[64];
    readNonEmptyString("Username: ", username, sizeof(username));
    readNonEmptyString("Password: ", password, sizeof(password));

    for (int i = 0; i < leaderCount; i++) {
        if (strcmp(leaders[i].username, username) == 0 &&
            strcmp(leaders[i].password, password) == 0) {
            if (strcmp(leaders[i].status, "ACTIVE") != 0) {
                printf("This group leader account is INACTIVE. Contact the administrator.\n");
                return -1;
            }
            return i;
        }
    }
    printf("Invalid username or password.\n");
    return -1;
}

int loginMember(void) {
    char username[64], password[64];
    readNonEmptyString("Username: ", username, sizeof(username));
    readNonEmptyString("Password: ", password, sizeof(password));

    for (int i = 0; i < memberCount; i++) {
        if (strcmp(members[i].username, username) == 0 &&
            strcmp(members[i].password, password) == 0) {
            if (strcmp(members[i].status, "ACTIVE") != 0) {
                printf("This team member account is INACTIVE. Contact the administrator.\n");
                return -1;
            }
            return i;
        }
    }
    printf("Invalid username or password.\n");
    return -1;
}

/* =====================================================================
 * DISPLAY HELPERS
 * ===================================================================== */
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

static void printHistoryForComplaint(const char *complaintId) {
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

/* =====================================================================
 * CITIZEN ACTIONS
 * ===================================================================== */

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

/* =====================================================================
 * ADMIN DASHBOARD
 * ===================================================================== */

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
                    }
                }

                if (gChoice == 0) {
                    strcpy(leaders[lIdx].group_id, "NONE");
                    saveTeamLeaders();
                    saveGroups();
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

/* =====================================================================
 * GROUP LEADER DASHBOARD
 * A leader may only see/act on complaints belonging to their own
 * group (leaders[leaderIdx].group_id) -- this is enforced in every
 * function below by filtering on group_id.
 * ===================================================================== */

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

/* =====================================================================
 * GROUP MEMBER DASHBOARD
 * A member may only see/act on complaints where complaint.member_id
 * equals their own member_id -- enforced in every function below.
 * ===================================================================== */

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

/* =====================================================================
 * MAIN MENU / STAFF LOGIN ROUTING
 * ===================================================================== */

static void staffLogin(void) {
    printf("\n--- STAFF LOGIN ---\n");
    printf("1. Administrator\n2. Group Leader\n3. Group Member\n4. Back\n");
    int choice = readIntInRange("Choose role: ", 1, 4);

    switch (choice) {
        case 1: {
            int idx = loginAdmin();
            if (idx != -1) {
                printf("\nWelcome, %s!\n", admins[idx].name);
                adminMenu(idx);
            }
            break;
        }
        case 2: {
            int idx = loginLeader();
            if (idx != -1) {
                printf("\nWelcome, %s!\n", leaders[idx].name);
                leaderMenu(idx);
            }
            break;
        }
        case 3: {
            int idx = loginMember();
            if (idx != -1) {
                printf("\nWelcome, %s!\n", members[idx].name);
                memberMenu(idx);
            }
            break;
        }
        default: break;
    }
}

void mainMenu(void) {
    int running = 1;
    while (running) {
        clearScreenSoft();
        printf("========================================\n");
        printf("   CITY COMPLAINT MANAGEMENT SYSTEM\n");
        printf("========================================\n");
        printf("1. Submit Complaint\n");
        printf("2. Track Complaint\n");
        printf("3. Staff Login\n");
        printf("4. Exit\n");

        int choice = readIntInRange("Choose an option: ", 1, 4);
        switch (choice) {
            case 1: submitComplaint(); pause_screen(); break;
            case 2: trackComplaint(); pause_screen(); break;
            case 3: staffLogin(); break;
            case 4:
                printf("\nThank you for using the City Complaint Management System. Goodbye!\n");
                running = 0;
                break;
        }
    }
}

/* =====================================================================
 * MAIN
 * ===================================================================== */
int main(void) {
    ensureFilesExist();
    loadAllData();
    mainMenu();
    return 0;
}
