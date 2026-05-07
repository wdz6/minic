///
/// @file IRGenerator.cpp
/// @brief AST遍历产生线性IR的源文件
/// @author zenglj (zenglj@live.com)
/// @version 1.1
/// @date 2024-11-23
///
/// @copyright Copyright (c) 2024
///
/// @par 修改日志:
/// <table>
/// <tr><th>Date       <th>Version <th>Author  <th>Description
/// <tr><td>2024-09-29 <td>1.0     <td>zenglj  <td>新建
/// <tr><td>2024-11-23 <td>1.1     <td>zenglj  <td>表达式版增强
/// </table>
///
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include <iostream>

#include "AST.h"
#include "Common.h"
#include "Function.h"
#include "IRCode.h"
#include "IRGenerator.h"
#include "Module.h"
#include "EntryInstruction.h"
#include "LabelInstruction.h"
#include "ExitInstruction.h"
#include "FuncCallInstruction.h"
#include "BinaryInstruction.h"
#include "MoveInstruction.h"
#include "GotoInstruction.h"

/// @brief 构造函数
/// @param _root AST的根
/// @param _module 符号表
IRGenerator::IRGenerator(ast_node * _root, Module * _module) : root(_root), module(_module)
{
	/* 叶子节点 */
	ast2ir_handlers[ast_operator_type::AST_OP_LEAF_LITERAL_UINT] = &IRGenerator::ir_leaf_node_uint;
	ast2ir_handlers[ast_operator_type::AST_OP_LEAF_VAR_ID] = &IRGenerator::ir_leaf_node_var_id;
	ast2ir_handlers[ast_operator_type::AST_OP_LEAF_TYPE] = &IRGenerator::ir_leaf_node_type;

	/* 表达式运算， 加减 */
	ast2ir_handlers[ast_operator_type::AST_OP_SUB] = &IRGenerator::ir_sub;
	ast2ir_handlers[ast_operator_type::AST_OP_ADD] = &IRGenerator::ir_add;
	ast2ir_handlers[ast_operator_type::AST_OP_MUL] = &IRGenerator::ir_mul;
	ast2ir_handlers[ast_operator_type::AST_OP_DIV] = &IRGenerator::ir_div;
	ast2ir_handlers[ast_operator_type::AST_OP_MOD] = &IRGenerator::ir_mod;
	ast2ir_handlers[ast_operator_type::AST_OP_NEG] = &IRGenerator::ir_neg;

	/* 关系运算符 */
	ast2ir_handlers[ast_operator_type::AST_OP_LT] = &IRGenerator::ir_relational;
	ast2ir_handlers[ast_operator_type::AST_OP_GT] = &IRGenerator::ir_relational;
	ast2ir_handlers[ast_operator_type::AST_OP_LE] = &IRGenerator::ir_relational;
	ast2ir_handlers[ast_operator_type::AST_OP_GE] = &IRGenerator::ir_relational;
	ast2ir_handlers[ast_operator_type::AST_OP_EQ] = &IRGenerator::ir_relational;
	ast2ir_handlers[ast_operator_type::AST_OP_NE] = &IRGenerator::ir_relational;

	/* 逻辑运算符 */
	ast2ir_handlers[ast_operator_type::AST_OP_AND] = &IRGenerator::ir_logical_and;
	ast2ir_handlers[ast_operator_type::AST_OP_OR] = &IRGenerator::ir_logical_or;
	ast2ir_handlers[ast_operator_type::AST_OP_NOT] = &IRGenerator::ir_logical_not;

	/* 语句 */
	ast2ir_handlers[ast_operator_type::AST_OP_ASSIGN] = &IRGenerator::ir_assign;
	ast2ir_handlers[ast_operator_type::AST_OP_RETURN] = &IRGenerator::ir_return;

	/* 控制流语句 */
	ast2ir_handlers[ast_operator_type::AST_OP_IF] = &IRGenerator::ir_if;
	ast2ir_handlers[ast_operator_type::AST_OP_WHILE] = &IRGenerator::ir_while;
	ast2ir_handlers[ast_operator_type::AST_OP_BREAK] = &IRGenerator::ir_break;
	ast2ir_handlers[ast_operator_type::AST_OP_CONTINUE] = &IRGenerator::ir_continue;

	/* 函数调用 */
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_CALL] = &IRGenerator::ir_function_call;

	/* 函数定义 */
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_DEF] = &IRGenerator::ir_function_define;
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_FORMAL_PARAMS] = &IRGenerator::ir_function_formal_params;

	/* 变量定义语句 */
	ast2ir_handlers[ast_operator_type::AST_OP_DECL_STMT] = &IRGenerator::ir_declare_statment;
	ast2ir_handlers[ast_operator_type::AST_OP_VAR_DECL] = &IRGenerator::ir_variable_declare;

	/* 语句块 */
	ast2ir_handlers[ast_operator_type::AST_OP_BLOCK] = &IRGenerator::ir_block;

	/* 编译单元 */
	ast2ir_handlers[ast_operator_type::AST_OP_COMPILE_UNIT] = &IRGenerator::ir_compile_unit;
}

