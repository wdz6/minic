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
#include "CondGotoInstruction.h"
#include "GetElementPtrInstruction.h"
#include "LoadInstruction.h"
#include "StoreInstruction.h"
#include "ArrayType.h"
#include "GlobalVariable.h"
#include "PointerType.h"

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
	ast2ir_handlers[ast_operator_type::AST_OP_FOR] = &IRGenerator::ir_for;
	ast2ir_handlers[ast_operator_type::AST_OP_BREAK] = &IRGenerator::ir_break;
	ast2ir_handlers[ast_operator_type::AST_OP_CONTINUE] = &IRGenerator::ir_continue;

	ast2ir_handlers[ast_operator_type::AST_OP_PRE_INC] = &IRGenerator::ir_pre_inc;
	ast2ir_handlers[ast_operator_type::AST_OP_PRE_DEC] = &IRGenerator::ir_pre_dec;
	ast2ir_handlers[ast_operator_type::AST_OP_POST_INC] = &IRGenerator::ir_post_inc;
	ast2ir_handlers[ast_operator_type::AST_OP_POST_DEC] = &IRGenerator::ir_post_dec;

	/* 函数调用 */
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_CALL] = &IRGenerator::ir_function_call;

	/* 函数定义 */
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_DEF] = &IRGenerator::ir_function_define;
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_FORMAL_PARAMS] = &IRGenerator::ir_function_formal_params;

	/* 变量定义语句 */
	ast2ir_handlers[ast_operator_type::AST_OP_DECL_STMT] = &IRGenerator::ir_declare_statment;
	ast2ir_handlers[ast_operator_type::AST_OP_VAR_DECL] = &IRGenerator::ir_variable_declare;

	/* 数组访问 */
	ast2ir_handlers[ast_operator_type::AST_OP_ARRAY_LOAD] = &IRGenerator::ir_array_load;
	ast2ir_handlers[ast_operator_type::AST_OP_ARRAY_ADDR] = &IRGenerator::ir_array_addr;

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

