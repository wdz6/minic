///
/// @file CondGotoInstruction.cpp
/// @brief 条件分支指令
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

#include "VoidType.h"

#include "CondGotoInstruction.h"

///
/// @brief 条件跳转指令的构造函数
/// @param _func 所属函数
/// @param _cond 条件值
/// @param _trueTarget 真目标
/// @param _falseTarget 假目标
///
CondGotoInstruction::CondGotoInstruction(Function * _func, Value * _cond, LabelInstruction * _trueTarget, LabelInstruction * _falseTarget)
	: Instruction(_func, IRInstOperator::IRINST_OP_COND_GOTO, VoidType::getType())
{
	trueTarget = _trueTarget;
	falseTarget = _falseTarget;
	addOperand(_cond);
}

/// @brief 转换成IR指令文本
void CondGotoInstruction::toString(std::string & str)
{
	Value *cond = getOperand(0);
	str = "bc " + cond->getIRName() + ", label " + trueTarget->getIRName() + ", label " + falseTarget->getIRName();
}

///
/// @brief 获取真目标Label指令
/// @return LabelInstruction*
///
LabelInstruction * CondGotoInstruction::getTrueTarget() const
{
	return trueTarget;
}

///
/// @brief 获取假目标Label指令
/// @return LabelInstruction*
///
LabelInstruction * CondGotoInstruction::getFalseTarget() const
{
	return falseTarget;
}
