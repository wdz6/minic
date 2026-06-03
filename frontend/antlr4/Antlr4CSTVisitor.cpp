///
/// @file Antlr4CSTVisitor.cpp
/// @brief Antlr4的具体语法树的遍历产生AST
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

#include <string>

#include "Antlr4CSTVisitor.h"
#include "AST.h"
#include "AttrType.h"
#include "ArrayType.h"

#define Instanceof(res, type, var) auto res = dynamic_cast<type>(var)

namespace {

static ast_node * createEmptyStmtNode()
{
	auto node = ast_node::New(ast_operator_type::AST_OP_BLOCK);
	node->needScope = false;
	return node;
}

static ast_node * buildWritableLVal(MiniCParser::LValContext * lvalCtx, MiniCCSTVisitor & visitor)
{
	if (lvalCtx->expr().empty()) {
		auto varId = lvalCtx->T_ID()->getText();
		int64_t lineNo = (int64_t) lvalCtx->T_ID()->getSymbol()->getLine();
		return ast_node::New(varId, lineNo);
	}

	auto varId = lvalCtx->T_ID()->getText();
	int64_t lineNo = (int64_t) lvalCtx->T_ID()->getSymbol()->getLine();

	auto addrNode = ast_node::New(ast_operator_type::AST_OP_ARRAY_ADDR);
	addrNode->name = varId;
	addrNode->line_no = lineNo;

	for (auto idxExprCtx: lvalCtx->expr()) {
		auto idxExprNode = std::any_cast<ast_node *>(visitor.visit(idxExprCtx));
		(void) addrNode->insert_son_node(idxExprNode);
	}

	return addrNode;
}

} // namespace

/// @brief 构造函数
MiniCCSTVisitor::MiniCCSTVisitor()
{}

/// @brief 析构函数
MiniCCSTVisitor::~MiniCCSTVisitor()
{}

/// @brief 遍历CST产生AST
/// @param root CST语法树的根结点
/// @return AST的根节点
ast_node * MiniCCSTVisitor::run(MiniCParser::CompileUnitContext * root)
{
	return std::any_cast<ast_node *>(visitCompileUnit(root));
}

/// @brief 非终结运算符compileUnit的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitCompileUnit(MiniCParser::CompileUnitContext * ctx)
{
	// compileUnit: (funcDef | varDecl)* EOF

	// 请注意这里必须先遍历全局变量后遍历函数。肯定可以确保全局变量先声明后使用的规则，但有些情况却不能检查出。
	// 事实上可能函数A后全局变量B后函数C，这时在函数A中是不能使用变量B的，需要报语义错误，但目前的处理不会。
	// 因此在进行语义检查时，可能追加检查行号和列号，如果函数的行号/列号在全局变量的行号/列号的前面则需要报语义错误
	// TODO 请追加实现。

	ast_node * temp_node;
	ast_node * compileUnitNode = ast_node::New(ast_operator_type::AST_OP_COMPILE_UNIT);

	// 可能多个变量，因此必须循环遍历
	for (auto varCtx: ctx->varDecl()) {

		// 变量函数定义
		temp_node = std::any_cast<ast_node *>(visitVarDecl(varCtx));
		(void) compileUnitNode->insert_son_node(temp_node);
	}

	// 可能有多个函数，因此必须循环遍历
	for (auto funcCtx: ctx->funcDef()) {

		// 变量函数定义
		temp_node = std::any_cast<ast_node *>(visitFuncDef(funcCtx));
		(void) compileUnitNode->insert_son_node(temp_node);
	}

	return compileUnitNode;
}

/// @brief 非终结运算符funcDef的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitFuncDef(MiniCParser::FuncDefContext * ctx)
{
	// 识别的文法产生式：funcDef: funcType T_ID T_L_PAREN formalParamList? T_R_PAREN block;
	type_attr funcReturnType = std::any_cast<type_attr>(visitFuncType(ctx->funcType()));

	// 创建函数名的标识符终结符节点，终结符
	char * id = strdup(ctx->T_ID()->getText().c_str());

	var_id_attr funcId{id, (int64_t) ctx->T_ID()->getSymbol()->getLine()};

	ast_node * formalParamsNode = nullptr;
	if (ctx->formalParamList()) {
		formalParamsNode = std::any_cast<ast_node *>(visitFormalParamList(ctx->formalParamList()));
	}

	// 遍历block结点创建函数体节点，非终结符
	auto blockNode = std::any_cast<ast_node *>(visitBlock(ctx->block()));

	// 创建函数定义的节点，孩子有类型，函数名，语句块和形参(实际上无)
	// create_func_def函数内会释放funcId中指向的标识符空间，切记，之后不要再释放，之前一定要是通过strdup函数或者malloc分配的空间
	return ast_node::create_func_def(funcReturnType, funcId, blockNode, formalParamsNode);
}