/// @brief 遍历抽象语法树产生线性IR，保存到IRCode中
/// @param root 抽象语法树
/// @param IRCode 线性IR
/// @return true: 成功 false: 失败
bool IRGenerator::run()
{
	printf("Entering IRGenerator::run()\n"); fflush(stdout);
	ast_node * node;

	// 从根节点进行遍历
	node = ir_visit_ast_node(root);

	return node != nullptr;
}

/// @brief 根据AST的节点运算符查找对应的翻译函数并执行翻译动作
/// @param node AST节点
/// @return 成功返回node节点，否则返回nullptr
ast_node * IRGenerator::ir_visit_ast_node(ast_node * node)
{
	// 空节点
	if (nullptr == node) {
		return nullptr;
	}

	bool result;

	std::unordered_map<ast_operator_type, ast2ir_handler_t>::const_iterator pIter;
	pIter = ast2ir_handlers.find(node->node_type);
	if (pIter == ast2ir_handlers.end()) {
		// 没有找到，则说明当前不支持
		result = (this->ir_default)(node);
	} else {
		result = (this->*(pIter->second))(node);
	}

	if (!result) {
		// 语义解析错误，则出错返回
		node = nullptr;
	}

	return node;
}

/// @brief 未知节点类型的节点处理
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_default(ast_node * node)
{
	// 未知的节点
	printf("Unkown node(%d)\n", (int) node->node_type);
	return true;
}

/// @brief 编译单元AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_compile_unit(ast_node * node)
{
	module->setCurrentFunction(nullptr);

	for (auto son: node->sons) {

		// 遍历编译单元，要么是函数定义，要么是语句
		ast_node * son_node = ir_visit_ast_node(son);
		if (!son_node) {
			// TODO 自行追加语义错误处理
			return false;
		}
	}

	return true;
}

