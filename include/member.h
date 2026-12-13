#ifndef MEMBER_H
#define MEMBER_H

#include "common.h"


void addMemberUI(GymSystem *sys);
void viewAllMembersUI(const GymSystem *sys);
void searchMemberUI(const GymSystem *sys);
void updateMemberUI(GymSystem *sys);
void deleteMemberUI(GymSystem *sys);


int findMemberIndexById(const GymSystem *sys, int id);
Member* getMemberById(GymSystem *sys, int id);
const Member* getMemberByIdConst(const GymSystem *sys, int id);
void displayMemberCard(const Member *m);
void displayMemberRow(const Member *m);

#endif
