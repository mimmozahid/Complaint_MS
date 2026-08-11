# City Complaint Management System

A menu-driven **C99/ANSI C** CLI application for managing city complaints,
with **all data stored in plain CSV files** and parsed using `strtok()`.

No databases, no JSON/XML, no binary files — just CSV + `strtok()`, as required.

---

## 1. Files in this delivery

```
complaint_system.c      -- complete C source code (single file, ~2,480 lines)
admins.csv               -- sample admin account
citizens.csv              -- sample citizens (auto-populated from sample complaints)
complaints.csv             -- sample complaints in different workflow stages
groups.csv                  -- sample investigation group
team_leaders.csv              -- sample group leader account
team_members.csv               -- sample group member account
complaint_history.csv           -- audit trail for the sample complaints
categories.csv                   -- default complaint categories
README.md                         -- this file
```

If you delete the CSV files, the program will recreate them automatically
(with headers, a default admin, and one sample group/leader/member) the
next time it runs — see **First-Run Setup** below.

---

## 2. Compiling

Requires only a standard C compiler (GCC or any C99-compatible compiler).

```bash
gcc -std=c99 -Wall -Wextra -o complaint_system complaint_system.c
```

This compiles cleanly with **zero warnings** under `-Wall -Wextra`.
Works the same way on Linux, macOS, and Windows (MinGW/GCC).

Run it with:

```bash
./complaint_system        # Linux/macOS
complaint_system.exe      # Windows
```

Run it from the same folder as the CSV files (or an empty folder — the
program will create fresh CSV files there on first run).

---

## 3. Sample login credentials

| Role          | Username | Password    | Belongs to        |
|---------------|----------|-------------|--------------------|
| Administrator | `admin`  | `admin123`  | —                  |
| Group Leader  | `leader1`| `leader123` | Group G001 (Roads and Infrastructure) |
| Group Member  | `member1`| `member123` | Group G001, reports to leader1 |

Citizens do **not** log in — they submit and track complaints anonymously
using the Complaint ID they are given (e.g. `CMP-000001`).

The sample `complaints.csv` includes three complaints already seeded in
different stages of the workflow (`SUBMITTED`, and two `ACCEPTED`) so you
can immediately explore the different dashboards.

---

## 4. Data model / CSV files

Every table is a plain CSV file with a header row. Empty fields (e.g. an
unset `resolved_at` timestamp) are preserved correctly — the loader
pre-processes each line so that `strtok()` (which normally collapses
consecutive delimiters) never silently swallows an empty column.

```
admins.csv:            admin_id,username,password,name,email,phone,status
citizens.csv:           citizen_id,name,email,phone
groups.csv:              group_id,group_name,description,leader_id,status
team_leaders.csv:         leader_id,username,password,name,email,phone,group_id,status
team_members.csv:          member_id,username,password,name,email,phone,group_id,leader_id,status
complaints.csv:              complaint_id,citizen_name,citizen_email,citizen_phone,category,
                               description,priority,status,group_id,member_id,findings,
                               resolution,submitted_at,assigned_at,accepted_at,resolved_at,closed_at
complaint_history.csv:          history_id,complaint_id,action,old_status,new_status,
                                  performed_by,performed_role,timestamp,remarks
categories.csv:                   category_id,category_name,status
```

Note: `complaints.csv` extends the originally suggested format with three
extra columns — `member_id`, `findings`, and `resolution` — since these
are required for the Group Leader → Group Member workflow to actually
function (tracking who a complaint is assigned to, and recording
investigation findings/resolution text). Everything is still plain CSV,
still parsed with `strtok()`.

Every save operation writes to a `*.tmp` file first and then atomically
renames it over the real file, so a crash or full disk never leaves a
half-written CSV behind.

---

## 5. Complaint workflow

```
Citizen submits            -> SUBMITTED
Admin assigns to a group   -> ASSIGNED
Leader accepts             -> ACCEPTED
Leader assigns to a member -> UNDER_INVESTIGATION
Member starts investigation-> IN_PROGRESS
Member/Leader resolves     -> RESOLVED
Admin verifies             -> VERIFIED
Admin closes                -> CLOSED

Admin can reopen a CLOSED complaint -> REOPENED
(a REOPENED complaint can be assigned to a group again, same as SUBMITTED)
```

Every transition is written to `complaint_history.csv` with who performed
it, their role, a timestamp, and remarks.

---

## 6. Testing the complete workflow

Start the program (`./complaint_system`) and follow along. You can use the
seeded `CMP-000003` complaint (currently `SUBMITTED`, unassigned) to walk
through the entire flow from scratch:

1. **Main Menu → 2. Track Complaint** → enter `CMP-000003` to see its
   current (unassigned) state.
2. **Main Menu → 3. Staff Login → 1. Administrator** (`admin` / `admin123`)
   → **10. Assign Complaint to Group** → `CMP-000003` → `G001`.
3. Logout, then **Staff Login → 2. Group Leader** (`leader1` / `leader123`)
   → **2. Accept Complaint** → `CMP-000003`.
4. Still as leader → **4. Assign Complaint to Member** → `CMP-000003` →
   `M001`.
5. Logout, then **Staff Login → 3. Group Member** (`member1` / `member123`)
   → **3. Start Investigation** → `CMP-000003`.
6. As member → **5. Add Findings**, **7. Add Resolution Remarks**, then
   **8. Mark Work Completed** → `CMP-000003`.
7. Logout, then **Staff Login → 1. Administrator** → **12. Verify
   Resolution** → `CMP-000003` → confirm with `y`.
8. As admin → **13. Close Complaint** → `CMP-000003`.
9. **Main Menu → 2. Track Complaint** → `CMP-000003` — status should now
   read `CLOSED`, with findings, resolution, and every timestamp filled
   in. Answer `y` when asked to view history to see the full audit trail.

You can also try **14. Reopen Complaint** as admin on a `CLOSED`
complaint, and confirm it goes back through the assignment flow.

To try role-based access control: log in as `leader1` (group G001) and
attempt to accept a complaint belonging to a different group — the
system will refuse with "Access denied: this complaint does not belong
to your group." The same restriction applies to group members and
complaints not assigned to them.

---

## 7. Notes on implementation choices

- **Fixed-size in-memory arrays** (not linked lists) are used for
  simplicity, per the "beginner-friendly, don't over-engineer" guidance.
  Capacities are generous `#define` constants near the top of the file
  and can be raised if needed.
- **IDs** (`CMP-000001`, `A001`, `G001`, `L001`, `M001`, `H000001`,
  `CAT001`, `C000001`) are generated by scanning the highest numeric
  suffix currently in use and adding one, so they stay unique even if
  records are edited out of order.
- **Usernames** are checked for uniqueness across all three staff roles
  (admin/leader/member) combined, since usernames are how a person is
  identified at the login prompt.
- Because this is a simple `strtok()`-based CSV parser with no quoting,
  any commas or newlines a user types into a free-text field (name,
  description, findings, etc.) are automatically converted to
  semicolons/spaces before being saved, so the CSV structure is never
  broken by user input.