/// @brief 函数定义AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_function_define(ast_node * node)
{
	bool result;

	// 创建一个函数，用于当前函数处理
	if (module->getCurrentFunction()) {
		// 函数中嵌套定义函数，这是不允许的，错误退出
		// TODO 自行追加语义错误处理
		return false;
	}

	// 函数定义的AST包含四个孩子
	// 第一个孩子：函数返回类型
	// 第二个孩子：函数名字
	// 第三个孩子：形参列表
	// 第四个孩子：函数体即block
	ast_node * type_node = node->sons[0];
	ast_node * name_node = node->sons[1];
	ast_node * param_node = node->sons[2];
	ast_node * block_node = node->sons[3];

	// 创建一个新的函数定义
	Function * newFunc = module->newFunction(name_node->name, type_node->type);
	if (!newFunc) {
		// 新定义的函数已经存在，则失败返回。
		// TODO 自行追加语义错误处理
		return false;
	}

	// 当前函数设置有效，变更为当前的函数
	module->setCurrentFunction(newFunc);

	// 进入函数的作用域
	module->enterScope();

	// 获取函数的IR代码列表，用于后面追加指令用，注意这里用的是引用传值
	InterCode & irCode = newFunc->getInterCode();

	// 这里也可增加一个函数入口Label指令，便于后续基本块划分

	// 创建并加入Entry入口指令
	irCode.addInst(new EntryInstruction(newFunc));

	// 创建出口指令并不加入出口指令，等函数内的指令处理完毕后加入出口指令
	LabelInstruction * exitLabelInst = new LabelInstruction(newFunc);

	// 函数出口指令保存到函数信息中，因为在语义分析函数体时return语句需要跳转到函数尾部，需要这个label指令
	newFunc->setExitLabel(exitLabelInst);

	// 遍历形参，没有IR指令，不需要追加
	result = ir_function_formal_params(param_node);
	if (!result) {
		// 形参解析失败
		// TODO 自行追加语义错误处理
		return false;
	}
	node->blockInsts.addInst(param_node->blockInsts);

	// 新建一个Value，用于保存函数的返回值，如果没有返回值可不用申请
	LocalVariable * retValue = nullptr;
	if (!type_node->type->isVoidType()) {

		// 保存函数返回值变量到函数信息中，在return语句翻译时需要设置值到这个变量中
		retValue = static_cast<LocalVariable *>(module->newVarValue(type_node->type));
	}
	newFunc->setReturnValue(retValue);

	// 这里最好设置返回值变量的初值为0，以便在没有返回值时能够返回0

	// 函数内已经进入作用域，内部不再需要做变量的作用域管理
	block_node->needScope = false;

	// 遍历block
	result = ir_block(block_node);
	if (!result) {
		// block解析失败
		// TODO 自行追加语义错误处理
		return false;
	}

	// IR指令追加到当前的节点中
	node->blockInsts.addInst(block_node->blockInsts);

	// 此时，所有指令都加入到当前函数中，也就是node->blockInsts

	// node节点的指令移动到函数的IR指令列表中
	irCode.addInst(node->blockInsts);

	// 添加函数出口Label指令，主要用于return语句跳转到这里进行函数的退出
	irCode.addInst(exitLabelInst);

	// 函数出口指令
	irCode.addInst(new ExitInstruction(newFunc, retValue));

	// 恢复成外部函数
	module->setCurrentFunction(nullptr);

	// 退出函数的作用域
	module->leaveScope();

	return true;
}

/// @brief 形式参数AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_function_formal_params(ast_node * node)
{
	// TODO 目前形参还不支持，直接返回true

	// 每个形参变量都创建对应的临时变量，用于表达实参转递的值
	// 而真实的形参则创建函数内的局部变量。
	// 然后产生赋值指令，用于把表达实参值的临时变量拷贝到形参局部变量上。
	// 请注意这些指令要放在Entry指令后面，因此处理的先后上要注意。

	return true;
}

/// @brief 语句块（含函数体）AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_block(ast_node * node)
{
	// 进入作用域
	if (node->needScope) {
		module->enterScope();
	}

	std::vector<ast_node *>::iterator pIter;
	for (pIter = node->sons.begin(); pIter != node->sons.end(); ++pIter) {

		// 遍历Block的每个语句，进行显示或者运算
		ast_node * temp = ir_visit_ast_node(*pIter);
		if (!temp) {
			return false;
		}

		node->blockInsts.addInst(temp->blockInsts);
	}

	// 离开作用域
	if (node->needScope) {
		module->leaveScope();
	}

	return true;
}

/// @brief return节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_return(ast_node * node)
{
	ast_node * right = nullptr;

	// return语句可能没有没有表达式，也可能有，因此这里必须进行区分判断
	if (!node->sons.empty()) {

		ast_node * son_node = node->sons[0];

		// 返回的表达式的指令保存在right节点中
		right = ir_visit_ast_node(son_node);
		if (!right) {

			// 某个变量没有定值
			return false;
		}
	}

	// 这里只处理整型的数据，如需支持实数，则需要针对类型进行处理
	Function * currentFunc = module->getCurrentFunction();

	// 返回值存在时则移动指令到node中
	if (right) {

		// 创建临时变量保存IR的值，以及线性IR指令
		node->blockInsts.addInst(right->blockInsts);

		// 返回值赋值到函数返回值变量上，然后跳转到函数的尾部
		node->blockInsts.addInst(new MoveInstruction(currentFunc, currentFunc->getReturnValue(), right->val));

		node->val = right->val;
	} else {
		// 没有返回值
		node->val = nullptr;
	}

	// 跳转到函数的尾部出口指令上
	node->blockInsts.addInst(new GotoInstruction(currentFunc, currentFunc->getExitLabel()));

	return true;
}

