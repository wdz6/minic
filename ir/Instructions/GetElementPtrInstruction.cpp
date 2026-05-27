///
/// @file GetElementPtrInstruction.cpp
/// @brief getelementptr 指令（计算数组/指针元素地址）
///

#include "GetElementPtrInstruction.h"
#include "VoidType.h"
#include "Function.h"

GetElementPtrInstruction::GetElementPtrInstruction(Function * _func, Value * base, Value * index, Type * resultType)
	: Instruction(_func, IRInstOperator::IRINST_OP_GEP, resultType)
{
	addOperand(base);
	addOperand(index);
}

void GetElementPtrInstruction::toString(std::string & str)
{
	Value * base = getOperand(0);
	Value * index = getOperand(1);

	str = getIRName() + " = getelementptr " + base->getIRName() + ", " + index->getIRName();
}