std::any MiniCCSTVisitor::visitFuncType(MiniCParser::FuncTypeContext * ctx)
{
	type_attr attr{BasicType::TYPE_VOID, -1};

	if (ctx->T_INT()) {
		attr.type = BasicType::TYPE_INT;
		attr.lineno = (int64_t) ctx->T_INT()->getSymbol()->getLine();
	} else if (ctx->T_VOID()) {
		attr.type = BasicType::TYPE_VOID;
		attr.lineno = (int64_t) ctx->T_VOID()->getSymbol()->getLine();
	}

	return attr;
}

std::any MiniCCSTVisitor::visitFormalParamList(MiniCParser::FormalParamListContext * ctx)
{
	auto paramListNode = ast_node::New(ast_operator_type::AST_OP_FUNC_FORMAL_PARAMS);

	for (auto paramCtx: ctx->formalParam()) {
		auto paramNode = std::any_cast<ast_node *>(visitFormalParam(paramCtx));
		(void) paramListNode->insert_son_node(paramNode);
	}

	return paramListNode;
}

std::any MiniCCSTVisitor::visitFormalParam(MiniCParser::FormalParamContext * ctx)
{
	type_attr typeAttr = std::any_cast<type_attr>(visitBasicType(ctx->basicType()));

	auto varId = ctx->T_ID()->getText();
	int64_t lineNo = (int64_t) ctx->T_ID()->getSymbol()->getLine();

	ast_node * id_node = ast_node::New(varId, lineNo);

	Type * baseType = ast_node::typeAttr2Type(typeAttr);
	Type * varType = baseType;

	// 数组形参：形参传递的是首地址；第1维记为0，其它维度取声明值
	const std::string text = ctx->getText();
	size_t bracketCount = 0;
	for (char ch: text) {
		if (ch == '[') {
			bracketCount++;
		}
	}

	if (bracketCount > 0) {
		std::vector<int32_t> dims;
		dims.reserve(bracketCount);
		dims.push_back(0);

		auto digitTokens = ctx->T_DIGIT();
		size_t digitIndex = 0;
		for (size_t dimIndex = 1; dimIndex < bracketCount; dimIndex++) {
			if (digitIndex < digitTokens.size()) {
				dims.push_back((int32_t) std::stoll(digitTokens[digitIndex++]->getText()));
			} else {
				dims.push_back(0);
			}
		}

		varType = new ArrayType(baseType, dims);
	}

	ast_node * type_node = ast_node::New(varType);

	return ast_node::New(ast_operator_type::AST_OP_VAR_DECL, type_node, id_node);
}

/// @brief 非终结运算符block的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitBlock(MiniCParser::BlockContext * ctx)
{
	// 识别的文法产生式：block : T_L_BRACE blockItemList? T_R_BRACE';
	if (!ctx->blockItemList()) {
		// 语句块没有语句

		// 为了方便创建一个空的Block节点
		return ast_node::New(ast_operator_type::AST_OP_BLOCK);
	}

	// 语句块含有语句

	// 内部创建Block节点，并把语句加入，这里不需要创建Block节点
	return visitBlockItemList(ctx->blockItemList());
}

/// @brief 非终结运算符blockItemList的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitBlockItemList(MiniCParser::BlockItemListContext * ctx)
{
	// 识别的文法产生式：blockItemList : blockItem +;
	// 正闭包 循环 至少一个blockItem
	auto block_node = ast_node::New(ast_operator_type::AST_OP_BLOCK);

	for (auto blockItemCtx: ctx->blockItem()) {

		// 非终结符，需遍历
		auto blockItem = std::any_cast<ast_node *>(visitBlockItem(blockItemCtx));

		// 插入到块节点中
		(void) block_node->insert_son_node(blockItem);
	}

	return block_node;
}

