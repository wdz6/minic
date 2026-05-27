///
/// @file GetElementPtrInstruction.h
/// @brief getelementptr 指令（计算数组/指针元素地址）
///
#pragma once

#include "Instruction.h"

class Function;

class GetElementPtrInstruction final : public Instruction {

public:
	GetElementPtrInstruction(Function * _func, Value * base, Value * index, Type * resultType);

	void toString(std::string & str) override;
};

