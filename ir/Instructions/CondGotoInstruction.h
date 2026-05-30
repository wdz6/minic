///
/// @file CondGotoInstruction.h
/// @brief 条件分支指令，根据条件值选择跳转到真或假标签
///
/// @author zenglj (zenglj@live.com)
/// @version 1.0
/// @date 2024-11-23
///
/// @copyright Copyright (c) 2024
///
/// @par 修改日志:
/// <table>
/// <tr><th>Date       <th>Version <th>Author  <th>Description
/// <tr><td>2024-11-23 <td>1.0     <td>zenglj  <td>新建
/// </table>
///
#pragma once

#include <string>

#include "Instruction.h"
#include "LabelInstruction.h"
#include "Function.h"

///
/// @brief 条件跳转指令，根据条件值跳转
///
class CondGotoInstruction final : public Instruction {

public:
	///
	/// @brief 条件跳转指令的构造函数
	/// @param _func 所属函数
	/// @param _cond 条件值，非0为真，0为假
	/// @param _trueTarget 条件为真时的跳转目标
	/// @param _falseTarget 条件为假时的跳转目标
	///
	CondGotoInstruction(Function * _func, Value * _cond, LabelInstruction * _trueTarget, LabelInstruction * _falseTarget);

	/// @brief 转换成字符串
	void toString(std::string & str) override;

	///
	/// @brief 获取真目标Label指令
	/// @return LabelInstruction*
	///
	[[nodiscard]] LabelInstruction * getTrueTarget() const;

	///
	/// @brief 获取假目标Label指令
	/// @return LabelInstruction*
	///
	[[nodiscard]] LabelInstruction * getFalseTarget() const;

	void setTrueTarget(LabelInstruction * _target)
	{
		trueTarget = _target;
	}

	void setFalseTarget(LabelInstruction * _target)
	{
		falseTarget = _target;
	}

private:
	///
	/// @brief 条件为真时的跳转目标
	///
	LabelInstruction * trueTarget;

	///
	/// @brief 条件为假时的跳转目标
	///
	LabelInstruction * falseTarget;
};