///
/// @brief 非终结运算符blockItem的遍历
/// @param ctx CST上下文
///
std::any MiniCCSTVisitor::visitBlockItem(MiniCParser::BlockItemContext * ctx)
{
	// 识别的文法产生式：blockItem : statement | varDecl
	if (ctx->statement()) {
		// 语句识别

		return visitStatement(ctx->statement());
	} else if (ctx->varDecl()) {
		return visitVarDecl(ctx->varDecl());
	}

	return nullptr;
}

/// @brief 非终结运算符statement中的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitStatement(MiniCParser::StatementContext * ctx)
{
	// 识别所有statement alternatives
	if (auto assignCtx = dynamic_cast<MiniCParser::AssignStatementContext *>(ctx)) {
		return visitAssignStatement(assignCtx);
	} else if (auto returnCtx = dynamic_cast<MiniCParser::ReturnStatementContext *>(ctx)) {
		return visitReturnStatement(returnCtx);
	} else if (auto ifCtx = dynamic_cast<MiniCParser::IfStatementContext *>(ctx)) {
		return visitIfStatement(ifCtx);
	} else if (auto whileCtx = dynamic_cast<MiniCParser::WhileStatementContext *>(ctx)) {
		return visitWhileStatement(whileCtx);
	} else if (auto forCtx = dynamic_cast<MiniCParser::ForStatementContext *>(ctx)) {
		return visitForStatement(forCtx);
	} else if (auto breakCtx = dynamic_cast<MiniCParser::BreakStatementContext *>(ctx)) {
		return visitBreakStatement(breakCtx);
	} else if (auto continueCtx = dynamic_cast<MiniCParser::ContinueStatementContext *>(ctx)) {
		return visitContinueStatement(continueCtx);
	} else if (auto blockCtx = dynamic_cast<MiniCParser::BlockStatementContext *>(ctx)) {
		return visitBlockStatement(blockCtx);
	} else if (auto exprCtx = dynamic_cast<MiniCParser::ExpressionStatementContext *>(ctx)) {
		return visitExpressionStatement(exprCtx);
	}

	return nullptr;
}

std::any MiniCCSTVisitor::visitReturnStatement(MiniCParser::ReturnStatementContext * ctx)
{
	// 识别的文法产生式：returnStatement -> T_RETURN expr? T_SEMICOLON

	if (ctx->expr()) {
		auto exprNode = std::any_cast<ast_node *>(visitExpr(ctx->expr()));
		return ast_node::New(ast_operator_type::AST_OP_RETURN, exprNode);
	}

	return ast_node::New(ast_operator_type::AST_OP_RETURN);
}

/// @brief 非终结运算符expr的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitExpr(MiniCParser::ExprContext * ctx)
{
	// 识别产生式：expr: logicalOrExp;

	return visitLogicalOrExp(ctx->logicalOrExp());
}

std::any MiniCCSTVisitor::visitLogicalOrExp(MiniCParser::LogicalOrExpContext * ctx)
{
	// 识别的文法产生式：logicalOrExp : logicalAndExp (T_OR logicalAndExp)*;

	if (ctx->T_OR().empty()) {
		// 没有T_OR运算符，则只识别第一个logicalAndExp
		return visitLogicalAndExp(ctx->logicalAndExp()[0]);
	}

	ast_node *left, *right;

	auto opsCount = ctx->T_OR().size();

	for (int k = 0; k < (int) opsCount; k++) {

		if (k == 0) {
			// 左操作数
			left = std::any_cast<ast_node *>(visitLogicalAndExp(ctx->logicalAndExp()[k]));
		}

		// 右操作数
		right = std::any_cast<ast_node *>(visitLogicalAndExp(ctx->logicalAndExp()[k + 1]));

		// 新建结点作为下一个运算符的右操作符
		left = ast_node::New(ast_operator_type::AST_OP_OR, left, right);
	}

	return left;
}

std::any MiniCCSTVisitor::visitLogicalAndExp(MiniCParser::LogicalAndExpContext * ctx)
{
	// 识别的文法产生式：logicalAndExp : relationalExp (T_AND relationalExp)*;

	if (ctx->T_AND().empty()) {
		// 没有T_AND运算符，则只识别第一个relationalExp
		return visitRelationalExp(ctx->relationalExp()[0]);
	}

	ast_node *left, *right;

	auto opsCount = ctx->T_AND().size();

	for (int k = 0; k < (int) opsCount; k++) {

		if (k == 0) {
			// 左操作数
			left = std::any_cast<ast_node *>(visitRelationalExp(ctx->relationalExp()[k]));
		}

		// 右操作数
		right = std::any_cast<ast_node *>(visitRelationalExp(ctx->relationalExp()[k + 1]));

		// 新建结点作为下一个运算符的右操作符
		left = ast_node::New(ast_operator_type::AST_OP_AND, left, right);
	}

	return left;
}