/// @brief 类型叶子节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_leaf_node_type(ast_node * node)
{
	// 不需要做什么，直接从节点中获取即可。

	return true;
}

/// @brief 无符号整数字面量叶子节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_leaf_node_uint(ast_node * node)
{
	ConstInt * val;

	// 新建一个整数常量Value
	val = module->newConstInt((int32_t) node->integer_val);

	node->val = val;

	return true;
}

/// @brief 标识符叶子节点翻译成线性中间IR，变量声明的不走这个语句
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_leaf_node_var_id(ast_node * node)
{
	Value * val;

	// 查找ID型Value
	// 变量，则需要在符号表中查找对应的值

	val = module->findVarValue(node->name);

	node->val = val;

	return true;
}

/// @brief 整数乘法AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_mul(ast_node * node)
{
    printf("Entering ir_mul\n"); fflush(stdout);
    // 1. 访问左右子节点，生成它们的IR
    ast_node * left_node = ir_visit_ast_node(node->sons[0]);
    ast_node * right_node = ir_visit_ast_node(node->sons[1]);

    if (!left_node || !right_node) {
        return false;
    }

    // 2. 获取左右子节点的结果
    Value * left_val = left_node->val;
    Value * right_val = right_node->val;

    // 3. 创建一个新的BinaryInstruction
    BinaryInstruction * inst = new BinaryInstruction(module->getCurrentFunction(), IRInstOperator::IRINST_OP_MUL_I, left_val, right_val, left_val->getType());

    // 4. 将指令的结果与当前AST节点关联起来
    node->val = inst;
    node->blockInsts.addInst(left_node->blockInsts);
    node->blockInsts.addInst(right_node->blockInsts);
    node->blockInsts.addInst(inst);

    return true;
}

/// @brief 整数除法AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_div(ast_node * node)
{
    printf("Entering ir_div\n"); fflush(stdout);
    // 1. 访问左右子节点，生成它们的IR
    ast_node * left_node = ir_visit_ast_node(node->sons[0]);
    ast_node * right_node = ir_visit_ast_node(node->sons[1]);

    if (!left_node || !right_node) {
        return false;
    }

    // 2. 获取左右子节点的结果
    Value * left_val = left_node->val;
    Value * right_val = right_node->val;

    // 3. 创建一个新的BinaryInstruction
    BinaryInstruction * inst = new BinaryInstruction(module->getCurrentFunction(), IRInstOperator::IRINST_OP_DIV_I, left_val, right_val, left_val->getType());

    // 4. 将指令的结果与当前AST节点关联起来
    node->val = inst;
    node->blockInsts.addInst(left_node->blockInsts);
    node->blockInsts.addInst(right_node->blockInsts);
    node->blockInsts.addInst(inst);

    return true;
}

/// @brief 整数求余AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_mod(ast_node * node)
{
    printf("Entering ir_mod\n"); fflush(stdout);
    // 1. 访问左右子节点，生成它们的IR
    ast_node * left_node = ir_visit_ast_node(node->sons[0]);
    ast_node * right_node = ir_visit_ast_node(node->sons[1]);

    if (!left_node || !right_node) {
        return false;
    }

    // 2. 获取左右子节点的结果
    Value * left_val = left_node->val;
    Value * right_val = right_node->val;

    // 3. 创建一个新的BinaryInstruction
    BinaryInstruction * inst = new BinaryInstruction(module->getCurrentFunction(), IRInstOperator::IRINST_OP_MOD_I, left_val, right_val, left_val->getType());

    // 4. 将指令的结果与当前AST节点关联起来
    node->val = inst;
    node->blockInsts.addInst(left_node->blockInsts);
    node->blockInsts.addInst(right_node->blockInsts);
    node->blockInsts.addInst(inst);

    return true;
}