static bool evalConstInt32(ast_node * node, int32_t & out)
{
	if (!node) {
		return false;
	}

	switch (node->node_type) {
		case ast_operator_type::AST_OP_LEAF_LITERAL_UINT:
			out = (int32_t) node->integer_val;
			return true;
		case ast_operator_type::AST_OP_NEG: {
			int32_t v;
			if (!evalConstInt32(node->sons[0], v)) {
				return false;
			}
			out = -v;
			return true;
		}
		case ast_operator_type::AST_OP_NOT: {
			int32_t v;
			if (!evalConstInt32(node->sons[0], v)) {
				return false;
			}
			out = v ? 0 : 1;
			return true;
		}
		case ast_operator_type::AST_OP_ADD:
		case ast_operator_type::AST_OP_SUB:
		case ast_operator_type::AST_OP_MUL:
		case ast_operator_type::AST_OP_DIV:
		case ast_operator_type::AST_OP_MOD:
		case ast_operator_type::AST_OP_LT:
		case ast_operator_type::AST_OP_GT:
		case ast_operator_type::AST_OP_LE:
		case ast_operator_type::AST_OP_GE:
		case ast_operator_type::AST_OP_EQ:
		case ast_operator_type::AST_OP_NE:
		case ast_operator_type::AST_OP_AND:
		case ast_operator_type::AST_OP_OR: {
			if (node->sons.size() < 2) {
				return false;
			}
			int32_t a;
			int32_t b;
			if (!evalConstInt32(node->sons[0], a) || !evalConstInt32(node->sons[1], b)) {
				return false;
			}
			switch (node->node_type) {
				case ast_operator_type::AST_OP_ADD:
					out = a + b;
					return true;
				case ast_operator_type::AST_OP_SUB:
					out = a - b;
					return true;
				case ast_operator_type::AST_OP_MUL:
					out = a * b;
					return true;
				case ast_operator_type::AST_OP_DIV:
					if (b == 0) {
						return false;
					}
					out = a / b;
					return true;
				case ast_operator_type::AST_OP_MOD:
					if (b == 0) {
						return false;
					}
					out = a % b;
					return true;
				case ast_operator_type::AST_OP_LT:
					out = a < b ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_GT:
					out = a > b ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_LE:
					out = a <= b ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_GE:
					out = a >= b ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_EQ:
					out = a == b ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_NE:
					out = a != b ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_AND:
					out = (a != 0 && b != 0) ? 1 : 0;
					return true;
				case ast_operator_type::AST_OP_OR:
					out = (a != 0 || b != 0) ? 1 : 0;
					return true;
				default:
					return false;
			}
		}
		default:
			return false;
	}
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

	Function * mainFunc = module->findFunction("main");
	if (mainFunc && !mainFunc->isBuiltin()) {
		auto & insts = mainFunc->getInterCode().getInsts();

		size_t insertPos = 0;
		if (!insts.empty() && insts[0]->getOp() == IRInstOperator::IRINST_OP_ENTRY) {
			insertPos = 1;
		}

		std::vector<Instruction *> initInsts;
		for (auto * gvBase: module->getGlobalVariables()) {
			auto * gv = dynamic_cast<GlobalVariable *>(gvBase);
			if (!gv) {
				continue;
			}
			if (!gv->getType()->isIntegerType()) {
				continue;
			}

			int32_t initVal = gv->hasInitializer() ? gv->getInitInt32() : 0;
			initInsts.push_back(new MoveInstruction(mainFunc, gv, module->newConstInt(initVal)));
		}

		if (!initInsts.empty()) {
			insts.insert(insts.begin() + (int64_t) insertPos, initInsts.begin(), initInsts.end());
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

	std::vector<FormalParam *> formalParams;
	formalParams.reserve(param_node->sons.size());
	for (auto paramAst: param_node->sons) {
		Type * paramType = nullptr;
		std::string paramName;

		if (paramAst->node_type == ast_operator_type::AST_OP_VAR_DECL && paramAst->sons.size() >= 2) {
			paramType = paramAst->sons[0]->type;
			paramName = paramAst->sons[1]->name;
		} else if (paramAst->node_type == ast_operator_type::AST_OP_FUNC_FORMAL_PARAM) {
			paramType = paramAst->type;
			paramName = paramAst->name;
		}

		if (!paramType || paramName.empty()) {
			return false;
		}

		formalParams.push_back(new FormalParam(paramType, paramName));
	}

	// 创建一个新的函数定义
	Function * newFunc = module->newFunction(name_node->name, type_node->type, formalParams);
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

	if (retValue) {
		node->blockInsts.addInst(new MoveInstruction(newFunc, retValue, module->newConstInt(0)));
	}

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
	Function * currentFunc = module->getCurrentFunction();
	if (!currentFunc) {
		return false;
	}

	auto & params = currentFunc->getParams();
	if (node->sons.size() != params.size()) {
		return false;
	}

	for (size_t i = 0; i < params.size(); i++) {
		auto * formal = params[i];
		auto * paramAst = node->sons[i];

		Type * paramType = nullptr;
		std::string paramName;
		if (paramAst->node_type == ast_operator_type::AST_OP_VAR_DECL && paramAst->sons.size() >= 2) {
			paramType = paramAst->sons[0]->type;
			paramName = paramAst->sons[1]->name;
		} else if (paramAst->node_type == ast_operator_type::AST_OP_FUNC_FORMAL_PARAM) {
			paramType = paramAst->type;
			paramName = paramAst->name;
		}

		if (!paramType || paramName.empty()) {
			return false;
		}

		if (formal->getType() != paramType) {
			return false;
		}

		Value * localParamVar = module->newVarValue(paramType, paramName);
		if (!localParamVar) {
			return false;
		}

		node->blockInsts.addInst(new MoveInstruction(currentFunc, localParamVar, formal));
	}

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
		if (currentFunc->getReturnType()->isVoidType() || currentFunc->getReturnValue() == nullptr) {
			return false;
		}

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

	// 数组元素赋值：*ptr = value
	if (son1_node->node_type == ast_operator_type::AST_OP_ARRAY_ADDR) {
		StoreInstruction * storeInst = new StoreInstruction(module->getCurrentFunction(), left->val, right->val);

		node->blockInsts.addInst(right->blockInsts);
		node->blockInsts.addInst(left->blockInsts);
		node->blockInsts.addInst(storeInst);

		node->val = storeInst;
		return true;
	}

	MoveInstruction * movInst = new MoveInstruction(module->getCurrentFunction(), left->val, right->val);

	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(movInst);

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

		node->blockInsts.addInst(child->blockInsts);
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

	Function * currentFunc = module->getCurrentFunction();
	Type * varType = node->sons[0]->type;
	std::string varName = node->sons[1]->name;

	if (node->isStatic && currentFunc) {
		if (module->findVarValueCurrentScope(varName)) {
			minic_log(LOG_ERROR, "变量(%s)已经存在", varName.c_str());
			return false;
		}

		std::string uniqueName =
			"__static_" + currentFunc->getName() + "_" + varName + "_" + std::to_string(module->allocStaticUniqueId());

		auto * gv = module->newGlobalVariableValue(varType, uniqueName);
		if (!gv) {
			minic_log(LOG_ERROR, "静态变量(%s)创建失败", varName.c_str());
			return false;
		}
		gv->setStatic(true);
		module->insertAliasValue(varName, gv);
		node->val = gv;

		if (node->sons.size() >= 3) {
			int32_t initVal;
			if (!evalConstInt32(node->sons[2], initVal)) {
				minic_log(LOG_ERROR, "静态变量(%s)初始化必须是常量表达式", varName.c_str());
				return false;
			}
			gv->setInitInt32(initVal);
		}

		return true;
	}

	node->val = module->newVarValue(varType, varName);
	if (!node->val) {
		return false;
	}

	if (!currentFunc) {
		if (auto * gv = dynamic_cast<GlobalVariable *>(node->val)) {
			gv->setStatic(node->isStatic);
			if (node->sons.size() >= 3) {
				int32_t initVal;
				if (!evalConstInt32(node->sons[2], initVal)) {
					minic_log(LOG_ERROR, "全局变量(%s)初始化必须是常量表达式", varName.c_str());
					return false;
				}
				gv->setInitInt32(initVal);
			}
		}
		return true;
	}

	if (node->sons.size() >= 3) {
		auto initAst = ir_visit_ast_node(node->sons[2]);
		if (!initAst) {
			return false;
		}
		node->blockInsts.addInst(initAst->blockInsts);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, node->val, initAst->val));
	}

	return true;
}