std::any MiniCCSTVisitor::visitRelationalExp(MiniCParser::RelationalExpContext * ctx)
{
	// 识别的文法产生式：relationalExp : addExp (relOp addExp)*;

	if (ctx->relOp().empty()) {
		// 没有relOp运算符，则只识别第一个addExp
		return visitAddExp(ctx->addExp()[0]);
	}

	ast_node *left, *right;

	auto opsCtxVec = ctx->relOp();

	for (int k = 0; k < (int) opsCtxVec.size(); k++) {

		// 获取运算符
		ast_operator_type op = std::any_cast<ast_operator_type>(visitRelOp(opsCtxVec[k]));

		if (k == 0) {
			// 左操作数
			left = std::any_cast<ast_node *>(visitAddExp(ctx->addExp()[k]));
		}

		// 右操作数
		right = std::any_cast<ast_node *>(visitAddExp(ctx->addExp()[k + 1]));

		// 新建结点作为下一个运算符的左操作符
		left = ast_node::New(op, left, right);
	}

	return left;
}

std::any MiniCCSTVisitor::visitRelOp(MiniCParser::RelOpContext * ctx)
{
	// 识别的文法产生式：relOp : T_LT | T_GT | T_LE | T_GE | T_EQ | T_NE

	if (ctx->T_LT()) {
		return std::any(ast_operator_type::AST_OP_LT);
	} else if (ctx->T_GT()) {
		return std::any(ast_operator_type::AST_OP_GT);
	} else if (ctx->T_LE()) {
		return std::any(ast_operator_type::AST_OP_LE);
	} else if (ctx->T_GE()) {
		return std::any(ast_operator_type::AST_OP_GE);
	} else if (ctx->T_EQ()) {
		return std::any(ast_operator_type::AST_OP_EQ);
	} else if (ctx->T_NE()) {
		return std::any(ast_operator_type::AST_OP_NE);
	}

	return std::any(ast_operator_type::AST_OP_MAX);
}

std::any MiniCCSTVisitor::visitAssignStatement(MiniCParser::AssignStatementContext * ctx)
{
	// 识别文法产生式：assignStatement: lVal T_ASSIGN expr T_SEMICOLON

	// 赋值左侧左值Lval遍历产生节点
	ast_node * lvalNode = nullptr;
	auto lvalCtx = ctx->lVal();
	if (lvalCtx->expr().empty()) {
		lvalNode = std::any_cast<ast_node *>(visitLVal(lvalCtx));
	} else {
		auto varId = lvalCtx->T_ID()->getText();
		int64_t lineNo = (int64_t) lvalCtx->T_ID()->getSymbol()->getLine();

		auto addrNode = ast_node::New(ast_operator_type::AST_OP_ARRAY_ADDR);
		addrNode->name = varId;
		addrNode->line_no = lineNo;

		for (auto idxExprCtx: lvalCtx->expr()) {
			auto idxExprNode = std::any_cast<ast_node *>(visitExpr(idxExprCtx));
			(void) addrNode->insert_son_node(idxExprNode);
		}

		lvalNode = addrNode;
	}

	// 赋值右侧expr遍历
	auto exprNode = std::any_cast<ast_node *>(visitExpr(ctx->expr()));

	// 创建一个AST_OP_ASSIGN类型的中间节点，孩子为Lval和Expr
	return ast_node::New(ast_operator_type::AST_OP_ASSIGN, lvalNode, exprNode);
}

std::any MiniCCSTVisitor::visitBlockStatement(MiniCParser::BlockStatementContext * ctx)
{
	// 识别文法产生式 blockStatement: block

	return visitBlock(ctx->block());
}