/// @brief 单目求负AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_neg(ast_node * node)
{
    printf("Entering ir_neg\n"); fflush(stdout);
    // 1. 访问子节点，生成其IR
    ast_node * child_node = ir_visit_ast_node(node->sons[0]);

    if (!child_node) {
        return false;
    }

    // 2. 获取子节点的结果
    Value * child_val = child_node->val;

    // 3. 创建一个Constant值0
    Value * zero_val = module->newConstInt(0);

    // 4. 创建一个BinaryInstruction，操作类型为IR_SUB，左操作数为0，右操作数为子节点的结果
    BinaryInstruction * inst = new BinaryInstruction(module->getCurrentFunction(), IRInstOperator::IRINST_OP_SUB_I, zero_val, child_val, child_val->getType());

    // 5. 将指令的结果与当前AST节点关联起来
    node->val = inst;
    node->blockInsts.addInst(child_node->blockInsts);
    node->blockInsts.addInst(inst);

    return true;
}

/// @brief 整数加法AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_add(ast_node * node)
{
    printf("Entering ir_add\n"); fflush(stdout);
	ast_node * src1_node = node->sons[0];
	ast_node * src2_node = node->sons[1];

	// 加法节点，左结合，先计算左节点，后计算右节点

	// 加法的左边操作数
	ast_node * left = ir_visit_ast_node(src1_node);
	if (!left) {
		// 某个变量没有定值
		return false;
	}

	// 加法的右边操作数
	ast_node * right = ir_visit_ast_node(src2_node);
	if (!right) {
		// 某个变量没有定值
		return false;
	}

	// 这里只处理整型的数据，如需支持实数，则需要针对类型进行处理

	BinaryInstruction * addInst = new BinaryInstruction(
		module->getCurrentFunction(),
		IRInstOperator::IRINST_OP_ADD_I,
		left->val,
		right->val,
		IntegerType::getTypeInt());

	// 创建临时变量保存IR的值，以及线性IR指令
	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(addInst);

	node->val = addInst;

	return true;
}

/// @brief 整数减法AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_sub(ast_node * node)
{
    printf("Entering ir_sub\n"); fflush(stdout);
	ast_node * src1_node = node->sons[0];
	ast_node * src2_node = node->sons[1];

	// 加法节点，左结合，先计算左节点，后计算右节点

	// 加法的左边操作数
	ast_node * left = ir_visit_ast_node(src1_node);
	if (!left) {
		// 某个变量没有定值
		return false;
	}

	// 加法的右边操作数
	ast_node * right = ir_visit_ast_node(src2_node);
	if (!right) {
		// 某个变量没有定值
		return false;
	}

	// 这里只处理整型的数据，如需支持实数，则需要针对类型进行处理

	BinaryInstruction * subInst = new BinaryInstruction(
		module->getCurrentFunction(),
		IRInstOperator::IRINST_OP_SUB_I,
		left->val,
		right->val,
		IntegerType::getTypeInt());

	// 创建临时变量保存IR的值，以及线性IR指令
	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(subInst);

	node->val = subInst;

	return true;
}

/// @brief 赋值AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_assign(ast_node * node)
{
	ast_node * son1_node = node->sons[0];
	ast_node * son2_node = node->sons[1];

	// 赋值节点，自右往左运算

	// 赋值运算符的左侧操作数
	ast_node * left = ir_visit_ast_node(son1_node);
	if (!left) {
		// 某个变量没有定值
		// 这里缺省设置变量不存在则创建，因此这里不会错误
		return false;
	}

	// 赋值运算符的右侧操作数
	ast_node * right = ir_visit_ast_node(son2_node);
	if (!right) {
		// 某个变量没有定值
		return false;
	}

	// 这里只处理整型的数据，如需支持实数，则需要针对类型进行处理

	MoveInstruction * movInst = new MoveInstruction(module->getCurrentFunction(), left->val, right->val);

	// 创建临时变量保存IR的值，以及线性IR指令
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(movInst);

	// 这里假定赋值的类型是一致的
	node->val = movInst;

	return true;
}