static int64_t product_dims(const std::vector<int32_t> & dims, size_t startIndex)
{
	int64_t prod = 1;
	for (size_t i = startIndex; i < dims.size(); i++) {
		if (dims[i] <= 0) {
			return 0;
		}
		prod *= dims[i];
	}
	return prod;
}

bool IRGenerator::ir_array_addr(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();
	if (!currentFunc) {
		return false;
	}

	Value * base = module->findVarValue(node->name);
	if (!base || !base->getType()->isArrayType()) {
		return false;
	}

	Instanceof(arrType, ArrayType *, base->getType());
	if (!arrType) {
		return false;
	}

	const std::vector<int32_t> & dims = arrType->getDims();
	if (dims.empty()) {
		return false;
	}

	if (node->sons.size() > dims.size()) {
		return false;
	}

	std::vector<Value *> idxVals;
	idxVals.reserve(node->sons.size());

	for (auto idxNode: node->sons) {
		auto idxAst = ir_visit_ast_node(idxNode);
		if (!idxAst) {
			return false;
		}
		node->blockInsts.addInst(idxAst->blockInsts);
		idxVals.push_back(idxAst->val);
	}

	Value * linear = nullptr;
	for (size_t i = 0; i < idxVals.size(); i++) {
		int64_t stride = product_dims(dims, i + 1);
		if (stride == 0) {
			return false;
		}

		Value * term = idxVals[i];
		if (stride != 1) {
			auto strideConst = module->newConstInt((int32_t) stride);
			auto mulInst = new BinaryInstruction(currentFunc, IRInstOperator::IRINST_OP_MUL_I, term, strideConst, IntegerType::getTypeInt());
			node->blockInsts.addInst(mulInst);
			term = mulInst;
		}

		if (!linear) {
			linear = term;
		} else {
			auto addInst = new BinaryInstruction(currentFunc, IRInstOperator::IRINST_OP_ADD_I, linear, term, IntegerType::getTypeInt());
			node->blockInsts.addInst(addInst);
			linear = addInst;
		}
	}

	Type * intPtrType = const_cast<PointerType *>(PointerType::get(IntegerType::getTypeInt()));

	Value * basePtr = base;
	if (!arrType->isPointerLike()) {
		auto decayInst = new GetElementPtrInstruction(currentFunc, base, module->newConstInt(0), intPtrType);
		node->blockInsts.addInst(decayInst);
		basePtr = decayInst;
	}

	auto gepInst = new GetElementPtrInstruction(currentFunc, basePtr, linear, intPtrType);
	node->blockInsts.addInst(gepInst);

	node->val = gepInst;
	return true;
}