std::any MiniCCSTVisitor::visitAddExp(MiniCParser::AddExpContext * ctx)
{
	// 识别的文法产生式：addExp : mulExp (addOp mulExp)*;

	if (ctx->addOp().empty()) {

		// 没有addOp运算符，则说明闭包识别为0，只识别了第一个非终结符mulExp
		return visitMulExp(ctx->mulExp()[0]);
	}

	ast_node *left, *right;

	// 存在addOp运算符，自
	auto opsCtxVec = ctx->addOp();

	// 有操作符，肯定会进循环，使得right设置正确的值
	for (int k = 0; k < (int) opsCtxVec.size(); k++) {

		// 获取运算符
		ast_operator_type op = std::any_cast<ast_operator_type>(visitAddOp(opsCtxVec[k]));

		if (k == 0) {

			// 左操作数
			left = std::any_cast<ast_node *>(visitMulExp(ctx->mulExp()[k]));
		}

		// 右操作数
		right = std::any_cast<ast_node *>(visitMulExp(ctx->mulExp()[k + 1]));

		// 新建结点作为下一个运算符的右操作符
		left = ast_node::New(op, left, right);
	}

	return left;
}

/// @brief 非终结运算符addOp的遍历
/// @param ctx CST上下文
std::any MiniCCSTVisitor::visitAddOp(MiniCParser::AddOpContext * ctx)
{
	// 识别的文法产生式：addOp : T_ADD | T_SUB

	if (ctx->T_ADD()) {
		return ast_operator_type::AST_OP_ADD;
	} else {
		return ast_operator_type::AST_OP_SUB;
	}
}

std::any MiniCCSTVisitor::visitMulExp(MiniCParser::MulExpContext * ctx)
{
	// 识别的文法产生式：mulExp : unaryExp (mulOp unaryExp)*;

	if (ctx->mulOp().empty()) {

		// 没有mulOp运算符，则说明闭包识别为0，只识别了第一个非终结符unaryExp
		return visit(ctx->unaryExp()[0]);
	}

	ast_node *left, *right;

	// 存在mulOp运算符
	auto opsCtxVec = ctx->mulOp();

	// 有操作符，肯定会进循环，使得right设置正确的值
	for (int k = 0; k < (int) opsCtxVec.size(); k++) {

		// 获取运算符
		ast_operator_type op = std::any_cast<ast_operator_type>(visitMulOp(opsCtxVec[k]));

		if (k == 0) {

			// 左操作数
			left = std::any_cast<ast_node *>(visit(ctx->unaryExp()[k]));
		}

		// 右操作数
		right = std::any_cast<ast_node *>(visit(ctx->unaryExp()[k + 1]));

		// 新建结点作为下一个运算符的右操作符
		left = ast_node::New(op, left, right);
	}

	return left;
}

std::any MiniCCSTVisitor::visitMulOp(MiniCParser::MulOpContext * ctx)
{
	// 识别的文法产生式：mulOp: T_MUL | T_DIV | T_MOD;

	if (ctx->T_MUL()) {
		return ast_operator_type::AST_OP_MUL;
	} else if (ctx->T_DIV()) {
		return ast_operator_type::AST_OP_DIV;
	} else {
		return ast_operator_type::AST_OP_MOD;
	}
}

std::any MiniCCSTVisitor::visitUnaryNegation(MiniCParser::UnaryNegationContext * ctx)
{
	// 识别文法产生式：unaryExp: T_SUB unaryExp # unaryNegation

	// 遍历子表达式
	auto exprNode = std::any_cast<ast_node *>(visit(ctx->unaryExp()));

	// 创建AST_OP_NEG节点
	return ast_node::New(ast_operator_type::AST_OP_NEG, exprNode);
}

std::any MiniCCSTVisitor::visitUnaryNot(MiniCParser::UnaryNotContext * ctx)
{
	// 识别文法产生式：unaryExp: T_NOT unaryExp # unaryNot

	// 遍历子表达式
	auto exprNode = std::any_cast<ast_node *>(visit(ctx->unaryExp()));

	// 创建AST_OP_NOT节点
	return ast_node::New(ast_operator_type::AST_OP_NOT, exprNode);
}

std::any MiniCCSTVisitor::visitUnaryPreInc(MiniCParser::UnaryPreIncContext * ctx)
{
	// unaryExp: T_INC lVal # unaryPreInc
	auto lvalNode = buildWritableLVal(ctx->lVal(), *this);
	return ast_node::New(ast_operator_type::AST_OP_PRE_INC, lvalNode);
}

