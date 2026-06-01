
// Generated from MiniC.g4 by ANTLR 4.12.0

#pragma once


#include "antlr4-runtime.h"
#include "MiniCParser.h"



/**
 * This class defines an abstract visitor for a parse tree
 * produced by MiniCParser.
 */
class  MiniCVisitor : public antlr4::tree::AbstractParseTreeVisitor {
public:

  /**
   * Visit parse trees produced by MiniCParser.
   */
    virtual std::any visitCompileUnit(MiniCParser::CompileUnitContext *context) = 0;

    virtual std::any visitFuncDef(MiniCParser::FuncDefContext *context) = 0;

    virtual std::any visitFuncType(MiniCParser::FuncTypeContext *context) = 0;

    virtual std::any visitFormalParamList(MiniCParser::FormalParamListContext *context) = 0;

    virtual std::any visitFormalParam(MiniCParser::FormalParamContext *context) = 0;

    virtual std::any visitBlock(MiniCParser::BlockContext *context) = 0;

    virtual std::any visitBlockItemList(MiniCParser::BlockItemListContext *context) = 0;

    virtual std::any visitBlockItem(MiniCParser::BlockItemContext *context) = 0;

    virtual std::any visitVarDecl(MiniCParser::VarDeclContext *context) = 0;

    virtual std::any visitBasicType(MiniCParser::BasicTypeContext *context) = 0;

    virtual std::any visitVarDef(MiniCParser::VarDefContext *context) = 0;

    virtual std::any visitReturnStatement(MiniCParser::ReturnStatementContext *context) = 0;

    virtual std::any visitAssignStatement(MiniCParser::AssignStatementContext *context) = 0;

    virtual std::any visitIfStatement(MiniCParser::IfStatementContext *context) = 0;

    virtual std::any visitWhileStatement(MiniCParser::WhileStatementContext *context) = 0;

    virtual std::any visitForStatement(MiniCParser::ForStatementContext *context) = 0;

    virtual std::any visitBreakStatement(MiniCParser::BreakStatementContext *context) = 0;

    virtual std::any visitContinueStatement(MiniCParser::ContinueStatementContext *context) = 0;

    virtual std::any visitBlockStatement(MiniCParser::BlockStatementContext *context) = 0;

    virtual std::any visitExpressionStatement(MiniCParser::ExpressionStatementContext *context) = 0;

    virtual std::any visitForInit(MiniCParser::ForInitContext *context) = 0;

    virtual std::any visitForStep(MiniCParser::ForStepContext *context) = 0;

    virtual std::any visitForInitDecl(MiniCParser::ForInitDeclContext *context) = 0;

    virtual std::any visitForVarDef(MiniCParser::ForVarDefContext *context) = 0;

    virtual std::any visitForAssignOrExpr(MiniCParser::ForAssignOrExprContext *context) = 0;

    virtual std::any visitExpr(MiniCParser::ExprContext *context) = 0;

    virtual std::any visitLogicalOrExp(MiniCParser::LogicalOrExpContext *context) = 0;

    virtual std::any visitLogicalAndExp(MiniCParser::LogicalAndExpContext *context) = 0;

    virtual std::any visitRelationalExp(MiniCParser::RelationalExpContext *context) = 0;

    virtual std::any visitRelOp(MiniCParser::RelOpContext *context) = 0;

    virtual std::any visitAddExp(MiniCParser::AddExpContext *context) = 0;

    virtual std::any visitMulExp(MiniCParser::MulExpContext *context) = 0;

    virtual std::any visitMulOp(MiniCParser::MulOpContext *context) = 0;

    virtual std::any visitAddOp(MiniCParser::AddOpContext *context) = 0;

    virtual std::any visitUnaryNegation(MiniCParser::UnaryNegationContext *context) = 0;

    virtual std::any visitUnaryNot(MiniCParser::UnaryNotContext *context) = 0;

    virtual std::any visitUnaryPreInc(MiniCParser::UnaryPreIncContext *context) = 0;

    virtual std::any visitUnaryPreDec(MiniCParser::UnaryPreDecContext *context) = 0;

    virtual std::any visitPrimaryExpression(MiniCParser::PrimaryExpressionContext *context) = 0;

    virtual std::any visitFunctionCallExpression(MiniCParser::FunctionCallExpressionContext *context) = 0;

    virtual std::any visitPrimaryExp(MiniCParser::PrimaryExpContext *context) = 0;

    virtual std::any visitRealParamList(MiniCParser::RealParamListContext *context) = 0;

    virtual std::any visitLVal(MiniCParser::LValContext *context) = 0;


};

