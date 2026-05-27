///
/// @file LoadInstruction.h
/// @brief 指针解引用读取指令：%t = *%p
///
#pragma once

#include "Instruction.h"

class Function;

class LoadInstruction final : public Instruction {

public:
	LoadInstruction(Function * _func, Value * ptr, Type * resultType);

	void toString(std::string & str) override;
};