std::any MiniCCSTVisitor::visitUnaryPreDec(MiniCParser::UnaryPreDecContext * ctx)
{
	// unaryExp: T_DEC lVal # unaryPreDec
	auto lvalNode = buildWritableLVal(ctx->lVal(), *this);
	return ast_node::New(ast_operator_type::AST_OP_PRE_DEC, lvalNode);
}

std::any MiniCCSTVisitor::visitPrimaryExpression(MiniCParser::PrimaryExpressionContext * ctx)
{
	// 识别文法产生式：primaryExp # primaryExpression

	return visitPrimaryExp(ctx->primaryExp());
}

std::any MiniCCSTVisitor::visitFunctionCallExpression(MiniCParser::FunctionCallExpressionContext * ctx)
{
	// 识别文法产生式：T_ID T_L_PAREN realParamList? T_R_PAREN # functionCallExpression

	// 创建函数调用名终结符节点
	ast_node * funcname_node = ast_node::New(ctx->T_ID()->getText(), (int64_t) ctx->T_ID()->getSymbol()->getLine());

	// 实参列表
	ast_node * paramListNode = nullptr;

	// 函数调用
	if (ctx->realParamList()) {
		// 有参数
		paramListNode = std::any_cast<ast_node *>(visitRealParamList(ctx->realParamList()));
	}

	// 创建函数调用节点，其孩子为被调用函数名和实参，
	return ast_node::create_func_call(funcname_node, paramListNode);
}

std::any MiniCCSTVisitor::visitPrimaryExp(MiniCParser::PrimaryExpContext * ctx)
{
	// 识别文法产生式 primaryExp: T_L_PAREN expr T_R_PAREN | T_DIGIT | lVal (T_INC | T_DEC)?;

	ast_node * node = nullptr;

	if (ctx->T_DIGIT()) {
		// 无符号整型字面量
		// 识别 primaryExp: T_DIGIT

		uint32_t val = (uint32_t) stoull(ctx->T_DIGIT()->getText(), nullptr, 0);
		int64_t lineNo = (int64_t) ctx->T_DIGIT()->getSymbol()->getLine();
		node = ast_node::New(digit_int_attr{val, lineNo});
	} else if (ctx->lVal()) {
		if (ctx->T_INC() || ctx->T_DEC()) {
			auto writable = buildWritableLVal(ctx->lVal(), *this);
			node = ast_node::New(ctx->T_INC() ? ast_operator_type::AST_OP_POST_INC : ast_operator_type::AST_OP_POST_DEC, writable);
		} else {
			// 具有左值的表达式
			// 识别 primaryExp: lVal
			node = std::any_cast<ast_node *>(visitLVal(ctx->lVal()));
		}
	} else if (ctx->expr()) {
		// 带有括号的表达式
		// primaryExp: T_L_PAREN expr T_R_PAREN
		node = std::any_cast<ast_node *>(visitExpr(ctx->expr()));
	}

	return node;
}

std::any MiniCCSTVisitor::visitLVal(MiniCParser::LValContext * ctx)
{
	// 识别文法产生式：lVal: T_ID ('[' expr ']')*;

	auto varId = ctx->T_ID()->getText();
	int64_t lineNo = (int64_t) ctx->T_ID()->getSymbol()->getLine();

	// 无下标：返回标识符叶子节点（变量/数组名）
	if (ctx->expr().empty()) {
		return ast_node::New(varId, lineNo);
	}

	// 有下标：数组元素取值
	auto loadNode = ast_node::New(ast_operator_type::AST_OP_ARRAY_LOAD);
	loadNode->name = varId;
	loadNode->line_no = lineNo;

	for (auto idxExprCtx: ctx->expr()) {
		auto idxExprNode = std::any_cast<ast_node *>(visitExpr(idxExprCtx));
		(void) loadNode->insert_son_node(idxExprNode);
	}

	return loadNode;
}