/// @brief 变量声明语句节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_declare_statment(ast_node * node)
{
	bool result = false;

	for (auto & child: node->sons) {

		// 遍历每个变量声明
		result = ir_variable_declare(child);
		if (!result) {
			break;
		}
	}

	return result;
}

/// @brief 变量定声明节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_variable_declare(ast_node * node)
{
	// 共有两个孩子，第一个类型，第二个变量名

	// TODO 这里可强化类型等检查

	node->val = module->newVarValue(node->sons[0]->type, node->sons[1]->name);

	return true;
}

/// @brief 函数调用AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_function_call(ast_node * node)
{
	std::vector<Value *> realParams;

	// 获取当前正在处理的函数
	Function * currentFunc = module->getCurrentFunction();

	// 函数调用的节点包含两个节点：
	// 第一个节点：函数名节点
	// 第二个节点：实参列表节点

	std::string funcName = node->sons[0]->name;
	int64_t lineno = node->sons[0]->line_no;

	ast_node * paramsNode = node->sons[1];

	// 根据函数名查找函数，看是否存在。若不存在则出错
	// 这里约定函数必须先定义后使用
	auto calledFunction = module->findFunction(funcName);
	if (nullptr == calledFunction) {
		minic_log(LOG_ERROR, "函数(%s)未定义或声明", funcName.c_str());
		return false;
	}

	// 当前函数存在函数调用
	currentFunc->setExistFuncCall(true);

	// 如果没有孩子，也认为是没有参数
	if (!paramsNode->sons.empty()) {

		int32_t argsCount = (int32_t) paramsNode->sons.size();

		// 当前函数中调用函数实参个数最大值统计，实际上是统计实参传参需在栈中分配的大小
		// 因为目前的语言支持的int和float都是四字节的，只统计个数即可
		if (argsCount > currentFunc->getMaxFuncCallArgCnt()) {
			currentFunc->setMaxFuncCallArgCnt(argsCount);
		}

		// 遍历参数列表，孩子是表达式
		// 这里自左往右计算表达式
		for (auto son: paramsNode->sons) {

			// 遍历Block的每个语句，进行显示或者运算
			ast_node * temp = ir_visit_ast_node(son);
			if (!temp) {
				return false;
			}

			realParams.push_back(temp->val);
			node->blockInsts.addInst(temp->blockInsts);
		}
	}

	// TODO 这里请追加函数调用的语义错误检查，这里只进行了函数参数的个数检查等，其它请自行追加。
	if (realParams.size() != calledFunction->getParams().size()) {
		// 函数参数的个数不一致，语义错误
		minic_log(LOG_ERROR, "第%lld行的被调用函数(%s)未定义或声明", (long long) lineno, funcName.c_str());
		return false;
	}

	// 返回调用有返回值，则需要分配临时变量，用于保存函数调用的返回值
	Type * type = calledFunction->getReturnType();

	FuncCallInstruction * funcCallInst = new FuncCallInstruction(currentFunc, calledFunction, realParams, type);

	// 创建函数调用指令
	node->blockInsts.addInst(funcCallInst);

	// 函数调用结果Value保存到node中，可能为空，上层节点可利用这个值
	node->val = funcCallInst;

	return true;
}

