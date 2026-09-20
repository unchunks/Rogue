#include "GenerateDungeon/RescueTarget.h"

RescueTarget::RescueTarget()
    : mPos(0, 0), mName("救助対象"), mRescued(false)
{
}

RescueTarget::RescueTarget(Ivec2 _pos, std::string _name)
    : mPos(_pos), mName(_name), mRescued(false)
{
}

RescueTarget::~RescueTarget()
{
}