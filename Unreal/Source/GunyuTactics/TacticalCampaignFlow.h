#pragma once
#include "TacticalTrial.h"
#include "JourneyMission.hpp"
namespace gunyuflow
{
    inline bool AdvanceBianshui(ATacticalField* Field)
    {
        if(!Field || Field->Presentation().Mission!=frontline::CoalitionMission ||
            !Field->Presentation().Journey.bDebrief || !Field->CanIssue(ETacticalCommand::Continue)) return false;
        Field->Issue(ETacticalCommand::Continue);
        if(Field->Presentation().Journey.bComplete && Field->CanIssue(ETacticalCommand::Continue)) Field->Issue(ETacticalCommand::Continue);
        if(Field->Presentation().Journey.bPreparation && !Field->CanIssue(ETacticalCommand::Deploy) && Field->CanIssue(ETacticalCommand::PlanAmbush))
            Field->Issue(ETacticalCommand::PlanAmbush);
        return true;
    }
}
