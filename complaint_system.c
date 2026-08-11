#include "header.h"

/* Global in-memory storage definitions */
Admin       admins[MAX_ADMINS];
int         adminCount = 0;

Citizen     citizens[MAX_CITIZENS];
int         citizenCount = 0;

Complaint   complaints[MAX_COMPLAINTS];
int         complaintCount = 0;

Group       groups[MAX_GROUPS];
int         groupCount = 0;

TeamLeader  leaders[MAX_LEADERS];
int         leaderCount = 0;

TeamMember  members[MAX_MEMBERS];
int         memberCount = 0;

History     historyLog[MAX_HISTORY];
int         historyCount = 0;

Category    categories[MAX_CATEGORIES];
int         categoryCount = 0;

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

    int needsSave = 0;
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

        if (strncmp(m.username, "XOR:", 4) != 0 || strncmp(m.password, "XOR:", 4) != 0) {
            needsSave = 1;
        }

        /* Decrypt username and password using ExOR method */
        char decUser[128], decPass[128];
        xorDecrypt(m.username, decUser, sizeof(decUser));
        xorDecrypt(m.password, decPass, sizeof(decPass));
        strncpy(m.username, decUser, sizeof(m.username) - 1);
        strncpy(m.password, decPass, sizeof(m.password) - 1);

        members[memberCount++] = m;
    }
    fclose(f);
    if (needsSave) {
        saveTeamMembers();
    }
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
