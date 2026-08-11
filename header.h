#ifndef header_h
#define header_h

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
extern Admin       admins[MAX_ADMINS];
extern int         adminCount;

extern Citizen     citizens[MAX_CITIZENS];
extern int         citizenCount;

extern Complaint   complaints[MAX_COMPLAINTS];
extern int         complaintCount;

extern Group       groups[MAX_GROUPS];
extern int         groupCount;

extern TeamLeader  leaders[MAX_LEADERS];
extern int         leaderCount;

extern TeamMember  members[MAX_MEMBERS];
extern int         memberCount;

extern History     historyLog[MAX_HISTORY];
extern int         historyCount;

extern Category    categories[MAX_CATEGORIES];
extern int         categoryCount;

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
int usernameTakenAnyStaff(const char *username);

/* ---- History logging ---- */
void addHistory(const char *complaintId, const char *action, const char *oldStatus,
                 const char *newStatus, const char *performedBy, const char *performedRole,
                 const char *remarks);
void printHistoryForComplaint(const char *complaintId);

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

#endif