bool IRGenerator::ir_array_load(ast_node * node)
{
	if (!ir_array_addr(node)) {
		return false;
	}

	Value * base = module->findVarValue(node->name);
	if (!base || !base->getType()->isArrayType()) {
		return false;
	}
	Instanceof(arrType, ArrayType *, base->getType());
	if (!arrType) {
		return false;
	}
	const std::vector<int32_t> & dims = arrType->getDims();
	if (dims.empty()) {
		return false;
	}

	if (node->sons.size() == dims.size()) {
		Function * currentFunc = module->getCurrentFunction();
		auto loadInst = new LoadInstruction(currentFunc, node->val, IntegerType::getTypeInt());
		node->blockInsts.addInst(loadInst);
		node->val = loadInst;
	}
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

			node->blockInsts.addInst(temp->blockInsts);

			Value * argVal = temp->val;
			if (argVal && argVal->getType()->isArrayType()) {
				Instanceof(arrType, ArrayType *, argVal->getType());
				if (arrType && (!arrType->isPointerLike())) {
					Type * intPtrType = const_cast<PointerType *>(PointerType::get(IntegerType::getTypeInt()));
					auto gepInst = new GetElementPtrInstruction(currentFunc, argVal, module->newConstInt(0), intPtrType);
					node->blockInsts.addInst(gepInst);
					argVal = gepInst;
				}
			}

			realParams.push_back(argVal);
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
	Function * func = module->getCurrentFunction();

	ast_node * left_node = ir_visit_ast_node(node->sons[0]);
	ast_node * right_node = ir_visit_ast_node(node->sons[1]);

	if (!left_node || !right_node) {
		return false;
	}

	Value * left_val = left_node->val;
	Value * right_val = right_node->val;

	node->blockInsts.addInst(left_node->blockInsts);
	node->blockInsts.addInst(right_node->blockInsts);

	// 根据AST关系运算符确定IR比较操作码
	IRInstOperator cmp_op;
	switch (node->node_type) {
		case ast_operator_type::AST_OP_LT:
			cmp_op = IRInstOperator::IRINST_OP_CMP_LT;
			break;
		case ast_operator_type::AST_OP_GT:
			cmp_op = IRInstOperator::IRINST_OP_CMP_GT;
			break;
		case ast_operator_type::AST_OP_LE:
			cmp_op = IRInstOperator::IRINST_OP_CMP_LE;
			break;
		case ast_operator_type::AST_OP_GE:
			cmp_op = IRInstOperator::IRINST_OP_CMP_GE;
			break;
		case ast_operator_type::AST_OP_EQ:
			cmp_op = IRInstOperator::IRINST_OP_CMP_EQ;
			break;
		case ast_operator_type::AST_OP_NE:
			cmp_op = IRInstOperator::IRINST_OP_CMP_NE;
			break;
		default:
			return false;
	}

	// 生成比较指令，结果为i1
	BinaryInstruction * cmp_inst = new BinaryInstruction(
		func, cmp_op, left_val, right_val, IntegerType::getTypeBool());
	node->blockInsts.addInst(cmp_inst);

	if (node->trueLabel != nullptr && node->falseLabel != nullptr) {
		// 用作条件表达式（如if/while条件），产生条件分支
		node->blockInsts.addInst(new CondGotoInstruction(func, cmp_inst, node->trueLabel, node->falseLabel));
		node->val = nullptr;
	} else {
		// 用作值表达式，比较指令的结果就是0/1值
		node->val = cmp_inst;
	}

	return true;
}