/// @brief 关系表达式AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_relational(ast_node * node)
{
	// 关系表达式：a < b, a > b, a <= b, a >= b, a == b, a != b
	// 暂时实现：根据条件生成临时变量保存结果（1或0）

	ast_node * left_node = ir_visit_ast_node(node->sons[0]);
	ast_node * right_node = ir_visit_ast_node(node->sons[1]);

	if (!left_node || !right_node) {
		return false;
	}

	Value * left_val = left_node->val;
	Value * right_val = right_node->val;

	// 对于关系运算，生成两个临时变量，分别存储0和1
	// 然后通过条件分支来选择返回值（需要后续实现条件分支）
	// 暂时简化：直接返回一个SUB结果的绝对值来表示真假
	// 真正的实现应该是条件跳转+赋值

	// 暂时使用SUB指令计算差值作为占位符
	// 真正的实现应该根据条件生成条件分支指令
	BinaryInstruction * inst = new BinaryInstruction(
		module->getCurrentFunction(),
		IRInstOperator::IRINST_OP_SUB_I,
		left_val,
		right_val,
		left_val->getType()
	);

	node->blockInsts.addInst(left_node->blockInsts);
	node->blockInsts.addInst(right_node->blockInsts);
	node->blockInsts.addInst(inst);
	node->val = inst;

	return true;
}

/// @brief 逻辑与表达式AST节点翻译成线性中间IR（支持短路求值）
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_logical_and(ast_node * node)
{
	// 逻辑与：a && b
	// 短路求值：如果a为假，不计算b

	// 暂时简化实现：直接计算两个操作数的SUB，然后进行逻辑运算
	// 真正的实现应该是条件分支

	ast_node * left_node = ir_visit_ast_node(node->sons[0]);
	if (!left_node) {
		return false;
	}

	ast_node * right_node = ir_visit_ast_node(node->sons[1]);
	if (!right_node) {
		return false;
	}

	node->blockInsts.addInst(left_node->blockInsts);
	node->blockInsts.addInst(right_node->blockInsts);

	// 使用SUB指令计算两个值的差作为占位符
	BinaryInstruction * inst = new BinaryInstruction(
		module->getCurrentFunction(),
		IRInstOperator::IRINST_OP_ADD_I,  // 暂时使用ADD作为占位符
		left_node->val,
		right_node->val,
		left_node->val->getType()
	);

	node->blockInsts.addInst(inst);
	node->val = inst;

	return true;
}

/// @brief 逻辑或表达式AST节点翻译成线性中间IR（支持短路求值）
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_logical_or(ast_node * node)
{
	// 逻辑或：a || b
	// 短路求值：如果a为真，不计算b

	// 暂时简化实现：直接计算两个操作数的ADD，然后进行逻辑运算
	// 真正的实现应该是条件分支

	ast_node * left_node = ir_visit_ast_node(node->sons[0]);
	if (!left_node) {
		return false;
	}

	ast_node * right_node = ir_visit_ast_node(node->sons[1]);
	if (!right_node) {
		return false;
	}

	node->blockInsts.addInst(left_node->blockInsts);
	node->blockInsts.addInst(right_node->blockInsts);

	// 使用ADD指令计算两个值的和作为占位符
	BinaryInstruction * inst = new BinaryInstruction(
		module->getCurrentFunction(),
		IRInstOperator::IRINST_OP_ADD_I,
		left_node->val,
		right_node->val,
		left_node->val->getType()
	);

	node->blockInsts.addInst(inst);
	node->val = inst;

	return true;
}

/// @brief 逻辑非表达式AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_logical_not(ast_node * node)
{
	// 逻辑非：!a
	// 如果a为0，结果为1；如果a非0，结果为0

	// 暂时简化实现：使用NEG指令获取相反数作为占位符
	// 真正的实现应该是EQ指令与0比较

	ast_node * child_node = ir_visit_ast_node(node->sons[0]);
	if (!child_node) {
		return false;
	}

	Value * child_val = child_node->val;

	// 创建一个零值
	Value * zero = module->newConstInt(0);

	// 使用SUB指令：0 - child_val
	BinaryInstruction * inst = new BinaryInstruction(
		module->getCurrentFunction(),
		IRInstOperator::IRINST_OP_SUB_I,
		zero,
		child_val,
		child_val->getType()
	);

	node->blockInsts.addInst(child_node->blockInsts);
	node->blockInsts.addInst(inst);
	node->val = inst;

	return true;
}

