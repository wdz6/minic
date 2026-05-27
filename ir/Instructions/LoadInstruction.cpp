///
/// @file LoadInstruction.cpp
/// @brief 指针解引用读取指令：%t = *%p
///

#include "LoadInstruction.h"

LoadInstruction::LoadInstruction(Function * _func, Value * ptr, Type * resultType)
	: Instruction(_func, IRInstOperator::IRINST_OP_LOAD, resultType)
{
	addOperand(ptr);
}

void LoadInstruction::toString(std::string & str)
{
	Value * ptr = getOperand(0);
	str = getIRName() + " = *" + ptr->getIRName();
}