/// @brief 逻辑与表达式AST节点翻译成线性中间IR（支持短路求值）
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_logical_and(ast_node * node)
{
	Function * func = module->getCurrentFunction();

	// 如果没有继承标签（独立求值），则需要创建标签和结果变量
	LabelInstruction * true_label = node->trueLabel;
	LabelInstruction * false_label = node->falseLabel;
	LabelInstruction * end_label = nullptr;
	Value * result = nullptr;

	if (!true_label || !false_label) {
		// 独立求值，创建标签用于产生0/1结果值
		true_label = new LabelInstruction(func);
		false_label = new LabelInstruction(func);
		end_label = new LabelInstruction(func);
		result = module->newVarValue(IntegerType::getTypeInt());
		node->trueLabel = true_label;
		node->falseLabel = false_label;
	}

	// 短路的中间标签
	LabelInstruction * and_cont = new LabelInstruction(func);

	// 左操作数：如果为假，跳转到false_label（短路）
	ast_node * left_child = node->sons[0];
	left_child->trueLabel = and_cont;
	left_child->falseLabel = false_label;

	ast_node * left_node = ir_visit_ast_node(left_child);
	if (!left_node) return false;

	// 检查左操作数是否需要产生条件分支
	if (left_node->val != nullptr) {
		left_node->blockInsts.addInst(new CondGotoInstruction(func, left_node->val, left_child->trueLabel, left_child->falseLabel));
	}

	node->blockInsts.addInst(left_node->blockInsts);
	node->blockInsts.addInst(and_cont);

	// 右操作数：如果为真，跳转到true_label
	ast_node * right_child = node->sons[1];
	right_child->trueLabel = true_label;
	right_child->falseLabel = false_label;

	ast_node * right_node = ir_visit_ast_node(right_child);
	if (!right_node) return false;

	// 检查右操作数是否需要产生条件分支
	if (right_node->val != nullptr) {
		right_node->blockInsts.addInst(new CondGotoInstruction(func, right_node->val, right_child->trueLabel, right_child->falseLabel));
	}

	node->blockInsts.addInst(right_node->blockInsts);

	if (end_label) {
		// 独立求值：真出口结果=1，假出口结果=0
		node->blockInsts.addInst(true_label);
		node->blockInsts.addInst(new MoveInstruction(func, result, module->newConstInt(1)));
		node->blockInsts.addInst(new GotoInstruction(func, end_label));
		node->blockInsts.addInst(false_label);
		node->blockInsts.addInst(new MoveInstruction(func, result, module->newConstInt(0)));
		node->blockInsts.addInst(end_label);
		node->val = result;
	} else {
		node->val = nullptr;
	}

	return true;
}

/// @brief 逻辑或表达式AST节点翻译成线性中间IR（支持短路求值）
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_logical_or(ast_node * node)
{
	Function * func = module->getCurrentFunction();

	// 如果没有继承标签（独立求值），则需要创建标签和结果变量
	LabelInstruction * true_label = node->trueLabel;
	LabelInstruction * false_label = node->falseLabel;
	LabelInstruction * end_label = nullptr;
	Value * result = nullptr;

	if (!true_label || !false_label) {
		true_label = new LabelInstruction(func);
		false_label = new LabelInstruction(func);
		end_label = new LabelInstruction(func);
		result = module->newVarValue(IntegerType::getTypeInt());
		node->trueLabel = true_label;
		node->falseLabel = false_label;
	}

	// 短路的中间标签
	LabelInstruction * or_cont = new LabelInstruction(func);

	// 左操作数：如果为真，跳转到true_label（短路）
	ast_node * left_child = node->sons[0];
	left_child->trueLabel = true_label;
	left_child->falseLabel = or_cont;

	ast_node * left_node = ir_visit_ast_node(left_child);
	if (!left_node) return false;

	if (left_node->val != nullptr) {
		left_node->blockInsts.addInst(new CondGotoInstruction(func, left_node->val, left_child->trueLabel, left_child->falseLabel));
	}

	node->blockInsts.addInst(left_node->blockInsts);
	node->blockInsts.addInst(or_cont);

	// 右操作数：如果为真，跳转到true_label，否则到false_label
	ast_node * right_child = node->sons[1];
	right_child->trueLabel = true_label;
	right_child->falseLabel = false_label;

	ast_node * right_node = ir_visit_ast_node(right_child);
	if (!right_node) return false;

	if (right_node->val != nullptr) {
		right_node->blockInsts.addInst(new CondGotoInstruction(func, right_node->val, right_child->trueLabel, right_child->falseLabel));
	}

	node->blockInsts.addInst(right_node->blockInsts);

	if (end_label) {
		// 独立求值：真出口结果=1，假出口结果=0
		node->blockInsts.addInst(true_label);
		node->blockInsts.addInst(new MoveInstruction(func, result, module->newConstInt(1)));
		node->blockInsts.addInst(new GotoInstruction(func, end_label));
		node->blockInsts.addInst(false_label);
		node->blockInsts.addInst(new MoveInstruction(func, result, module->newConstInt(0)));
		node->blockInsts.addInst(end_label);
		node->val = result;
	} else {
		node->val = nullptr;
	}

	return true;
}