/// @brief if语句AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_if(ast_node * node)
{
	// if (condition) then_stmt [else else_stmt]

	Function * currentFunc = module->getCurrentFunction();

	// 生成label
	static int if_counter = 0;
	LabelInstruction * then_label = new LabelInstruction(currentFunc);
	LabelInstruction * else_label = new LabelInstruction(currentFunc);
	LabelInstruction * end_label = new LabelInstruction(currentFunc);
	if_counter++;

	// 计算条件表达式
	ast_node * cond_node = ir_visit_ast_node(node->sons[0]);
	if (!cond_node) {
		return false;
	}

	node->blockInsts.addInst(cond_node->blockInsts);

	// 条件跳转：如果条件为真，跳转到then_label，否则跳转到else_label（或end_label）
	// 暂时实现：直接生成无条件跳转到then_label（真正实现需要条件跳转指令）

	// 计算then分支
	ast_node * then_node = ir_visit_ast_node(node->sons[1]);
	if (!then_node) {
		return false;
	}

	node->blockInsts.addInst(then_label);
	node->blockInsts.addInst(then_node->blockInsts);
	node->blockInsts.addInst(new GotoInstruction(currentFunc, end_label));

	// 计算else分支（如果存在）
	if (node->sons.size() >= 3) {
		ast_node * else_node = ir_visit_ast_node(node->sons[2]);
		if (!else_node) {
			return false;
		}

		node->blockInsts.addInst(else_label);
		node->blockInsts.addInst(else_node->blockInsts);
		node->blockInsts.addInst(new GotoInstruction(currentFunc, end_label));
	} else {
		// 没有else分支，直接跳转到end
		node->blockInsts.addInst(else_label);
		node->blockInsts.addInst(new GotoInstruction(currentFunc, end_label));
	}

	// end_label
	node->blockInsts.addInst(end_label);

	return true;
}

/// @brief while语句AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_while(ast_node * node)
{
	// while (condition) body

	Function * currentFunc = module->getCurrentFunction();

	// 生成label
	static int while_counter = 0;
	LabelInstruction * cond_label = new LabelInstruction(currentFunc);
	LabelInstruction * body_label = new LabelInstruction(currentFunc);
	LabelInstruction * end_label = new LabelInstruction(currentFunc);
	while_counter++;

	// 保存当前循环的break和continue标签，用于嵌套循环
	LabelInstruction * prev_break_label = current_break_label;
	LabelInstruction * prev_continue_label = current_continue_label;
	current_break_label = end_label;
	current_continue_label = cond_label;

	// 条件检查标签
	node->blockInsts.addInst(cond_label);

	// 计算条件表达式
	ast_node * cond_node = ir_visit_ast_node(node->sons[0]);
	if (!cond_node) {
		return false;
	}

	node->blockInsts.addInst(cond_node->blockInsts);

	// 条件跳转到body或end
	node->blockInsts.addInst(body_label);

	// 循环体
	ast_node * body_node = ir_visit_ast_node(node->sons[1]);
	if (!body_node) {
		return false;
	}

	node->blockInsts.addInst(body_node->blockInsts);
	node->blockInsts.addInst(new GotoInstruction(currentFunc, cond_label));

	// 循环结束标签
	node->blockInsts.addInst(end_label);

	// 恢复前一个循环的标签
	current_break_label = prev_break_label;
	current_continue_label = prev_continue_label;

	return true;
}

/// @brief break语句AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_break(ast_node * node)
{
	if (current_break_label == nullptr) {
		// break出现在非循环内
		printf("Error: break statement not inside a loop\n");
		return false;
	}

	Function * currentFunc = module->getCurrentFunction();
	node->blockInsts.addInst(new GotoInstruction(currentFunc, current_break_label));

	return true;
}

/// @brief continue语句AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_continue(ast_node * node)
{
	if (current_continue_label == nullptr) {
		// continue出现在非循环内
		printf("Error: continue statement not inside a loop\n");
		return false;
	}

	Function * currentFunc = module->getCurrentFunction();
	node->blockInsts.addInst(new GotoInstruction(currentFunc, current_continue_label));

	return true;
}