std::any MiniCCSTVisitor::visitVarDecl(MiniCParser::VarDeclContext * ctx)
{
	// varDecl: T_STATIC? basicType varDef (T_COMMA varDef)* T_SEMICOLON;

	// 声明语句节点
	ast_node * stmt_node = ast_node::New(ast_operator_type::AST_OP_DECL_STMT);

	// 类型节点
	type_attr typeAttr = std::any_cast<type_attr>(visitBasicType(ctx->basicType()));
	bool isStatic = ctx->T_STATIC() != nullptr;

	for (auto & varCtx: ctx->varDef()) {
		// 变量名
		auto varId = varCtx->T_ID()->getText();
		int64_t lineNo = (int64_t) varCtx->T_ID()->getSymbol()->getLine();

		ast_node * id_node = ast_node::New(varId, lineNo);

		// 变量类型（支持数组）
		Type * baseType = ast_node::typeAttr2Type(typeAttr);
		Type * varType = baseType;

		std::vector<int32_t> dims;
		for (auto dimTok: varCtx->T_DIGIT()) {
			dims.push_back((int32_t) std::stoll(dimTok->getText()));
		}
		if (!dims.empty()) {
			varType = new ArrayType(baseType, dims);
		}

		ast_node * type_node = ast_node::New(varType);

		// 创建变量定义节点
		ast_node * decl_node = ast_node::New(ast_operator_type::AST_OP_VAR_DECL, type_node, id_node);
		decl_node->isStatic = isStatic;

		if (varCtx->expr()) {
			auto initNode = std::any_cast<ast_node *>(visitExpr(varCtx->expr()));
			(void) decl_node->insert_son_node(initNode);
		}

		// 插入到变量声明语句
		(void) stmt_node->insert_son_node(decl_node);
	}

	return stmt_node;
}

std::any MiniCCSTVisitor::visitVarDef(MiniCParser::VarDefContext * ctx)
{
	// varDef: T_ID ('[' T_DIGIT ']')*;

	auto varId = ctx->T_ID()->getText();

	// 获取行号
	int64_t lineNo = (int64_t) ctx->T_ID()->getSymbol()->getLine();

	return ast_node::New(varId, lineNo);
}

std::any MiniCCSTVisitor::visitBasicType(MiniCParser::BasicTypeContext * ctx)
{
	// basicType: T_INT;
	type_attr attr{BasicType::TYPE_VOID, -1};
	if (ctx->T_INT()) {
		attr.type = BasicType::TYPE_INT;
		attr.lineno = (int64_t) ctx->T_INT()->getSymbol()->getLine();
	}

	return attr;
}

std::any MiniCCSTVisitor::visitRealParamList(MiniCParser::RealParamListContext * ctx)
{
	// 识别的文法产生式：realParamList : expr (T_COMMA expr)*;

	auto paramListNode = ast_node::New(ast_operator_type::AST_OP_FUNC_REAL_PARAMS);

	for (auto paramCtx: ctx->expr()) {

		auto paramNode = std::any_cast<ast_node *>(visitExpr(paramCtx));

		paramListNode->insert_son_node(paramNode);
	}

	return paramListNode;
}

std::any MiniCCSTVisitor::visitExpressionStatement(MiniCParser::ExpressionStatementContext * ctx)
{
	// 识别文法产生式  expr ? T_SEMICOLON #expressionStatement;
	if (ctx->expr()) {
		// 表达式语句

		// 遍历expr非终结符，创建表达式节点后返回
		return visitExpr(ctx->expr());
	} else {
		// 空语句

		// 直接返回空指针，需要再把语句加入到语句块时要注意判断，空语句不要加入
		return nullptr;
	}
}
std::any MiniCCSTVisitor::visitIfStatement(MiniCParser::IfStatementContext * ctx)
{
	// 识别的文法产生式：T_IF T_L_PAREN expr T_R_PAREN statement (T_ELSE statement)?
	
	// 获取条件表达式
	ast_node * cond = std::any_cast<ast_node *>(visitExpr(ctx->expr()));
	
	// 获取then分支
	ast_node * then_stmt = std::any_cast<ast_node *>(visitStatement(ctx->statement(0)));
	
	// 获取else分支（如果存在）
	ast_node * else_stmt = nullptr;
	if (ctx->T_ELSE()) {
		else_stmt = std::any_cast<ast_node *>(visitStatement(ctx->statement(1)));
	}
	
	// 创建if节点
	return ast_node::create_if_stmt(cond, then_stmt, else_stmt);
}

std::any MiniCCSTVisitor::visitWhileStatement(MiniCParser::WhileStatementContext * ctx)
{
	// 识别的文法产生式：T_WHILE T_L_PAREN expr T_R_PAREN statement
	
	// 获取条件表达式
	ast_node * cond = std::any_cast<ast_node *>(visitExpr(ctx->expr()));
	
	// 获取循环体
	ast_node * body = std::any_cast<ast_node *>(visitStatement(ctx->statement()));
	
	// 创建while节点
	return ast_node::create_while_stmt(cond, body);
}