/// @brief 逻辑非表达式AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_logical_not(ast_node * node)
{
	Function * func = module->getCurrentFunction();

	// 如果没有继承标签（独立求值），则需要创建标签和结果变量
	LabelInstruction * true_label = node->trueLabel;
	LabelInstruction * false_label = node->falseLabel;
	LabelInstruction * end_label = nullptr;
	Value * result = nullptr;

	if (!true_label || !false_label) {
		true_label = new LabelInstruction(func);
		false_label = new LabelInstruction(func);
		end_label = new LabelInstruction(func);
		result = module->newVarValue(IntegerType::getTypeInt());
	}

	// 逻辑非：翻转真/假出口标签
	ast_node * child = node->sons[0];
	child->trueLabel = false_label;
	child->falseLabel = true_label;

	ast_node * child_node = ir_visit_ast_node(child);
	if (!child_node) return false;

	if (child_node->val != nullptr) {
		child_node->blockInsts.addInst(new CondGotoInstruction(func, child_node->val, child->trueLabel, child->falseLabel));
	}

	node->blockInsts.addInst(child_node->blockInsts);

	if (end_label) {
		// 独立求值：真出口结果=1，假出口结果=0
		node->blockInsts.addInst(true_label);
		node->blockInsts.addInst(new MoveInstruction(func, result, module->newConstInt(1)));
		node->blockInsts.addInst(new GotoInstruction(func, end_label));
		node->blockInsts.addInst(false_label);
		node->blockInsts.addInst(new MoveInstruction(func, result, module->newConstInt(0)));
		node->blockInsts.addInst(end_label);
		node->val = result;
	} else {
		node->val = nullptr;
	}

	return true;
}

/// @brief if语句AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_if(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	// 生成三个label：真语句体入口、假语句体入口、出口
	LabelInstruction * then_label = new LabelInstruction(currentFunc);
	LabelInstruction * else_label = new LabelInstruction(currentFunc);
	LabelInstruction * end_label = new LabelInstruction(currentFunc);

	// 设置条件表达式的继承标签：真出口 → then_label，假出口 → else_label
	ast_node * cond_child = node->sons[0];
	cond_child->trueLabel = then_label;
	cond_child->falseLabel = else_label;

	// 计算条件表达式（其内部会使用继承标签产生条件分支）
	ast_node * cond_node = ir_visit_ast_node(cond_child);
	if (!cond_node) {
		return false;
	}

	node->blockInsts.addInst(cond_node->blockInsts);

	// 如果条件表达式没有消费标签（如简单变量），则在这里产生条件分支
	if (cond_node->val != nullptr) {
		node->blockInsts.addInst(new CondGotoInstruction(currentFunc, cond_node->val, then_label, else_label));
	}

	// then分支
	node->blockInsts.addInst(then_label);
	ast_node * then_node = ir_visit_ast_node(node->sons[1]);
	if (!then_node) {
		return false;
	}
	node->blockInsts.addInst(then_node->blockInsts);
	node->blockInsts.addInst(new GotoInstruction(currentFunc, end_label));

	// else分支（如果存在）
	node->blockInsts.addInst(else_label);
	if (node->sons.size() >= 3) {
		ast_node * else_node = ir_visit_ast_node(node->sons[2]);
		if (!else_node) {
			return false;
		}
		node->blockInsts.addInst(else_node->blockInsts);
	}
	// 无论有无else，都跳转到end（无else时直接穿过else_label）
	node->blockInsts.addInst(new GotoInstruction(currentFunc, end_label));

	// 出口label
	node->blockInsts.addInst(end_label);

	node->val = nullptr;
	return true;
}

