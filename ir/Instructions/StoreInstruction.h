///
/// @file StoreInstruction.h
/// @brief 指针解引用写入指令：*%p = %v
///
#pragma once

#include "Instruction.h"

class Function;

class StoreInstruction final : public Instruction {

public:
	StoreInstruction(Function * _func, Value * ptr, Value * value);

	void toString(std::string & str) override;
};