std::any MiniCCSTVisitor::visitForStatement(MiniCParser::ForStatementContext * ctx)
{
	// T_FOR '(' forInit? ';' expr? ';' forStep? ')' statement
	int64_t lineNo = (int64_t) ctx->T_FOR()->getSymbol()->getLine();

	ast_node * initNode = createEmptyStmtNode();
	if (ctx->forInit()) {
		auto initCtx = ctx->forInit();
		if (initCtx->forInitDecl()) {
			auto declCtx = initCtx->forInitDecl();
			ast_node * stmt_node = ast_node::New(ast_operator_type::AST_OP_DECL_STMT);

			type_attr typeAttr = std::any_cast<type_attr>(visitBasicType(declCtx->basicType()));
			Type * baseType = ast_node::typeAttr2Type(typeAttr);

			for (auto & varCtx: declCtx->forVarDef()) {
				auto varId = varCtx->T_ID()->getText();
				int64_t varLine = (int64_t) varCtx->T_ID()->getSymbol()->getLine();

				ast_node * id_node = ast_node::New(varId, varLine);

				Type * varType = baseType;
				std::vector<int32_t> dims;
				for (auto dimTok: varCtx->T_DIGIT()) {
					dims.push_back((int32_t) std::stoll(dimTok->getText()));
				}
				if (!dims.empty()) {
					varType = new ArrayType(baseType, dims);
				}

				ast_node * type_node = ast_node::New(varType);
				ast_node * decl_node = ast_node::New(ast_operator_type::AST_OP_VAR_DECL, type_node, id_node);

				if (varCtx->expr()) {
					auto initExpr = std::any_cast<ast_node *>(visitExpr(varCtx->expr()));
					(void) decl_node->insert_son_node(initExpr);
				}

				(void) stmt_node->insert_son_node(decl_node);
			}

			initNode = stmt_node;
		} else if (initCtx->forAssignOrExpr()) {
			auto ae = initCtx->forAssignOrExpr();
			if (ae->lVal()) {
				auto writable = buildWritableLVal(ae->lVal(), *this);
				auto rhs = std::any_cast<ast_node *>(visitExpr(ae->expr()));
				initNode = ast_node::New(ast_operator_type::AST_OP_ASSIGN, writable, rhs);
			} else {
				initNode = std::any_cast<ast_node *>(visitExpr(ae->expr()));
			}
		}
	}

	ast_node * condNode = nullptr;
	if (ctx->expr()) {
		condNode = std::any_cast<ast_node *>(visitExpr(ctx->expr()));
	} else {
		condNode = ast_node::New(digit_int_attr{1, lineNo});
	}

	ast_node * stepNode = createEmptyStmtNode();
	if (ctx->forStep()) {
		auto ae = ctx->forStep()->forAssignOrExpr();
		if (ae->lVal()) {
			auto writable = buildWritableLVal(ae->lVal(), *this);
			auto rhs = std::any_cast<ast_node *>(visitExpr(ae->expr()));
			stepNode = ast_node::New(ast_operator_type::AST_OP_ASSIGN, writable, rhs);
		} else {
			stepNode = std::any_cast<ast_node *>(visitExpr(ae->expr()));
		}
	}

	ast_node * bodyNode = std::any_cast<ast_node *>(visitStatement(ctx->statement()));

	auto forNode = ast_node::New(ast_operator_type::AST_OP_FOR);
	(void) forNode->insert_son_node(initNode);
	(void) forNode->insert_son_node(condNode);
	(void) forNode->insert_son_node(stepNode);
	(void) forNode->insert_son_node(bodyNode);

	return forNode;
}

std::any MiniCCSTVisitor::visitBreakStatement(MiniCParser::BreakStatementContext * ctx)
{
	// 识别的文法产生式：T_BREAK T_SEMICOLON
	return ast_node::create_break_stmt();
}

std::any MiniCCSTVisitor::visitContinueStatement(MiniCParser::ContinueStatementContext * ctx)
{
	// 识别的文法产生式：T_CONTINUE T_SEMICOLON
	return ast_node::create_continue_stmt();
}