/// @brief while语句AST节点翻译成线性中间IR
/// @param node AST节点
/// @return 翻译是否成功，true：成功，false：失败
bool IRGenerator::ir_while(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	// 生成三个label：循环入口、循环体入口、循环出口
	LabelInstruction * cond_label = new LabelInstruction(currentFunc);
	LabelInstruction * body_label = new LabelInstruction(currentFunc);
	LabelInstruction * end_label = new LabelInstruction(currentFunc);

	// 保存当前循环的break和continue标签，用于嵌套循环
	LabelInstruction * prev_break_label = current_break_label;
	LabelInstruction * prev_continue_label = current_continue_label;
	current_break_label = end_label;
	current_continue_label = cond_label;

	// 循环入口标签
	node->blockInsts.addInst(cond_label);

	// 设置条件表达式的继承标签：真出口 → body_label，假出口 → end_label
	ast_node * cond_child = node->sons[0];
	cond_child->trueLabel = body_label;
	cond_child->falseLabel = end_label;

	// 计算条件表达式（其内部会使用继承标签产生条件分支）
	ast_node * cond_node = ir_visit_ast_node(cond_child);
	if (!cond_node) {
		return false;
	}

	node->blockInsts.addInst(cond_node->blockInsts);

	// 如果条件表达式没有消费标签（如简单变量），则在这里产生条件分支
	if (cond_node->val != nullptr) {
		node->blockInsts.addInst(new CondGotoInstruction(currentFunc, cond_node->val, body_label, end_label));
	}

	// 循环体入口标签
	node->blockInsts.addInst(body_label);

	// 循环体
	ast_node * body_node = ir_visit_ast_node(node->sons[1]);
	if (!body_node) {
		return false;
	}

	node->blockInsts.addInst(body_node->blockInsts);
	// 循环体结束后跳回条件检查
	node->blockInsts.addInst(new GotoInstruction(currentFunc, cond_label));

	// 循环出口标签
	node->blockInsts.addInst(end_label);

	// 恢复前一个循环的标签
	current_break_label = prev_break_label;
	current_continue_label = prev_continue_label;

	node->val = nullptr;
	return true;
}

