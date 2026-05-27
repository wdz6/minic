///
/// @file StoreInstruction.cpp
/// @brief 指针解引用写入指令：*%p = %v
///

#include "StoreInstruction.h"
#include "VoidType.h"

StoreInstruction::StoreInstruction(Function * _func, Value * ptr, Value * value)
	: Instruction(_func, IRInstOperator::IRINST_OP_STORE, VoidType::getType())
{
	addOperand(ptr);
	addOperand(value);
}

void StoreInstruction::toString(std::string & str)
{
	Value * ptr = getOperand(0);
	Value * value = getOperand(1);

	str = "*" + ptr->getIRName() + " = " + value->getIRName();
}

