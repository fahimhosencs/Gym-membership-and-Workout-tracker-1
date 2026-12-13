#define _WIN32_WINNT 0x0501
#define _WIN32_IE 0x0500
#include <windows.h>
#include <limits.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>
#include <ctype.h>

#include "common.h"
#include "fileio.h"
#include "member.h"
#include "membership.h"
#include "workout.h"
#include "reports.h"
#include "auth.h"
#include "utils.h"

static bool guiExerciseNamesEqual(const char *left, const char *right) {
    if (!left || !right) return false;
    while (*left && *right) {
        if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) return false;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

/* Control IDs */
#define ID_TAB_CONTROL          1001
#define ID_BTN_ADD_MEMBER       1002
#define ID_BTN_DELETE_MEMBER    1003
#define ID_BTN_SEARCH_MEMBER    1004
#define ID_EDIT_SEARCH          1005
#define ID_BTN_RESET_SEARCH     1006
#define ID_LIST_MEMBERS         1007

#define ID_BTN_RENEW_PLAN       1010
#define ID_COMBO_PLANS          1011
#define ID_BTN_FILTER_ALL       1012
#define ID_BTN_FILTER_ACTIVE    1013
#define ID_BTN_FILTER_EXPIRING  1014
#define ID_BTN_FILTER_EXPIRED   1015

#define ID_BTN_LOG_WORKOUT      1020
#define ID_BTN_VIEW_PRS         1021
#define ID_LIST_WORKOUTS        1022
#define ID_EDIT_WO_EXERCISE     1023
#define ID_EDIT_WO_SETS         1024
#define ID_EDIT_WO_REPS         1025
#define ID_EDIT_WO_WEIGHT       1026
#define ID_EDIT_WO_DURATION     1027
#define ID_COMBO_WO_MEMBER      1028

#define ID_BTN_EXPORT_SUMMARY   1030
#define ID_BTN_EXPORT_MEMBER    1031
#define ID_BTN_CREATE_BACKUP    1032
#define ID_EDIT_REPORTS_VIEW    1033
#define ID_BTN_RESTORE_BACKUP   1034

/* Global State */
static GymSystem g_sys;
static HINSTANCE g_hInstance;
static HWND g_hMainWnd;
static HWND g_hTab;
static HFONT g_hFont;
static int g_currentTab = 0;
static int g_memberFilterStatus = -1; /* -1: All, 0: Active, 1: Expiring Soon, 2: Expired */
static char g_searchKeyword[64] = {0};

/* Child Window Handles per Tab */
/* Tab 0: Members */
static HWND g_hLblSearch, g_hEditSearch, g_hBtnSearch, g_hBtnResetSearch;
static HWND g_hBtnAddMember, g_hBtnDeleteMember, g_hListMembers;

/* Tab 1: Plans & Renewals */
static HWND g_hBtnFilterAll, g_hBtnFilterActive, g_hBtnFilterExpiring, g_hBtnFilterExpired;
static HWND g_hLblRenewMember, g_hComboRenewMember, g_hLblNewPlan, g_hComboPlans, g_hBtnRenew;

/* Tab 2: Workout Tracker */
static HWND g_hLblWoMember, g_hComboWoMember;
static HWND g_hLblExercise, g_hEditExercise;
static HWND g_hLblSets, g_hEditSets;
static HWND g_hLblReps, g_hEditReps;
static HWND g_hLblWeight, g_hEditWeight;
static HWND g_hLblDuration, g_hEditDuration;
static HWND g_hBtnLogWorkout, g_hBtnViewPRs, g_hListWorkouts;

/* Tab 3: Reports & Analytics */
static HWND g_hEditReports, g_hBtnExportSummary, g_hBtnExportMember;

/* Tab 4: About & Team */
static HWND g_hLblAboutHeader, g_hLblAboutTeam, g_hBtnBackup, g_hBtnRestoreBackup;

/* Parse GUI numeric fields strictly; reject blanks, junk, overflow and NaN/Inf. */
static bool parseIntField(const char *text, int minValue, int maxValue, int *out) {
    char *end = NULL;
    long value;
    if (!text || !out || text[0] == '\0') return false;
    errno = 0;
    value = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE ||
        value < minValue || value > maxValue) return false;
    *out = (int)value;
    return true;
}

static bool parseDoubleField(const char *text, double minValue, double maxValue, double *out) {
    char *end = NULL;
    double value;
    if (!text || !out || text[0] == '\0') return false;
    errno = 0;
    value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(value) ||
        value < minValue || value > maxValue) return false;
    *out = value;
    return true;
}

/* Forward Declarations */
static void populateMembersList(void);
static void populateWorkoutsList(int filterMemberId);
static void refreshMemberCombos(void);
static void updateReportsText(void);
static void switchTab(int tabIndex);