bool IRGenerator::ir_for(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	if (node->needScope) {
		module->enterScope();
	}

	LabelInstruction * cond_label = new LabelInstruction(currentFunc);
	LabelInstruction * body_label = new LabelInstruction(currentFunc);
	LabelInstruction * step_label = new LabelInstruction(currentFunc);
	LabelInstruction * end_label = new LabelInstruction(currentFunc);

	LabelInstruction * prev_break_label = current_break_label;
	LabelInstruction * prev_continue_label = current_continue_label;
	current_break_label = end_label;
	current_continue_label = step_label;

	ast_node * init_child = node->sons.size() > 0 ? node->sons[0] : nullptr;
	ast_node * cond_child = node->sons.size() > 1 ? node->sons[1] : nullptr;
	ast_node * step_child = node->sons.size() > 2 ? node->sons[2] : nullptr;
	ast_node * body_child = node->sons.size() > 3 ? node->sons[3] : nullptr;

	if (init_child) {
		ast_node * init_node = ir_visit_ast_node(init_child);
		if (!init_node) {
			return false;
		}
		node->blockInsts.addInst(init_node->blockInsts);
	}

	node->blockInsts.addInst(cond_label);

	if (!cond_child) {
		cond_child = new ast_node(digit_int_attr{1, -1});
	}

	cond_child->trueLabel = body_label;
	cond_child->falseLabel = end_label;
	ast_node * cond_node = ir_visit_ast_node(cond_child);
	if (!cond_node) {
		return false;
	}
	node->blockInsts.addInst(cond_node->blockInsts);
	if (cond_node->val != nullptr) {
		node->blockInsts.addInst(new CondGotoInstruction(currentFunc, cond_node->val, body_label, end_label));
	}

	node->blockInsts.addInst(body_label);
	if (body_child) {
		ast_node * body_node = ir_visit_ast_node(body_child);
		if (!body_node) {
			return false;
		}
		node->blockInsts.addInst(body_node->blockInsts);
	}
	node->blockInsts.addInst(new GotoInstruction(currentFunc, step_label));

	node->blockInsts.addInst(step_label);
	if (step_child) {
		ast_node * step_node = ir_visit_ast_node(step_child);
		if (!step_node) {
			return false;
		}
		node->blockInsts.addInst(step_node->blockInsts);
	}
	node->blockInsts.addInst(new GotoInstruction(currentFunc, cond_label));

	node->blockInsts.addInst(end_label);

	current_break_label = prev_break_label;
	current_continue_label = prev_continue_label;

	if (node->needScope) {
		module->leaveScope();
	}

	node->val = nullptr;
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

bool IRGenerator::ir_inc_dec(ast_node * node, bool isInc, bool isPrefix)
{
	Function * currentFunc = module->getCurrentFunction();
	if (!currentFunc) {
		node->val = nullptr;
		return true;
	}

	if (node->sons.empty() || node->sons[0] == nullptr) {
		node->val = nullptr;
		return true;
	}

	ast_node * lvalAst = node->sons[0];

	Value * one = module->newConstInt(1);

	if (lvalAst->node_type == ast_operator_type::AST_OP_ARRAY_ADDR) {
		ast_node * addrNode = ir_visit_ast_node(lvalAst);
		if (!addrNode) {
			return false;
		}
		node->blockInsts.addInst(addrNode->blockInsts);
		Value * ptr = addrNode->val;
		auto intType = IntegerType::getTypeInt();
		auto loadInst = new LoadInstruction(currentFunc, ptr, intType);
		node->blockInsts.addInst(loadInst);
		Value * base = loadInst;
		auto op = isInc ? IRInstOperator::IRINST_OP_ADD_I : IRInstOperator::IRINST_OP_SUB_I;
		auto calcInst = new BinaryInstruction(currentFunc, op, base, one, intType);
		node->blockInsts.addInst(calcInst);
		node->blockInsts.addInst(new StoreInstruction(currentFunc, ptr, calcInst));
		node->val = isPrefix ? (Value *) calcInst : (Value *) loadInst;
		return true;
	}

	if (lvalAst->node_type == ast_operator_type::AST_OP_LEAF_VAR_ID) {
		ast_node * idNode = ir_visit_ast_node(lvalAst);
		if (!idNode) {
			return false;
		}
		node->blockInsts.addInst(idNode->blockInsts);
		Value * var = idNode->val;
		auto intType = IntegerType::getTypeInt();
		auto op = isInc ? IRInstOperator::IRINST_OP_ADD_I : IRInstOperator::IRINST_OP_SUB_I;

		if (isPrefix) {
			auto calcInst = new BinaryInstruction(currentFunc, op, var, one, intType);
			node->blockInsts.addInst(calcInst);
			node->blockInsts.addInst(new MoveInstruction(currentFunc, var, calcInst));
			node->val = calcInst;
			return true;
		}

		Value * oldTmp = module->newVarValue(intType, "");
		node->blockInsts.addInst(new MoveInstruction(currentFunc, oldTmp, var));
		auto calcInst = new BinaryInstruction(currentFunc, op, oldTmp, one, intType);
		node->blockInsts.addInst(calcInst);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, var, calcInst));
		node->val = oldTmp;
		return true;
	}

	ast_node * v = ir_visit_ast_node(lvalAst);
	if (!v) {
		return false;
	}
	node->blockInsts.addInst(v->blockInsts);
	node->val = v->val;
	return true;
}

bool IRGenerator::ir_pre_inc(ast_node * node)
{
	return ir_inc_dec(node, true, true);
}

bool IRGenerator::ir_pre_dec(ast_node * node)
{
	return ir_inc_dec(node, false, true);
}

bool IRGenerator::ir_post_inc(ast_node * node)
{
	return ir_inc_dec(node, true, false);
}

bool IRGenerator::ir_post_dec(ast_node * node)
{
	return ir_inc_dec(node, false, false);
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