/* Set control font helper */
static void setControlFont(HWND hWnd) {
    if (g_hFont && hWnd) {
        SendMessage(hWnd, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    }
}

/* ========================================================================= */
/* DIALOG: ADD NEW MEMBER                                                    */
/* ========================================================================= */
typedef struct {
    HWND hEditName, hEditAge, hComboGender, hEditPhone, hEditAddress, hComboPlan;
} AddMemberDialogControls;

static AddMemberDialogControls g_dlgAdd;

static LRESULT CALLBACK AddMemberDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    (void)lParam;
    switch (msg) {
        case WM_INITDIALOG:
            return TRUE;
        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            if (wmId == IDOK) {
                char name[64], ageStr[16], phone[20], address[100], gender[12];
                GetWindowText(g_dlgAdd.hEditName, name, sizeof(name));
                GetWindowText(g_dlgAdd.hEditAge, ageStr, sizeof(ageStr));
                GetWindowText(g_dlgAdd.hEditPhone, phone, sizeof(phone));
                GetWindowText(g_dlgAdd.hEditAddress, address, sizeof(address));

                trimWhitespace(name);
                trimWhitespace(phone);
                trimWhitespace(address);

                if (strlen(name) == 0 || strlen(phone) == 0) {
                    MessageBox(hDlg, "Name and Phone Number are required!", "Validation Error", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }

                char *ageEnd = NULL;
                long parsedAge = strtol(ageStr, &ageEnd, 10);
                if (ageStr[0] == '\0' || ageEnd == ageStr || *ageEnd != '\0' ||
                    parsedAge < 12 || parsedAge > 100) {
                    MessageBox(hDlg, "Age must be a whole number between 12 and 100.", "Validation Error", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
                int age = (int)parsedAge;

                int gIdx = (int)SendMessage(g_dlgAdd.hComboGender, CB_GETCURSEL, 0, 0);
                if (gIdx < 0 || gIdx > 2) {
                    MessageBox(hDlg, "Please select a valid gender option.", "Validation Error", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
                if (gIdx == 1) strcpy(gender, "Female");
                else if (gIdx == 2) strcpy(gender, "Other");
                else strcpy(gender, "Male");

                int pIdx = (int)SendMessage(g_dlgAdd.hComboPlan, CB_GETCURSEL, 0, 0);
                if (pIdx < 0 || pIdx > 3) {
                    MessageBox(hDlg, "Please select a valid membership plan.", "Validation Error", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
                PlanType plan = (PlanType)(pIdx + 1);

                if (g_sys.memberCount >= MAX_MEMBERS || g_sys.nextMemberId <= 0 ||
                    g_sys.nextMemberId == INT_MAX) {
                    MessageBox(hDlg, "Database is full. Cannot add more members.", "Error", MB_OK | MB_ICONERROR);
                    EndDialog(hDlg, IDCANCEL);
                    return TRUE;
                }

                Member m;
                memset(&m, 0, sizeof(Member));
                m.id = g_sys.nextMemberId;
                strncpy(m.name, name, sizeof(m.name) - 1);
                m.age = age;
                strncpy(m.gender, gender, sizeof(m.gender) - 1);
                strncpy(m.phone, phone, sizeof(m.phone) - 1);
                strncpy(m.address, address, sizeof(m.address) - 1);
                m.joinDate = getCurrentDate();
                m.plan = plan;
                m.expiryDate = calculateExpiryDate(m.joinDate, plan);
                m.lastPaymentAmount = getPlanFee(plan);
                m.lastPaymentDate = m.joinDate;
                m.isActive = 1;

                int previousCount = g_sys.memberCount;
                int previousNextId = g_sys.nextMemberId;
                g_sys.members[g_sys.memberCount++] = m;
                g_sys.nextMemberId++;
                /* The payment helper journals both member and payment files.
                   Avoid a separate member save so a crash cannot persist a member
                   without the matching initial payment transaction. */
                if (!addPaymentRecord(&g_sys, m.id, m.lastPaymentAmount,
                                      m.lastPaymentDate, m.plan, "Initial membership payment")) {
                    g_sys.memberCount = previousCount;
                    g_sys.nextMemberId = previousNextId;
                    MessageBox(hDlg, "The member and initial payment could not be saved. Registration was cancelled.", "Save Error", MB_OK | MB_ICONERROR);
                    return TRUE;
                }

                char successMsg[128];
                snprintf(successMsg, sizeof(successMsg),
                         "Member registered successfully!\nGenerated Member ID: %d", m.id);
                MessageBox(hDlg, successMsg, "Registration Complete", MB_OK | MB_ICONINFORMATION);

                EndDialog(hDlg, IDOK);
                return TRUE;
            } else if (wmId == IDCANCEL) {
                EndDialog(hDlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
    }
    return FALSE;
}

static void showAddMemberDialog(HWND hParent) {
    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        "Static", "Register New Gym Member",
        WS_VISIBLE | WS_POPUP | WS_CAPTION | WS_SYSMENU,
        350, 150, 420, 390,
        hParent, NULL, g_hInstance, NULL
    );

    /* Labels and Edit fields */
    HWND hLbl1 = CreateWindow("Static", "Full Name:", WS_VISIBLE | WS_CHILD, 25, 20, 100, 20, hDlg, NULL, g_hInstance, NULL);
    g_dlgAdd.hEditName = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "", WS_VISIBLE | WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 130, 18, 230, 24, hDlg, NULL, g_hInstance, NULL);

    HWND hLbl2 = CreateWindow("Static", "Age (years):", WS_VISIBLE | WS_CHILD, 25, 55, 100, 20, hDlg, NULL, g_hInstance, NULL);
    g_dlgAdd.hEditAge = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "25", WS_VISIBLE | WS_CHILD | WS_TABSTOP | ES_NUMBER, 130, 53, 230, 24, hDlg, NULL, g_hInstance, NULL);

    HWND hLbl3 = CreateWindow("Static", "Gender:", WS_VISIBLE | WS_CHILD, 25, 90, 100, 20, hDlg, NULL, g_hInstance, NULL);
    g_dlgAdd.hComboGender = CreateWindow("ComboBox", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_TABSTOP, 130, 88, 230, 120, hDlg, NULL, g_hInstance, NULL);
    SendMessage(g_dlgAdd.hComboGender, CB_ADDSTRING, 0, (LPARAM)"Male");
    SendMessage(g_dlgAdd.hComboGender, CB_ADDSTRING, 0, (LPARAM)"Female");
    SendMessage(g_dlgAdd.hComboGender, CB_ADDSTRING, 0, (LPARAM)"Other");
    SendMessage(g_dlgAdd.hComboGender, CB_SETCURSEL, 0, 0);

    HWND hLbl4 = CreateWindow("Static", "Phone:", WS_VISIBLE | WS_CHILD, 25, 125, 100, 20, hDlg, NULL, g_hInstance, NULL);
    g_dlgAdd.hEditPhone = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "", WS_VISIBLE | WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 130, 123, 230, 24, hDlg, NULL, g_hInstance, NULL);

    HWND hLbl5 = CreateWindow("Static", "Address:", WS_VISIBLE | WS_CHILD, 25, 160, 100, 20, hDlg, NULL, g_hInstance, NULL);
    g_dlgAdd.hEditAddress = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "", WS_VISIBLE | WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 130, 158, 230, 24, hDlg, NULL, g_hInstance, NULL);

    HWND hLbl6 = CreateWindow("Static", "Select Plan:", WS_VISIBLE | WS_CHILD, 25, 195, 100, 20, hDlg, NULL, g_hInstance, NULL);
    g_dlgAdd.hComboPlan = CreateWindow("ComboBox", "", WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_TABSTOP, 130, 193, 230, 140, hDlg, NULL, g_hInstance, NULL);
    SendMessage(g_dlgAdd.hComboPlan, CB_ADDSTRING, 0, (LPARAM)"Monthly ($30.00 / 1 Mo)");
    SendMessage(g_dlgAdd.hComboPlan, CB_ADDSTRING, 0, (LPARAM)"Quarterly ($80.00 / 3 Mo)");
    SendMessage(g_dlgAdd.hComboPlan, CB_ADDSTRING, 0, (LPARAM)"Half-Yearly ($150.00 / 6 Mo)");
    SendMessage(g_dlgAdd.hComboPlan, CB_ADDSTRING, 0, (LPARAM)"Yearly ($270.00 / 12 Mo)");
    SendMessage(g_dlgAdd.hComboPlan, CB_SETCURSEL, 0, 0);

    HWND hBtnSave = CreateWindow("Button", "Save Member", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON | WS_TABSTOP, 130, 250, 110, 32, hDlg, (HMENU)IDOK, g_hInstance, NULL);
    HWND hBtnCancel = CreateWindow("Button", "Cancel", WS_VISIBLE | WS_CHILD | WS_TABSTOP, 250, 250, 110, 32, hDlg, (HMENU)IDCANCEL, g_hInstance, NULL);

    HWND ctrlList[] = { hLbl1, g_dlgAdd.hEditName, hLbl2, g_dlgAdd.hEditAge, hLbl3, g_dlgAdd.hComboGender,
                        hLbl4, g_dlgAdd.hEditPhone, hLbl5, g_dlgAdd.hEditAddress, hLbl6, g_dlgAdd.hComboPlan,
                        hBtnSave, hBtnCancel };
    for (size_t i = 0; i < sizeof(ctrlList) / sizeof(ctrlList[0]); i++) {
        setControlFont(ctrlList[i]);
    }

    EnableWindow(hParent, FALSE);

    MSG msg;
    BOOL bRet;
    while ((bRet = GetMessage(&msg, NULL, 0, 0)) != 0) {
        if (bRet == -1) break;
        if (msg.message == WM_COMMAND && (LOWORD(msg.wParam) == IDOK || LOWORD(msg.wParam) == IDCANCEL)) {
            AddMemberDlgProc(hDlg, msg.message, msg.wParam, msg.lParam);
            break;
        }
        if (!IsDialogMessage(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    EnableWindow(hParent, TRUE);
    DestroyWindow(hDlg);
    SetActiveWindow(hParent);

    populateMembersList();
    refreshMemberCombos();
    updateReportsText();
}

/* ========================================================================= */
/* DIALOG: VIEW PERSONAL BESTS (PRs)                                         */
/* ========================================================================= */
static void showPersonalBestsDialog(HWND hParent, int memberId) {
    const Member *m = getMemberByIdConst(&g_sys, memberId);
    if (!m) return;

    char title[128];
    snprintf(title, sizeof(title), "Personal Bests (PRs) - %.70s (ID %d)", m->name, m->id);

    HWND hDlg = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        "Static", title,
        WS_VISIBLE | WS_POPUP | WS_CAPTION | WS_SYSMENU,
        350, 180, 520, 360,
        hParent, NULL, g_hInstance, NULL
    );

    HWND hList = CreateWindowEx(
        WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
        WS_VISIBLE | WS_CHILD | LVS_REPORT | LVS_SINGLESEL,
        20, 20, 465, 230,
        hDlg, NULL, g_hInstance, NULL
    );
    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    setControlFont(hList);

    LVCOLUMN lvc;
    memset(&lvc, 0, sizeof(lvc));
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    lvc.pszText = "Exercise Name";
    lvc.cx = 200;
    ListView_InsertColumn(hList, 0, &lvc);

    lvc.pszText = "Max Weight (kg)";
    lvc.cx = 110;
    ListView_InsertColumn(hList, 1, &lvc);

    lvc.pszText = "Reps";
    lvc.cx = 60;
    ListView_InsertColumn(hList, 2, &lvc);

    lvc.pszText = "Date Set";
    lvc.cx = 90;
    ListView_InsertColumn(hList, 3, &lvc);

    /* Collect distinct PRs */
    char uniqueExercises[MAX_WORKOUTS][MAX_EXERCISE_LEN];
    double maxWeights[MAX_WORKOUTS];
    int maxReps[MAX_WORKOUTS];
    Date bestDates[MAX_WORKOUTS];
    int distinctCount = 0;

    for (int i = 0; i < g_sys.workoutCount; i++) {
        const WorkoutLog *w = &g_sys.workouts[i];
        if (w->memberId != memberId) continue;

        int foundIdx = -1;
        for (int k = 0; k < distinctCount; k++) {
            if (guiExerciseNamesEqual(uniqueExercises[k], w->exerciseName)) {
                foundIdx = k;
                break;
            }
        }

        if (foundIdx == -1) {
            if (distinctCount < MAX_WORKOUTS) {
                strncpy(uniqueExercises[distinctCount], w->exerciseName,
                        sizeof(uniqueExercises[distinctCount]) - 1);
                uniqueExercises[distinctCount][sizeof(uniqueExercises[distinctCount]) - 1] = '\0';
                maxWeights[distinctCount] = w->weight;
                maxReps[distinctCount] = w->reps;
                bestDates[distinctCount] = w->date;
                distinctCount++;
            }
        } else {
            if (w->weight > maxWeights[foundIdx] || 
               (w->weight == maxWeights[foundIdx] && w->reps > maxReps[foundIdx])) {
                maxWeights[foundIdx] = w->weight;
                maxReps[foundIdx] = w->reps;
                bestDates[foundIdx] = w->date;
            }
        }
    }

    for (int k = 0; k < distinctCount; k++) {
        LVITEM lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = k;
        lvi.iSubItem = 0;
        lvi.pszText = uniqueExercises[k];
        ListView_InsertItem(hList, &lvi);

        char weightBuf[32], repsBuf[16], dateBuf[16];
        sprintf(weightBuf, "%.1f kg", maxWeights[k]);
        sprintf(repsBuf, "%d", maxReps[k]);
        formatDate(bestDates[k], dateBuf);

        ListView_SetItemText(hList, k, 1, weightBuf);
        ListView_SetItemText(hList, k, 2, repsBuf);
        ListView_SetItemText(hList, k, 3, dateBuf);
    }

    HWND hBtnClose = CreateWindow("Button", "Close", WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, 210, 265, 100, 30, hDlg, (HMENU)IDCANCEL, g_hInstance, NULL);
    setControlFont(hBtnClose);

    EnableWindow(hParent, FALSE);

    MSG msg;
    BOOL bRet;
    while ((bRet = GetMessage(&msg, NULL, 0, 0)) != 0) {
        if (bRet == -1) break;
        if (msg.message == WM_COMMAND && LOWORD(msg.wParam) == IDCANCEL) {
            break;
        }
        if (!IsDialogMessage(hDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    EnableWindow(hParent, TRUE);
    DestroyWindow(hDlg);
    SetActiveWindow(hParent);
}

/* ========================================================================= */
/* POPULATE LISTVIEWS & DATA REFRESH                                         */
/* ========================================================================= */
static void populateMembersList(void) {
    if (!g_hListMembers) return;
    ListView_DeleteAllItems(g_hListMembers);

    int rowIndex = 0;
    for (int i = 0; i < g_sys.memberCount; i++) {
        const Member *m = &g_sys.members[i];
        if (!m->isActive) continue;

        /* Filter status check */
        MembershipStatus st = getMembershipStatus(m->expiryDate);
        if (g_memberFilterStatus == 0 && st != STATUS_ACTIVE) continue;
        if (g_memberFilterStatus == 1 && st != STATUS_EXPIRING_SOON) continue;
        if (g_memberFilterStatus == 2 && st != STATUS_EXPIRED) continue;

        /* Keyword check */
        if (strlen(g_searchKeyword) > 0) {
            char idStr[16];
            sprintf(idStr, "%d", m->id);
            if (!strstr(m->name, g_searchKeyword) && !strstr(idStr, g_searchKeyword)) {
                continue;
            }
        }

        char idStr[16], ageStr[16], joinStr[16], expStr[16], feeStr[32];
        sprintf(idStr, "%d", m->id);
        sprintf(ageStr, "%d", m->age);
        formatDate(m->joinDate, joinStr);
        formatDate(m->expiryDate, expStr);
        sprintf(feeStr, "$%.2f", m->lastPaymentAmount);

        LVITEM lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = rowIndex;
        lvi.iSubItem = 0;
        lvi.pszText = idStr;
        ListView_InsertItem(g_hListMembers, &lvi);

        ListView_SetItemText(g_hListMembers, rowIndex, 1, (char*)m->name);
        ListView_SetItemText(g_hListMembers, rowIndex, 2, ageStr);
        ListView_SetItemText(g_hListMembers, rowIndex, 3, (char*)m->gender);
        ListView_SetItemText(g_hListMembers, rowIndex, 4, (char*)m->phone);
        ListView_SetItemText(g_hListMembers, rowIndex, 5, (char*)getPlanName(m->plan));
        ListView_SetItemText(g_hListMembers, rowIndex, 6, joinStr);
        ListView_SetItemText(g_hListMembers, rowIndex, 7, expStr);
        ListView_SetItemText(g_hListMembers, rowIndex, 8, (char*)getStatusString(st));
        ListView_SetItemText(g_hListMembers, rowIndex, 9, feeStr);

        rowIndex++;
    }
}

static void populateWorkoutsList(int filterMemberId) {
    if (!g_hListWorkouts) return;
    ListView_DeleteAllItems(g_hListWorkouts);

    int rowIndex = 0;
    for (int i = 0; i < g_sys.workoutCount; i++) {
        const WorkoutLog *w = &g_sys.workouts[i];
        if (filterMemberId > 0 && w->memberId != filterMemberId) {
            continue;
        }

        const Member *m = getMemberByIdConst(&g_sys, w->memberId);
        const char *mName = m ? m->name : "Unknown";

        char idStr[16], memStr[64], dateStr[16], setsStr[16], repsStr[16], wtStr[32], durStr[32];
        sprintf(idStr, "%d", w->workoutId);
        snprintf(memStr, sizeof(memStr), "%.45s (#%d)", mName, w->memberId);
        formatDate(w->date, dateStr);
        sprintf(setsStr, "%d", w->sets);
        sprintf(repsStr, "%d", w->reps);
        sprintf(wtStr, "%.1f kg", w->weight);
        sprintf(durStr, "%d min", w->duration);

        LVITEM lvi;
        memset(&lvi, 0, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = rowIndex;
        lvi.iSubItem = 0;
        lvi.pszText = idStr;
        ListView_InsertItem(g_hListWorkouts, &lvi);

        ListView_SetItemText(g_hListWorkouts, rowIndex, 1, memStr);
        ListView_SetItemText(g_hListWorkouts, rowIndex, 2, dateStr);
        ListView_SetItemText(g_hListWorkouts, rowIndex, 3, (char*)w->exerciseName);
        ListView_SetItemText(g_hListWorkouts, rowIndex, 4, setsStr);
        ListView_SetItemText(g_hListWorkouts, rowIndex, 5, repsStr);
        ListView_SetItemText(g_hListWorkouts, rowIndex, 6, wtStr);
        ListView_SetItemText(g_hListWorkouts, rowIndex, 7, durStr);

        rowIndex++;
    }
}

static void refreshMemberCombos(void) {
    if (g_hComboRenewMember) {
        SendMessage(g_hComboRenewMember, CB_RESETCONTENT, 0, 0);
        for (int i = 0; i < g_sys.memberCount; i++) {
            if (g_sys.members[i].isActive) {
                char buf[128];
                snprintf(buf, sizeof(buf), "%.100s (ID: %d)",
                         g_sys.members[i].name, g_sys.members[i].id);
                int idx = (int)SendMessage(g_hComboRenewMember, CB_ADDSTRING, 0, (LPARAM)buf);
                SendMessage(g_hComboRenewMember, CB_SETITEMDATA, idx, (LPARAM)g_sys.members[i].id);
            }
        }
        SendMessage(g_hComboRenewMember, CB_SETCURSEL, 0, 0);
    }

    if (g_hComboWoMember) {
        SendMessage(g_hComboWoMember, CB_RESETCONTENT, 0, 0);
        for (int i = 0; i < g_sys.memberCount; i++) {
            if (g_sys.members[i].isActive) {
                char buf[128];
                snprintf(buf, sizeof(buf), "%.100s (ID: %d)",
                         g_sys.members[i].name, g_sys.members[i].id);
                int idx = (int)SendMessage(g_hComboWoMember, CB_ADDSTRING, 0, (LPARAM)buf);
                SendMessage(g_hComboWoMember, CB_SETITEMDATA, idx, (LPARAM)g_sys.members[i].id);
            }
        }
        SendMessage(g_hComboWoMember, CB_SETCURSEL, 0, 0);
    }
}

static void updateReportsText(void) {
    if (!g_hEditReports) return;

    int totalMembers = 0, activeMembers = 0, expiringSoon = 0, expired = 0;
    double totalRevenue = 0.0;
    int planCount[5] = {0};

    for (int i = 0; i < g_sys.memberCount; i++) {
        if (!g_sys.members[i].isActive) continue;
        totalMembers++;

        MembershipStatus st = getMembershipStatus(g_sys.members[i].expiryDate);
        if (st == STATUS_ACTIVE) activeMembers++;
        else if (st == STATUS_EXPIRING_SOON) expiringSoon++;
        else if (st == STATUS_EXPIRED) expired++;

        if (g_sys.members[i].plan >= 1 && g_sys.members[i].plan <= 4) {
            planCount[g_sys.members[i].plan]++;
        }
    }

    for (int i = 0; i < g_sys.paymentCount; ++i) {
        totalRevenue += g_sys.payments[i].amount;
    }

    char buffer[2048];
    snprintf(buffer, sizeof(buffer),
        "======================================================================\r\n"
        "             COUNCIL OF KANGS - GYM MANAGEMENT ANALYTICS              \r\n"
        "======================================================================\r\n\r\n"
        "1. MEMBERSHIP METRICS\r\n"
        "----------------------------------------------------------------------\r\n"
        "  - Total Active Registered Members  : %d\r\n"
        "  - Currently Active Subscriptions   : %d\r\n"
        "  - Subscriptions Expiring Soon (<=7d): %d\r\n"
        "  - Expired Subscriptions            : %d\r\n\r\n"
        "2. SUBSCRIPTION BREAKDOWN BY PLAN\r\n"
        "----------------------------------------------------------------------\r\n"
        "  - Monthly Plans ($30/mo)           : %d members\r\n"
        "  - Quarterly Plans ($80/3mo)        : %d members\r\n"
        "  - Half-Yearly Plans ($150/6mo)     : %d members\r\n"
        "  - Yearly Plans ($270/12mo)         : %d members\r\n\r\n"
        "3. FINANCIAL & FITNESS TOTALS\r\n"
        "----------------------------------------------------------------------\r\n"
        "  - Total Recorded Payments (ledger)  : $%.2f\r\n"
        "  - Total Workout Sessions Logged    : %d sessions\r\n\r\n"
        "Use the buttons below to export comprehensive text dossiers!\r\n",
        totalMembers, activeMembers, expiringSoon, expired,
        planCount[PLAN_MONTHLY], planCount[PLAN_QUARTERLY], planCount[PLAN_HALF_YEARLY], planCount[PLAN_YEARLY],
        totalRevenue, g_sys.workoutCount
    );

    SetWindowText(g_hEditReports, buffer);
}

/* ========================================================================= */
/* TAB SWITCHING                                                             */
/* ========================================================================= */
static void showControls(HWND *ctrls, size_t count, BOOL bShow) {
    int cmd = bShow ? SW_SHOW : SW_HIDE;
    for (size_t i = 0; i < count; i++) {
        if (ctrls[i]) ShowWindow(ctrls[i], cmd);
    }
}

static void switchTab(int tabIndex) {
    g_currentTab = tabIndex;

    HWND tab0[] = { g_hLblSearch, g_hEditSearch, g_hBtnSearch, g_hBtnResetSearch, g_hBtnAddMember, g_hBtnDeleteMember, g_hListMembers };
    HWND tab1[] = { g_hBtnFilterAll, g_hBtnFilterActive, g_hBtnFilterExpiring, g_hBtnFilterExpired,
                    g_hLblRenewMember, g_hComboRenewMember, g_hLblNewPlan, g_hComboPlans, g_hBtnRenew, g_hListMembers };
    HWND tab2[] = { g_hLblWoMember, g_hComboWoMember, g_hLblExercise, g_hEditExercise, g_hLblSets, g_hEditSets,
                    g_hLblReps, g_hEditReps, g_hLblWeight, g_hEditWeight, g_hLblDuration, g_hEditDuration,
                    g_hBtnLogWorkout, g_hBtnViewPRs, g_hListWorkouts };
    HWND tab3[] = { g_hEditReports, g_hBtnExportSummary, g_hBtnExportMember };
    HWND tab4[] = { g_hLblAboutHeader, g_hLblAboutTeam, g_hBtnBackup, g_hBtnRestoreBackup };

    showControls(tab0, sizeof(tab0)/sizeof(tab0[0]), tabIndex == 0);
    showControls(tab1, sizeof(tab1)/sizeof(tab1[0]), tabIndex == 1);
    showControls(tab2, sizeof(tab2)/sizeof(tab2[0]), tabIndex == 2);
    showControls(tab3, sizeof(tab3)/sizeof(tab3[0]), tabIndex == 3);
    showControls(tab4, sizeof(tab4)/sizeof(tab4[0]), tabIndex == 4);

    if (tabIndex == 0 || tabIndex == 1) {
        ShowWindow(g_hListMembers, SW_SHOW);
        populateMembersList();
    }
    if (tabIndex == 2) {
        populateWorkoutsList(0);
    }
    if (tabIndex == 3) {
        updateReportsText();
    }
}

/* ========================================================================= */
/* MAIN WINDOW PROCEDURE                                                     */
/* ========================================================================= */
static LRESULT CALLBACK MainWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            InitCommonControls();

            /* Modern Segoe UI Font */
            g_hFont = CreateFont(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            /* Create Main Tab Control */
            g_hTab = CreateWindow(
                WC_TABCONTROL, "",
                WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE,
                10, 10, 960, 620,
                hWnd, (HMENU)ID_TAB_CONTROL, g_hInstance, NULL
            );
            setControlFont(g_hTab);

            TCITEM tie;
            memset(&tie, 0, sizeof(tie));
            tie.mask = TCIF_TEXT;

            tie.pszText = "  Members Directory  ";
            TabCtrl_InsertItem(g_hTab, 0, &tie);
            tie.pszText = "  Plans & Renewals  ";
            TabCtrl_InsertItem(g_hTab, 1, &tie);
            tie.pszText = "  Workout Tracker  ";
            TabCtrl_InsertItem(g_hTab, 2, &tie);
            tie.pszText = "  Reports & Analytics  ";
            TabCtrl_InsertItem(g_hTab, 3, &tie);
            tie.pszText = "  About & Security  ";
            TabCtrl_InsertItem(g_hTab, 4, &tie);

            /* ------------------------------------------------------------- */
            /* TAB 0 & 1: MEMBERS LIST VIEW                                  */
            /* ------------------------------------------------------------- */
            g_hListMembers = CreateWindowEx(
                WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
                WS_CHILD | LVS_REPORT | LVS_SINGLESEL | WS_VISIBLE,
                25, 95, 930, 480,
                hWnd, (HMENU)ID_LIST_MEMBERS, g_hInstance, NULL
            );
            ListView_SetExtendedListViewStyle(g_hListMembers, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            setControlFont(g_hListMembers);

            const char *colHeaders[] = { "ID", "Full Name", "Age", "Gender", "Phone", "Plan", "Join Date", "Expiry Date", "Status", "Fee Paid" };
            int colWidths[] = { 60, 170, 50, 70, 110, 100, 95, 95, 100, 75 };
            for (int i = 0; i < 10; i++) {
                LVCOLUMN lvc;
                memset(&lvc, 0, sizeof(lvc));
                lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
                lvc.pszText = (char*)colHeaders[i];
                lvc.cx = colWidths[i];
                ListView_InsertColumn(g_hListMembers, i, &lvc);
            }

            /* Tab 0 Header Controls */
            g_hLblSearch = CreateWindow("Static", "Search:", WS_CHILD | WS_VISIBLE, 25, 53, 55, 20, hWnd, NULL, g_hInstance, NULL);
            g_hEditSearch = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 80, 50, 200, 26, hWnd, (HMENU)ID_EDIT_SEARCH, g_hInstance, NULL);
            g_hBtnSearch = CreateWindow("Button", "Find", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 285, 49, 70, 28, hWnd, (HMENU)ID_BTN_SEARCH_MEMBER, g_hInstance, NULL);
            g_hBtnResetSearch = CreateWindow("Button", "Reset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 360, 49, 70, 28, hWnd, (HMENU)ID_BTN_RESET_SEARCH, g_hInstance, NULL);
            g_hBtnAddMember = CreateWindow("Button", "+ Add New Member", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 675, 49, 140, 28, hWnd, (HMENU)ID_BTN_ADD_MEMBER, g_hInstance, NULL);
            g_hBtnDeleteMember = CreateWindow("Button", "Delete Selected", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 825, 49, 130, 28, hWnd, (HMENU)ID_BTN_DELETE_MEMBER, g_hInstance, NULL);

            /* Tab 1 Header Controls (Plans & Renewals) */
            g_hBtnFilterAll = CreateWindow("Button", "Show All", WS_CHILD | BS_PUSHBUTTON, 25, 50, 80, 28, hWnd, (HMENU)ID_BTN_FILTER_ALL, g_hInstance, NULL);
            g_hBtnFilterActive = CreateWindow("Button", "Active Only", WS_CHILD | BS_PUSHBUTTON, 110, 50, 95, 28, hWnd, (HMENU)ID_BTN_FILTER_ACTIVE, g_hInstance, NULL);
            g_hBtnFilterExpiring = CreateWindow("Button", "Expiring Soon", WS_CHILD | BS_PUSHBUTTON, 210, 50, 105, 28, hWnd, (HMENU)ID_BTN_FILTER_EXPIRING, g_hInstance, NULL);
            g_hBtnFilterExpired = CreateWindow("Button", "Expired", WS_CHILD | BS_PUSHBUTTON, 320, 50, 80, 28, hWnd, (HMENU)ID_BTN_FILTER_EXPIRED, g_hInstance, NULL);

            g_hLblRenewMember = CreateWindow("Static", "Member:", WS_CHILD, 420, 53, 60, 20, hWnd, NULL, g_hInstance, NULL);
            g_hComboRenewMember = CreateWindow("ComboBox", "", WS_CHILD | CBS_DROPDOWNLIST, 485, 50, 180, 150, hWnd, (HMENU)ID_COMBO_PLANS, g_hInstance, NULL);
            g_hLblNewPlan = CreateWindow("Static", "Plan:", WS_CHILD, 675, 53, 40, 20, hWnd, NULL, g_hInstance, NULL);
            g_hComboPlans = CreateWindow("ComboBox", "", WS_CHILD | CBS_DROPDOWNLIST, 720, 50, 130, 150, hWnd, (HMENU)ID_COMBO_PLANS, g_hInstance, NULL);
            SendMessage(g_hComboPlans, CB_ADDSTRING, 0, (LPARAM)"Monthly ($30)");
            SendMessage(g_hComboPlans, CB_ADDSTRING, 0, (LPARAM)"Quarterly ($80)");
            SendMessage(g_hComboPlans, CB_ADDSTRING, 0, (LPARAM)"Half-Yr ($150)");
            SendMessage(g_hComboPlans, CB_ADDSTRING, 0, (LPARAM)"Yearly ($270)");
            SendMessage(g_hComboPlans, CB_SETCURSEL, 0, 0);

            g_hBtnRenew = CreateWindow("Button", "Renew / Pay", WS_CHILD | BS_DEFPUSHBUTTON, 860, 49, 95, 28, hWnd, (HMENU)ID_BTN_RENEW_PLAN, g_hInstance, NULL);

            /* ------------------------------------------------------------- */
            /* TAB 2: WORKOUT TRACKER                                        */
            /* ------------------------------------------------------------- */
            g_hLblWoMember = CreateWindow("Static", "Member:", WS_CHILD, 25, 53, 60, 20, hWnd, NULL, g_hInstance, NULL);
            g_hComboWoMember = CreateWindow("ComboBox", "", WS_CHILD | CBS_DROPDOWNLIST, 90, 50, 170, 150, hWnd, (HMENU)ID_COMBO_WO_MEMBER, g_hInstance, NULL);

            g_hLblExercise = CreateWindow("Static", "Exercise:", WS_CHILD, 270, 53, 60, 20, hWnd, NULL, g_hInstance, NULL);
            g_hEditExercise = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "Bench Press", WS_CHILD | ES_AUTOHSCROLL, 335, 50, 130, 26, hWnd, (HMENU)ID_EDIT_WO_EXERCISE, g_hInstance, NULL);

            g_hLblSets = CreateWindow("Static", "Sets:", WS_CHILD, 475, 53, 35, 20, hWnd, NULL, g_hInstance, NULL);
            g_hEditSets = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "4", WS_CHILD | ES_NUMBER, 515, 50, 40, 26, hWnd, (HMENU)ID_EDIT_WO_SETS, g_hInstance, NULL);

            g_hLblReps = CreateWindow("Static", "Reps:", WS_CHILD, 565, 53, 40, 20, hWnd, NULL, g_hInstance, NULL);
            g_hEditReps = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "10", WS_CHILD | ES_NUMBER, 610, 50, 40, 26, hWnd, (HMENU)ID_EDIT_WO_REPS, g_hInstance, NULL);

            g_hLblWeight = CreateWindow("Static", "Weight(kg):", WS_CHILD, 660, 53, 75, 20, hWnd, NULL, g_hInstance, NULL);
            g_hEditWeight = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "60", WS_CHILD, 740, 50, 50, 26, hWnd, (HMENU)ID_EDIT_WO_WEIGHT, g_hInstance, NULL);

            g_hLblDuration = CreateWindow("Static", "Min:", WS_CHILD, 800, 53, 30, 20, hWnd, NULL, g_hInstance, NULL);
            g_hEditDuration = CreateWindowEx(WS_EX_CLIENTEDGE, "Edit", "45", WS_CHILD | ES_NUMBER, 835, 50, 40, 26, hWnd, (HMENU)ID_EDIT_WO_DURATION, g_hInstance, NULL);

            g_hBtnLogWorkout = CreateWindow("Button", "Log Workout", WS_CHILD | BS_DEFPUSHBUTTON, 885, 49, 95, 28, hWnd, (HMENU)ID_BTN_LOG_WORKOUT, g_hInstance, NULL);

            g_hListWorkouts = CreateWindowEx(
                WS_EX_CLIENTEDGE, WC_LISTVIEW, "",
                WS_CHILD | LVS_REPORT | LVS_SINGLESEL,
                25, 95, 930, 440,
                hWnd, (HMENU)ID_LIST_WORKOUTS, g_hInstance, NULL
            );
            ListView_SetExtendedListViewStyle(g_hListWorkouts, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            setControlFont(g_hListWorkouts);

            const char *woHeaders[] = { "Log ID", "Member", "Date", "Exercise Name", "Sets", "Reps", "Weight", "Duration" };
            int woWidths[] = { 70, 180, 100, 200, 60, 60, 110, 100 };
            for (int i = 0; i < 8; i++) {
                LVCOLUMN lvc;
                memset(&lvc, 0, sizeof(lvc));
                lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
                lvc.pszText = (char*)woHeaders[i];
                lvc.cx = woWidths[i];
                ListView_InsertColumn(g_hListWorkouts, i, &lvc);
            }

            g_hBtnViewPRs = CreateWindow("Button", "View Personal Bests (PRs) for Selected Member", WS_CHILD | BS_PUSHBUTTON, 25, 545, 340, 32, hWnd, (HMENU)ID_BTN_VIEW_PRS, g_hInstance, NULL);

            /* ------------------------------------------------------------- */
            /* TAB 3: REPORTS & ANALYTICS                                    */
            /* ------------------------------------------------------------- */
            g_hEditReports = CreateWindowEx(
                WS_EX_CLIENTEDGE, "Edit", "",
                WS_CHILD | ES_MULTILINE | ES_READONLY | WS_VSCROLL | WS_HSCROLL,
                25, 55, 930, 480,
                hWnd, (HMENU)ID_EDIT_REPORTS_VIEW, g_hInstance, NULL
            );
            SendMessage(g_hEditReports, WM_SETFONT, (WPARAM)GetStockObject(ANSI_FIXED_FONT), TRUE);

            g_hBtnExportSummary = CreateWindow("Button", "Export Summary Report to File (gym_summary_report.txt)", WS_CHILD | BS_DEFPUSHBUTTON, 25, 550, 420, 34, hWnd, (HMENU)ID_BTN_EXPORT_SUMMARY, g_hInstance, NULL);
            g_hBtnExportMember = CreateWindow("Button", "Export Member Dossier (member_report_<id>.txt)", WS_CHILD | BS_PUSHBUTTON, 460, 550, 360, 34, hWnd, (HMENU)ID_BTN_EXPORT_MEMBER, g_hInstance, NULL);

            /* ------------------------------------------------------------- */
            /* TAB 4: ABOUT & TEAM                                           */
            /* ------------------------------------------------------------- */
            g_hLblAboutHeader = CreateWindow(
                "Static",
                "Project Title: Gym Membership and Workout Tracker in C\r\n"
                "Team Name: Council of Kangs\r\n"
                "Implementation: Pure C (Win32 API GUI + Persistence Engine)\r\n"
                "Target Standard: C99 / C11 Native Windows Binary",
                WS_CHILD, 35, 60, 700, 90,
                hWnd, NULL, g_hInstance, NULL
            );

            g_hLblAboutTeam = CreateWindow(
                "Static",
                "TEAM MEMBERS & RESPONSIBILITIES:\r\n"
                "------------------------------------------------------------------------\r\n"
                "1. Fahim Hossen (Student ID: 41250202903)\r\n"
                "   -> Member Management Module & File Storage Persistence\r\n\r\n"
                "2. Abdur Rahman Sakib (Student ID: 41250202862)\r\n"
                "   -> Membership Plans, Expiry Computation & Leap-Year Logic\r\n\r\n"
                "3. Mustakim Billah Mezba (Student ID: 41250202824)\r\n"
                "   -> Workout Tracking, Personal Best (PR) Engine & Reporting\r\n"
                "------------------------------------------------------------------------\r\n"
                "Data Files: members.dat, workouts.dat, payments.dat, admin_pass.dat",
                WS_CHILD, 35, 160, 700, 220,
                hWnd, NULL, g_hInstance, NULL
            );

            g_hBtnBackup = CreateWindow("Button", "Create Atomic Database Backup", WS_CHILD | BS_DEFPUSHBUTTON, 35, 410, 400, 36, hWnd, (HMENU)ID_BTN_CREATE_BACKUP, g_hInstance, NULL);
            g_hBtnRestoreBackup = CreateWindow("Button", "Restore Database Backup", WS_CHILD, 35, 455, 400, 36, hWnd, (HMENU)ID_BTN_RESTORE_BACKUP, g_hInstance, NULL);

            /* Apply Segoe UI Font to all relevant handles */
            HWND allControls[] = {
                g_hLblSearch, g_hEditSearch, g_hBtnSearch, g_hBtnResetSearch, g_hBtnAddMember, g_hBtnDeleteMember,
                g_hBtnFilterAll, g_hBtnFilterActive, g_hBtnFilterExpiring, g_hBtnFilterExpired,
                g_hLblRenewMember, g_hComboRenewMember, g_hLblNewPlan, g_hComboPlans, g_hBtnRenew,
                g_hLblWoMember, g_hComboWoMember, g_hLblExercise, g_hEditExercise, g_hLblSets, g_hEditSets,
                g_hLblReps, g_hEditReps, g_hLblWeight, g_hEditWeight, g_hLblDuration, g_hEditDuration,
                g_hBtnLogWorkout, g_hBtnViewPRs, g_hBtnExportSummary, g_hBtnExportMember,
                g_hLblAboutHeader, g_hLblAboutTeam, g_hBtnBackup, g_hBtnRestoreBackup
            };
            for (size_t i = 0; i < sizeof(allControls)/sizeof(allControls[0]); i++) {
                setControlFont(allControls[i]);
            }

            /* Initialize with Tab 0 */
            refreshMemberCombos();
            switchTab(0);
            break;
        }

        case WM_NOTIFY: {
            LPNMHDR pnm = (LPNMHDR)lParam;
            if (pnm->idFrom == ID_TAB_CONTROL && pnm->code == TCN_SELCHANGE) {
                int curSel = TabCtrl_GetCurSel(g_hTab);
                switchTab(curSel);
            }
            break;
        }

        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            switch (wmId) {
                case ID_BTN_ADD_MEMBER:
                    showAddMemberDialog(hWnd);
                    break;

                case ID_BTN_SEARCH_MEMBER:
                    GetWindowText(g_hEditSearch, g_searchKeyword, sizeof(g_searchKeyword));
                    trimWhitespace(g_searchKeyword);
                    populateMembersList();
                    break;

                case ID_BTN_RESET_SEARCH:
                    g_searchKeyword[0] = '\0';
                    SetWindowText(g_hEditSearch, "");
                    g_memberFilterStatus = -1;
                    populateMembersList();
                    break;

                case ID_BTN_DELETE_MEMBER: {
                    int sel = ListView_GetNextItem(g_hListMembers, -1, LVNI_SELECTED);
                    if (sel == -1) {
                        MessageBox(hWnd, "Please select a member from the list to delete.", "Selection Required", MB_OK | MB_ICONWARNING);
                        break;
                    }
                    char idBuf[16];
                    ListView_GetItemText(g_hListMembers, sel, 0, idBuf, sizeof(idBuf));
                    int memId = atoi(idBuf);
                    Member *m = getMemberById(&g_sys, memId);
                    if (!m) break;

                    char confirmMsg[128];
                    sprintf(confirmMsg, "Are you sure you want to delete member '%s' (ID %d)?", m->name, m->id);
                    if (MessageBox(hWnd, confirmMsg, "Confirm Deletion", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        int previousActiveState = m->isActive;
                        m->isActive = 0;
                        if (!saveMembers(&g_sys)) {
                            m->isActive = previousActiveState;
                            MessageBox(hWnd, "Could not save the member status change. The previous status was restored.",
                                       "Save Error", MB_OK | MB_ICONERROR);
                            break;
                        }
                        populateMembersList();
                        refreshMemberCombos();
                        updateReportsText();
                        MessageBox(hWnd, "Member marked as inactive/deleted.", "Deleted", MB_OK | MB_ICONINFORMATION);
                    }
                    break;
                }

                case ID_BTN_FILTER_ALL:
                    g_memberFilterStatus = -1;
                    populateMembersList();
                    break;
                case ID_BTN_FILTER_ACTIVE:
                    g_memberFilterStatus = 0;
                    populateMembersList();
                    break;
                case ID_BTN_FILTER_EXPIRING:
                    g_memberFilterStatus = 1;
                    populateMembersList();
                    break;
                case ID_BTN_FILTER_EXPIRED:
                    g_memberFilterStatus = 2;
                    populateMembersList();
                    break;

                case ID_BTN_RENEW_PLAN: {
                    int curSel = (int)SendMessage(g_hComboRenewMember, CB_GETCURSEL, 0, 0);
                    if (curSel == CB_ERR) {
                        MessageBox(hWnd, "Please select a member to renew.", "Notice", MB_OK | MB_ICONWARNING);
                        break;
                    }
                    int memId = (int)SendMessage(g_hComboRenewMember, CB_GETITEMDATA, curSel, 0);
                    Member *m = getMemberById(&g_sys, memId);
                    if (!m) break;

                    int planIdx = (int)SendMessage(g_hComboPlans, CB_GETCURSEL, 0, 0);
                    if (planIdx < 0 || planIdx > 3) {
                        MessageBox(hWnd, "Please select a valid membership plan.", "Validation Error", MB_OK | MB_ICONWARNING);
                        break;
                    }
                    PlanType selectedPlan = (PlanType)(planIdx + 1);

                    Date today = getCurrentDate();
                    Date newStartDate = (compareDates(m->expiryDate, today) > 0) ? m->expiryDate : today;
                    Date newExpiry = calculateExpiryDate(newStartDate, selectedPlan);
                    double fee = getPlanFee(selectedPlan);

                    Member previousMember = *m;
                    m->plan = selectedPlan;
                    m->expiryDate = newExpiry;
                    m->lastPaymentAmount = fee;
                    m->lastPaymentDate = today;

                    /* addPaymentRecord persists the updated member and payment ledger
                       together through the recovery journal. Do not save the member first:
                       that could leave a renewed membership without its payment record if
                       the application exits before the ledger transaction begins. */
                    if (!addPaymentRecord(&g_sys, m->id, fee, today, selectedPlan, "Membership renewal")) {
                        *m = previousMember;
                        MessageBox(hWnd, "Could not save the renewal and payment. Previous membership details were restored.", "Save Error", MB_OK | MB_ICONERROR);
                        break;
                    }
                    populateMembersList();
                    updateReportsText();

                    char okBuf[128];
                    sprintf(okBuf, "Membership successfully renewed for %s!\nValid until: %04d-%02d-%02d (Fee: $%.2f)",
                            m->name, newExpiry.year, newExpiry.month, newExpiry.day, fee);
                    MessageBox(hWnd, okBuf, "Renewal Success", MB_OK | MB_ICONINFORMATION);
                    break;
                }

                case ID_BTN_LOG_WORKOUT: {
                    if (g_sys.workoutCount >= MAX_WORKOUTS || g_sys.nextWorkoutId <= 0 ||
                        g_sys.nextWorkoutId == INT_MAX) {
                        MessageBox(hWnd, "Workout storage capacity reached.", "Error", MB_OK | MB_ICONERROR);
                        break;
                    }
                    int curSel = (int)SendMessage(g_hComboWoMember, CB_GETCURSEL, 0, 0);
                    if (curSel == CB_ERR) {
                        MessageBox(hWnd, "Please select an athlete/member first.", "Notice", MB_OK | MB_ICONWARNING);
                        break;
                    }
                    int memId = (int)SendMessage(g_hComboWoMember, CB_GETITEMDATA, curSel, 0);

                    char ex[MAX_EXERCISE_LEN], setsBuf[16], repsBuf[16], wtBuf[32], durBuf[16];
                    GetWindowText(g_hEditExercise, ex, sizeof(ex));
                    GetWindowText(g_hEditSets, setsBuf, sizeof(setsBuf));
                    GetWindowText(g_hEditReps, repsBuf, sizeof(repsBuf));
                    GetWindowText(g_hEditWeight, wtBuf, sizeof(wtBuf));
                    GetWindowText(g_hEditDuration, durBuf, sizeof(durBuf));

                    trimWhitespace(ex);
                    if (strlen(ex) == 0) {
                        MessageBox(hWnd, "Exercise name cannot be empty.", "Validation Error", MB_OK | MB_ICONWARNING);
                        break;
                    }

                    WorkoutLog w;
                    memset(&w, 0, sizeof(WorkoutLog));
                    w.workoutId = g_sys.nextWorkoutId;
                    w.memberId = memId;
                    strncpy(w.exerciseName, ex, sizeof(w.exerciseName) - 1);
                    if (!parseIntField(setsBuf, 1, 50, &w.sets) ||
                        !parseIntField(repsBuf, 1, 500, &w.reps) ||
                        !parseDoubleField(wtBuf, 0.0, 1000.0, &w.weight) ||
                        !parseIntField(durBuf, 1, 600, &w.duration)) {
                        MessageBox(hWnd, "Enter valid values: sets 1-50, reps 1-500, weight 0-1000 kg, duration 1-600 minutes.", "Validation Error", MB_OK | MB_ICONWARNING);
                        break;
                    }
                    w.date = getCurrentDate();

                    g_sys.workouts[g_sys.workoutCount++] = w;
                    g_sys.nextWorkoutId++;
                    if (!saveWorkouts(&g_sys)) {
                        g_sys.workoutCount--;
                        g_sys.nextWorkoutId--;
                        MessageBox(hWnd, "Could not save the workout. No record was added.", "Save Error", MB_OK | MB_ICONERROR);
                        break;
                    }

                    populateWorkoutsList(0);
                    updateReportsText();

                    char successBuf[128];
                    sprintf(successBuf, "Workout Logged! (Record #%d)\n%s - %d sets x %d reps @ %.1f kg",
                            w.workoutId, w.exerciseName, w.sets, w.reps, w.weight);
                    MessageBox(hWnd, successBuf, "Session Recorded", MB_OK | MB_ICONINFORMATION);
                    break;
                }

                case ID_BTN_VIEW_PRS: {
                    int curSel = (int)SendMessage(g_hComboWoMember, CB_GETCURSEL, 0, 0);
                    if (curSel == CB_ERR) {
                        MessageBox(hWnd, "Please select an athlete/member from the dropdown above.", "Notice", MB_OK | MB_ICONWARNING);
                        break;
                    }
                    int memId = (int)SendMessage(g_hComboWoMember, CB_GETITEMDATA, curSel, 0);
                    showPersonalBestsDialog(hWnd, memId);
                    break;
                }

                case ID_BTN_EXPORT_SUMMARY: {
                    exportGymSummaryReportToFile(&g_sys);
                    MessageBox(hWnd, "Full gym summary exported to 'gym_summary_report.txt' in project root!", "Export Complete", MB_OK | MB_ICONINFORMATION);
                    break;
                }

                case ID_BTN_EXPORT_MEMBER: {
                    int sel = ListView_GetNextItem(g_hListMembers, -1, LVNI_SELECTED);
                    int memId = 0;
                    if (sel != -1) {
                        char idBuf[16];
                        ListView_GetItemText(g_hListMembers, sel, 0, idBuf, sizeof(idBuf));
                        memId = atoi(idBuf);
                    } else if (g_sys.memberCount > 0) {
                        memId = g_sys.members[0].id;
                    }

                    if (memId > 0) {
                        exportMemberReportToFile(&g_sys, memId);
                        char msgBuf[128];
                        sprintf(msgBuf, "Member progress dossier exported to 'member_report_%d.txt'!", memId);
                        MessageBox(hWnd, msgBuf, "Export Complete", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBox(hWnd, "No members available to export.", "Notice", MB_OK | MB_ICONWARNING);
                    }
                    break;
                }

                case ID_BTN_CREATE_BACKUP: {
                    if (createDataBackup()) {
                        MessageBox(hWnd, "Complete database backup saved as:\ndata/database_backup.dat\n\nAll three data files are stored in one atomic archive.", "Backup Success", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBox(hWnd, "Failed to create backup.", "Backup Error", MB_OK | MB_ICONERROR);
                    }
                    break;
                }

                case ID_BTN_RESTORE_BACKUP: {
                    if (MessageBox(hWnd,
                                   "Restoring will replace the current members, workouts, and payments with the saved backup. Continue?",
                                   "Confirm Database Restore", MB_YESNO | MB_ICONWARNING) != IDYES) break;
                    if (restoreDataBackup(&g_sys)) {
                        refreshMemberCombos();
                        populateMembersList();
                        populateWorkoutsList(0);
                        updateReportsText();
                        MessageBox(hWnd, "Database restored successfully from data/database_backup.dat.", "Restore Complete", MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBox(hWnd, "Restore failed. The current database was preserved or will be recovered from the transaction journal at next startup.", "Restore Error", MB_OK | MB_ICONERROR);
                    }
                    break;
                }
            }
            break;
        }

        case WM_CLOSE:
            if (!saveAllData(&g_sys)) {
                MessageBox(hWnd, "One or more data files could not be saved. The application will remain open so you can check the data folder.",
                           "Save Error", MB_OK | MB_ICONERROR);
                return 0;
            }
            DestroyWindow(hWnd);
            return 0;

        case WM_DESTROY:
            if (g_hFont) DeleteObject(g_hFont);
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

/* ========================================================================= */
/* GUI ADMIN LOGIN                                                           */
/* ========================================================================= */
#define ID_LOGIN_PASSWORD  2001
#define ID_LOGIN_SUBMIT    2002

static HWND g_hLoginEdit = NULL;
static bool g_guiLoginGranted = false;
static int g_guiLoginAttempts = 3;

static LRESULT CALLBACK AdminLoginWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            CreateWindowEx(0, "STATIC", "Enter the administrator password:",
                WS_CHILD | WS_VISIBLE, 20, 20, 300, 22,
                hWnd, NULL, g_hInstance, NULL);
            g_hLoginEdit = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
                20, 50, 300, 26, hWnd, (HMENU)(INT_PTR)ID_LOGIN_PASSWORD,
                g_hInstance, NULL);
            CreateWindowEx(0, "BUTTON", "Login",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                20, 90, 140, 30, hWnd, (HMENU)(INT_PTR)ID_LOGIN_SUBMIT,
                g_hInstance, NULL);
            CreateWindowEx(0, "BUTTON", "Cancel",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                180, 90, 140, 30, hWnd, (HMENU)(INT_PTR)IDCANCEL,
                g_hInstance, NULL);
            SetFocus(g_hLoginEdit);
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_LOGIN_SUBMIT &&
                HIWORD(wParam) == BN_CLICKED) {
                char password[64] = {0};
                GetWindowText(g_hLoginEdit, password, sizeof(password));

                if (verifyAdminPassword(password)) {
                    g_guiLoginGranted = true;
                    SecureZeroMemory(password, sizeof(password));
                    DestroyWindow(hWnd);
                    return 0;
                }

                SecureZeroMemory(password, sizeof(password));
                g_guiLoginAttempts--;
                if (g_guiLoginAttempts > 0) {
                    char message[128];
                    sprintf(message, "Incorrect password. %d attempt(s) remaining.",
                            g_guiLoginAttempts);
                    MessageBox(hWnd, message, "Login Failed",
                               MB_OK | MB_ICONWARNING);
                    SetWindowText(g_hLoginEdit, "");
                    SetFocus(g_hLoginEdit);
                } else {
                    MessageBox(hWnd,
                        "Maximum login attempts reached. The application will close.",
                        "Access Denied", MB_OK | MB_ICONERROR);
                    DestroyWindow(hWnd);
                }
                return 0;
            }

            if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hWnd);
                return 0;
            }
            break;

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}

/* Returns true only after successful password verification. */
static bool promptAdminLoginGUI(HINSTANCE hInstance) {
    const char *className = "GymTrackerAdminLoginClass";
    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = AdminLoginWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = className;

    if (!RegisterClassEx(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        MessageBox(NULL, "Could not register the login window.",
                   "Login Error", MB_OK | MB_ICONERROR);
        return false;
    }

    g_guiLoginGranted = false;
    g_guiLoginAttempts = 3;
    g_hLoginEdit = NULL;

    int width = 360;
    int height = 175;
    int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;

    HWND hLogin = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        className, "Gym Tracker - Admin Login",
        WS_CAPTION | WS_SYSMENU,
        x, y, width, height,
        NULL, NULL, hInstance, NULL);

    if (!hLogin) {
        MessageBox(NULL, "Could not create the login window.",
                   "Login Error", MB_OK | MB_ICONERROR);
        return false;
    }

    ShowWindow(hLogin, SW_SHOW);
    UpdateWindow(hLogin);

    MSG msg;
    while (IsWindow(hLogin)) {
        BOOL result = GetMessage(&msg, NULL, 0, 0);
        if (result <= 0) {
            if (result == 0) PostQuitMessage((int)msg.wParam);
            if (IsWindow(hLogin)) DestroyWindow(hLogin);
            break;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return g_guiLoginGranted;
}


/* ========================================================================= */
/* FIRST-RUN ADMIN PASSWORD SETUP                                            */
/* ========================================================================= */
#define ID_SETUP_PASSWORD  2010
#define ID_SETUP_CONFIRM   2011
#define ID_SETUP_SUBMIT    2012

static HWND g_hSetupPassword = NULL;
static HWND g_hSetupConfirm = NULL;
static bool g_guiSetupGranted = false;

static LRESULT CALLBACK AdminSetupWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    (void)lParam;
    switch (msg) {
        case WM_CREATE:
            CreateWindowEx(0, "STATIC", "Create an administrator password (at least 12 characters):",
                WS_CHILD | WS_VISIBLE, 20, 15, 360, 22,
                hWnd, NULL, g_hInstance, NULL);
            g_hSetupPassword = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
                20, 42, 340, 26, hWnd, (HMENU)(INT_PTR)ID_SETUP_PASSWORD,
                g_hInstance, NULL);
            CreateWindowEx(0, "STATIC", "Confirm password:",
                WS_CHILD | WS_VISIBLE, 20, 78, 300, 22,
                hWnd, NULL, g_hInstance, NULL);
            g_hSetupConfirm = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
                20, 103, 340, 26, hWnd, (HMENU)(INT_PTR)ID_SETUP_CONFIRM,
                g_hInstance, NULL);
            CreateWindowEx(0, "BUTTON", "Save Password",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                20, 145, 160, 32, hWnd, (HMENU)(INT_PTR)ID_SETUP_SUBMIT,
                g_hInstance, NULL);
            CreateWindowEx(0, "BUTTON", "Cancel",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                200, 145, 160, 32, hWnd, (HMENU)(INT_PTR)IDCANCEL,
                g_hInstance, NULL);
            SetFocus(g_hSetupPassword);
            return 0;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_SETUP_SUBMIT && HIWORD(wParam) == BN_CLICKED) {
                char password[64] = {0};
                char confirmation[64] = {0};
                GetWindowText(g_hSetupPassword, password, sizeof(password));
                GetWindowText(g_hSetupConfirm, confirmation, sizeof(confirmation));

                if (strlen(password) < 12) {
                    MessageBox(hWnd, "Password must contain at least 12 characters.",
                               "Password Validation", MB_OK | MB_ICONWARNING);
                } else if (strcmp(password, confirmation) != 0) {
                    MessageBox(hWnd, "The passwords do not match.",
                               "Password Validation", MB_OK | MB_ICONWARNING);
                } else if (!setAdminPassword(password)) {
                    MessageBox(hWnd, "Could not securely save the password. Check the data folder and cryptography support.",
                               "Setup Error", MB_OK | MB_ICONERROR);
                } else {
                    g_guiSetupGranted = true;
                    SecureZeroMemory(password, sizeof(password));
                    SecureZeroMemory(confirmation, sizeof(confirmation));
                    DestroyWindow(hWnd);
                    return 0;
                }

                SecureZeroMemory(password, sizeof(password));
                SecureZeroMemory(confirmation, sizeof(confirmation));
                SetWindowText(g_hSetupPassword, "");
                SetWindowText(g_hSetupConfirm, "");
                SetFocus(g_hSetupPassword);
                return 0;
            }
            if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hWnd);
                return 0;
            }
            break;

        case WM_CLOSE:
            DestroyWindow(hWnd);
            return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

static bool promptAdminPasswordSetupGUI(HINSTANCE hInstance) {
    const char *className = "GymTrackerAdminSetupClass";
    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = AdminSetupWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = className;

    if (!RegisterClassEx(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        MessageBox(NULL, "Could not register the password setup window.",
                   "Setup Error", MB_OK | MB_ICONERROR);
        return false;
    }

    g_guiSetupGranted = false;
    g_hSetupPassword = NULL;
    g_hSetupConfirm = NULL;

    HWND hSetup = CreateWindowEx(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        className, "Gym Tracker - First-Run Password Setup",
        WS_CAPTION | WS_SYSMENU,
        (GetSystemMetrics(SM_CXSCREEN) - 410) / 2,
        (GetSystemMetrics(SM_CYSCREEN) - 230) / 2,
        410, 230, NULL, NULL, hInstance, NULL);

    if (!hSetup) {
        MessageBox(NULL, "Could not create the password setup window.",
                   "Setup Error", MB_OK | MB_ICONERROR);
        return false;
    }

    ShowWindow(hSetup, SW_SHOW);
    UpdateWindow(hSetup);

    MSG msg;
    while (IsWindow(hSetup)) {
        BOOL result = GetMessage(&msg, NULL, 0, 0);
        if (result <= 0) {
            if (result == 0) PostQuitMessage((int)msg.wParam);
            if (IsWindow(hSetup)) DestroyWindow(hSetup);
            break;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return g_guiSetupGranted;
}

/* ========================================================================= */
/* WINMAIN ENTRY POINT                                                       */
/* ========================================================================= */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;

    g_hInstance = hInstance;
    memset(&g_sys, 0, sizeof(GymSystem));

    /* Initialize Windows Common Controls (Tab & ListView) */
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    initFileStorage();
    if (!initAdminPassword() && !promptAdminPasswordSetupGUI(hInstance)) {
        return 0;
    }

    /* Do not initialize or expose the admin dashboard until login succeeds. */
    if (!promptAdminLoginGUI(hInstance)) {
        return 0;
    }

    if (!loadAllData(&g_sys)) {
        MessageBox(NULL, "Saved database files are damaged or incomplete. The application will close to protect existing data. Restore a backup before continuing.",
                   "Database Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    WNDCLASSEX wc;
    memset(&wc, 0, sizeof(WNDCLASSEX));
    wc.cbSize        = sizeof(WNDCLASSEX);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = MainWndProc;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "GymTrackerGUIClass";
    wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm       = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Window Registration Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    /* Window centered on screen */
    int w = 1000;
    int h = 680;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    g_hMainWnd = CreateWindowEx(
        0,
        "GymTrackerGUIClass",
        "Council of Kangs - Gym Membership and Workout Tracker (Graphical GUI)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        x, y, w, h,
        NULL, NULL, hInstance, NULL
    );

    if (!g_hMainWnd) {
        MessageBox(NULL, "Window Creation Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(g_hMainWnd, SW_SHOWNORMAL);
    UpdateWindow(g_hMainWnd);
    SetForegroundWindow(g_hMainWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
