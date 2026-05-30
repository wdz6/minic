///
/// @file Function.cpp
/// @brief 函数实现
/// @author zenglj (zenglj@live.com)
/// @version 1.0
/// @date 2024-11-21
///
/// @copyright Copyright (c) 2024
///
/// @par 修改日志:
/// <table>
/// <tr><th>Date       <th>Version <th>Author  <th>Description
/// <tr><td>2024-11-21 <td>1.0     <td>zenglj  <td>新做
/// </table>
///

#include <cstdlib>
#include <algorithm>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "IRConstant.h"
#include "Function.h"
#include "ArrayType.h"
#include "ConstInt.h"
#include "Instructions/CondGotoInstruction.h"
#include "Instructions/GotoInstruction.h"
#include "Instructions/LabelInstruction.h"

#ifdef USE_GRAPHVIZ
#include <gvc.h>
#endif

/// @brief 指定函数名字、函数类型的构造函数
/// @param _name 函数名称
/// @param _type 函数类型
/// @param _builtin 是否是内置函数
Function::Function(std::string _name, FunctionType * _type, bool _builtin)
	: GlobalValue(_type, _name), builtIn(_builtin)
{
	returnType = _type->getReturnType();

	// 设置对齐大小
	setAlignment(1);
}

///
/// @brief 析构函数
/// @brief 释放函数占用的内存和IR指令代码
/// @brief 注意：IR指令代码并未释放，需要手动释放
Function::~Function()
{
	Delete();
}

/// @brief 获取函数返回类型
/// @return 返回类型
Type * Function::getReturnType()
{
	return returnType;
}

/// @brief 获取函数的形参列表
/// @return 形参列表
std::vector<FormalParam *> & Function::getParams()
{
	return params;
}

/// @brief 获取函数内的IR指令代码
/// @return IR指令代码
InterCode & Function::getInterCode()
{
	return code;
}

/// @brief 判断该函数是否是内置函数
/// @return true: 内置函数，false：用户自定义
bool Function::isBuiltin()
{
	return builtIn;
}

/// @brief 函数指令信息输出
/// @param str 函数指令
void Function::toString(std::string & str)
{
	if (builtIn) {
		// 内置函数则什么都不输出
		return;
	}

	// 输出函数头
	str = "define " + getReturnType()->toString() + " " + getIRName() + "(";

	bool firstParam = false;
	for (auto & param: params) {

		if (!firstParam) {
			firstParam = true;
		} else {
			str += ", ";
		}

		std::string suffix;
		if (param->getType()->isArrayType()) {
			Instanceof(arrType, ArrayType *, param->getType());
			if (arrType) {
				suffix = arrType->getDeclareSuffix();
			}
		}

		std::string param_str = param->getType()->toString() + param->getIRName() + suffix;

		str += param_str;
	}

	str += ")\n";

	str += "{\n";

	// 输出局部变量的名字与IR名字
	for (auto & var: this->varsVector) {

		// 局部变量和临时变量需要输出declare语句
		std::string suffix;
		if (var->getType()->isArrayType()) {
			Instanceof(arrType, ArrayType *, var->getType());
			if (arrType) {
				suffix = arrType->getDeclareSuffix();
			}
		}

		str += "\tdeclare " + var->getType()->toString() + " " + var->getIRName() + suffix;

		std::string extraStr;
		std::string realName = var->getName();
		if (!realName.empty()) {
			str += " ; " + std::to_string(var->getScopeLevel()) + ":" + realName;
		}

		str += "\n";
	}

	// 输出临时变量的declare形式
	// 遍历所有的线性IR指令，文本输出
	for (auto & inst: code.getInsts()) {

		if (inst->hasResultValue()) {

			// 局部变量和临时变量需要输出declare语句
			str += "\tdeclare " + inst->getType()->toString() + " " + inst->getIRName() + "\n";
		}
	}

	// 遍历所有的线性IR指令，文本输出
	for (auto & inst: code.getInsts()) {

		std::string instStr;
		inst->toString(instStr);

		if (!instStr.empty()) {

			// Label指令不加Tab键
			if (inst->getOp() == IRInstOperator::IRINST_OP_LABEL) {
				str += instStr + "\n";
			} else {
				str += "\t" + instStr + "\n";
			}
		}
	}

	// 输出函数尾部
	str += "}\n";
}

/// @brief 设置函数出口指令
/// @param inst 出口Label指令
void Function::setExitLabel(Instruction * inst)
{
	exitLabel = inst;
}

/// @brief 获取函数出口指令
/// @return 出口Label指令
Instruction * Function::getExitLabel()
{
	return exitLabel;
}

/// @brief 设置函数返回值变量
/// @param val 返回值变量，要求必须是局部变量，不能是临时变量
void Function::setReturnValue(LocalVariable * val)
{
	returnValue = val;
}

/// @brief 获取函数返回值变量
/// @return 返回值变量
LocalVariable * Function::getReturnValue()
{
	return returnValue;
}

/// @brief 获取最大栈帧深度
/// @return 栈帧深度
int Function::getMaxDep()
{
	return maxDepth;
}

/// @brief 设置最大栈帧深度
/// @param dep 栈帧深度
void Function::setMaxDep(int dep)
{
	maxDepth = dep;

	// 设置函数栈帧被重定位标记，用于生成不同的栈帧保护代码
	relocated = true;
}

/// @brief 获取本函数需要保护的寄存器
/// @return 要保护的寄存器
std::vector<int32_t> & Function::getProtectedReg()
{
	return protectedRegs;
}

/// @brief 获取本函数需要保护的寄存器字符串
/// @return 要保护的寄存器
std::string & Function::getProtectedRegStr()
{
	return protectedRegStr;
}

/// @brief 获取函数调用参数个数的最大值
/// @return 函数调用参数个数的最大值
int Function::getMaxFuncCallArgCnt()
{
	return maxFuncCallArgCnt;
}

/// @brief 设置函数调用参数个数的最大值
/// @param count 函数调用参数个数的最大值
void Function::setMaxFuncCallArgCnt(int count)
{
	maxFuncCallArgCnt = count;
}

/// @brief 函数内是否存在函数调用
/// @return 是否存在函调用
bool Function::getExistFuncCall()
{
	return funcCallExist;
}

/// @brief 设置函数是否存在函数调用
/// @param exist true: 存在 false: 不存在
void Function::setExistFuncCall(bool exist)
{
	funcCallExist = exist;
}

/// @brief 新建变量型Value。先检查是否存在，不存在则创建，否则失败
/// @param name 变量ID
/// @param type 变量类型
/// @param scope_level 局部变量的作用域层级
LocalVariable * Function::newLocalVarValue(Type * type, std::string name, int32_t scope_level)
{
	// 创建变量并加入符号表
	LocalVariable * varValue = new LocalVariable(type, name, scope_level);

	// varsVector表中可能存在变量重名的信息
	varsVector.push_back(varValue);

	return varValue;
}

/// @brief 新建一个内存型的Value，并加入到符号表，用于后续释放空间
/// \param type 变量类型
/// \return 临时变量Value
MemVariable * Function::newMemVariable(Type * type)
{
	// 肯定唯一存在，直接插入即可
	MemVariable * memValue = new MemVariable(type);

	memVector.push_back(memValue);

	return memValue;
}

/// @brief 清理函数内申请的资源
void Function::Delete()
{
	// 清理IR指令
	code.Delete();

	// 清理Value
	for (auto & var: varsVector) {
		delete var;
	}

	varsVector.clear();
}

///
/// @brief 函数内的Value重命名
///
void Function::renameIR()
{
	// 内置函数忽略
	if (isBuiltin()) {
		return;
	}

	int32_t nameIndex = 0;

	// 形式参数重命名
	for (auto & param: this->params) {
		param->setIRName(IR_TEMP_VARNAME_PREFIX + std::to_string(nameIndex++));
	}

	// 局部变量重命名
	for (auto & var: this->varsVector) {

		var->setIRName(IR_LOCAL_VARNAME_PREFIX + std::to_string(nameIndex++));
	}

	// 遍历所有的指令进行命名
	for (auto inst: this->getInterCode().getInsts()) {
		if (inst->getOp() == IRInstOperator::IRINST_OP_LABEL) {
			inst->setIRName(IR_LABEL_PREFIX + std::to_string(nameIndex++));
		} else if (inst->hasResultValue()) {
			inst->setIRName(IR_TEMP_VARNAME_PREFIX + std::to_string(nameIndex++));
		}
	}
}

///
/// @brief 获取统计的ARG指令的个数
/// @return int32_t 个数
///
int32_t Function::getRealArgcount()
{
	return this->realArgCount;
}

///
/// @brief 用于统计ARG指令个数的自增函数，个数加1
///
void Function::realArgCountInc()
{
	this->realArgCount++;
}

///
/// @brief 用于统计ARG指令个数的清零
///
void Function::realArgCountReset()
{
	this->realArgCount = 0;
}

namespace {

struct CFGBlock {
	size_t id = 0;
	size_t begin = 0;
	size_t end = 0;
	LabelInstruction * label = nullptr;
	std::vector<size_t> preds;
	std::vector<size_t> succs;
};

static bool isTerminator(Instruction * inst)
{
	auto op = inst->getOp();
	return op == IRInstOperator::IRINST_OP_GOTO || op == IRInstOperator::IRINST_OP_COND_GOTO || op == IRInstOperator::IRINST_OP_EXIT;
}

static void clearAndDeleteInst(Instruction * inst)
{
	if (!inst) {
		return;
	}
	inst->clearOperands();
	delete inst;
}

static void buildCFG(
	const std::vector<Instruction *> & insts,
	std::vector<CFGBlock> & blocks,
	std::unordered_map<LabelInstruction *, size_t> & labelToBlock)
{
	blocks.clear();
	labelToBlock.clear();

	if (insts.empty()) {
		return;
	}

	std::unordered_map<const Instruction *, size_t> instIndex;
	instIndex.reserve(insts.size());
	for (size_t i = 0; i < insts.size(); i++) {
		instIndex.emplace(insts[i], i);
	}

	std::unordered_set<size_t> leaders;
	leaders.reserve(insts.size());
	leaders.insert(0);

	for (size_t i = 0; i < insts.size(); i++) {
		Instruction * inst = insts[i];

		if (inst->getOp() == IRInstOperator::IRINST_OP_LABEL) {
			leaders.insert(i);
		}

		if (auto * go = dynamic_cast<GotoInstruction *>(inst)) {
			auto it = instIndex.find(go->getTarget());
			if (it != instIndex.end()) {
				leaders.insert(it->second);
			}
			if (i + 1 < insts.size()) {
				leaders.insert(i + 1);
			}
			continue;
		}

		if (auto * br = dynamic_cast<CondGotoInstruction *>(inst)) {
			auto itT = instIndex.find(br->getTrueTarget());
			if (itT != instIndex.end()) {
				leaders.insert(itT->second);
			}
			auto itF = instIndex.find(br->getFalseTarget());
			if (itF != instIndex.end()) {
				leaders.insert(itF->second);
			}
			if (i + 1 < insts.size()) {
				leaders.insert(i + 1);
			}
			continue;
		}

		if (inst->getOp() == IRInstOperator::IRINST_OP_EXIT) {
			if (i + 1 < insts.size()) {
				leaders.insert(i + 1);
			}
		}
	}

	std::vector<size_t> leaderList;
	leaderList.reserve(leaders.size());
	for (auto idx: leaders) {
		leaderList.push_back(idx);
	}
	std::sort(leaderList.begin(), leaderList.end());

	for (size_t bi = 0; bi < leaderList.size(); bi++) {
		size_t begin = leaderList[bi];
		size_t end = (bi + 1 < leaderList.size()) ? (leaderList[bi + 1] - 1) : (insts.size() - 1);

		CFGBlock b;
		b.id = blocks.size();
		b.begin = begin;
		b.end = end;
		b.label = dynamic_cast<LabelInstruction *>(insts[begin]);
		blocks.push_back(b);
	}

	for (auto & b: blocks) {
		if (b.label) {
			labelToBlock[b.label] = b.id;
		}
	}

	for (size_t i = 0; i < blocks.size(); i++) {
		auto & b = blocks[i];
		Instruction * tail = insts[b.end];

		if (auto * go = dynamic_cast<GotoInstruction *>(tail)) {
			auto it = labelToBlock.find(go->getTarget());
			if (it != labelToBlock.end()) {
				b.succs.push_back(it->second);
				blocks[it->second].preds.push_back(b.id);
			}
			continue;
		}

		if (auto * br = dynamic_cast<CondGotoInstruction *>(tail)) {
			auto itT = labelToBlock.find(br->getTrueTarget());
			if (itT != labelToBlock.end()) {
				b.succs.push_back(itT->second);
				blocks[itT->second].preds.push_back(b.id);
			}
			auto itF = labelToBlock.find(br->getFalseTarget());
			if (itF != labelToBlock.end()) {
				b.succs.push_back(itF->second);
				blocks[itF->second].preds.push_back(b.id);
			}
			continue;
		}

		if (tail->getOp() == IRInstOperator::IRINST_OP_EXIT) {
			continue;
		}

		if (i + 1 < blocks.size()) {
			b.succs.push_back(blocks[i + 1].id);
			blocks[i + 1].preds.push_back(b.id);
		}
	}
}

static std::unordered_map<LabelInstruction *, int> buildLabelRefCounts(const std::vector<Instruction *> & insts)
{
	std::unordered_map<LabelInstruction *, int> ref;
	for (auto * inst: insts) {
		if (auto * go = dynamic_cast<GotoInstruction *>(inst)) {
			ref[go->getTarget()]++;
		} else if (auto * br = dynamic_cast<CondGotoInstruction *>(inst)) {
			ref[br->getTrueTarget()]++;
			ref[br->getFalseTarget()]++;
		}
	}
	return ref;
}

static LabelInstruction * resolveRedirect(
	LabelInstruction * label,
	const std::unordered_map<LabelInstruction *, LabelInstruction *> & redirect)
{
	auto it = redirect.find(label);
	std::unordered_set<LabelInstruction *> seen;
	while (it != redirect.end()) {
		if (!seen.insert(label).second) {
			break;
		}
		label = it->second;
		it = redirect.find(label);
	}
	return label;
}

static bool isUnusedLabel(const LabelInstruction * label, const std::unordered_map<LabelInstruction *, int> & ref)
{
	auto it = ref.find(const_cast<LabelInstruction *>(label));
	return it == ref.end() || it->second == 0;
}

} // namespace

void Function::optimizeCFG()
{
	if (isBuiltin()) {
		return;
	}

	auto & insts = getInterCode().getInsts();

	if (insts.empty()) {
		return;
	}

	for (size_t i = 0; i < insts.size(); i++) {
		auto * br = dynamic_cast<CondGotoInstruction *>(insts[i]);
		if (!br) {
			continue;
		}

		auto * cond = br->getOperand(0);
		auto * constCond = dynamic_cast<ConstInt *>(cond);
		if (!constCond) {
			continue;
		}

		bool isTrue = constCond->getVal() != 0;
		LabelInstruction * target = isTrue ? br->getTrueTarget() : br->getFalseTarget();
		Instruction * newGo = new GotoInstruction(this, target);
		Instruction * old = insts[i];
		insts[i] = newGo;
		clearAndDeleteInst(old);
	}

	{
		std::vector<CFGBlock> blocks;
		std::unordered_map<LabelInstruction *, size_t> labelToBlock;
		buildCFG(insts, blocks, labelToBlock);

		if (!blocks.empty()) {
			std::vector<char> reachable(blocks.size(), 0);
			std::queue<size_t> q;
			reachable[0] = 1;
			q.push(0);

			while (!q.empty()) {
				size_t b = q.front();
				q.pop();
				for (auto s: blocks[b].succs) {
					if (!reachable[s]) {
						reachable[s] = 1;
						q.push(s);
					}
				}
			}

			std::vector<Instruction *> newInsts;
			newInsts.reserve(insts.size());

			for (auto & b: blocks) {
				if (reachable[b.id]) {
					for (size_t i = b.begin; i <= b.end; i++) {
						newInsts.push_back(insts[i]);
					}
				} else {
					for (size_t i = b.begin; i <= b.end; i++) {
						clearAndDeleteInst(insts[i]);
					}
				}
			}

			insts.swap(newInsts);
		}
	}

	{
		std::vector<CFGBlock> blocks;
		std::unordered_map<LabelInstruction *, size_t> labelToBlock;
		buildCFG(insts, blocks, labelToBlock);

		std::unordered_map<LabelInstruction *, LabelInstruction *> redirect;
		for (auto & b: blocks) {
			if (b.begin + 1 != b.end) {
				continue;
			}
			auto * label = dynamic_cast<LabelInstruction *>(insts[b.begin]);
			auto * go = dynamic_cast<GotoInstruction *>(insts[b.begin + 1]);
			if (!label || !go) {
				continue;
			}
			redirect[label] = go->getTarget();
		}

		if (!redirect.empty()) {
			for (auto * inst: insts) {
				if (auto * go = dynamic_cast<GotoInstruction *>(inst)) {
					auto * tgt = go->getTarget();
					auto * newT = resolveRedirect(tgt, redirect);
					if (newT != tgt) {
						go->setTarget(newT);
					}
				} else if (auto * br = dynamic_cast<CondGotoInstruction *>(inst)) {
					auto * t = br->getTrueTarget();
					auto * f = br->getFalseTarget();
					auto * newT = resolveRedirect(t, redirect);
					auto * newF = resolveRedirect(f, redirect);
					if (newT != t) {
						br->setTrueTarget(newT);
					}
					if (newF != f) {
						br->setFalseTarget(newF);
					}
				}
			}

			std::vector<Instruction *> newInsts;
			newInsts.reserve(insts.size());
			for (size_t i = 0; i < insts.size(); i++) {
				auto * label = dynamic_cast<LabelInstruction *>(insts[i]);
				if (label && (i + 1 < insts.size())) {
					auto it = redirect.find(label);
					if (it != redirect.end()) {
						auto * go = dynamic_cast<GotoInstruction *>(insts[i + 1]);
						if (go) {
							clearAndDeleteInst(insts[i]);
							clearAndDeleteInst(insts[i + 1]);
							i++;
							continue;
						}
					}
				}
				newInsts.push_back(insts[i]);
			}
			insts.swap(newInsts);
		}
	}

	for (int iter = 0; iter < 3; iter++) {
		auto ref = buildLabelRefCounts(insts);

		{
			std::vector<CFGBlock> blocks;
			std::unordered_map<LabelInstruction *, size_t> labelToBlock;
			buildCFG(insts, blocks, labelToBlock);

			std::unordered_set<LabelInstruction *> removeLabels;
			for (auto & b: blocks) {
				if (b.end == b.begin) {
					auto * label = dynamic_cast<LabelInstruction *>(insts[b.begin]);
					if (label && isUnusedLabel(label, ref)) {
						removeLabels.insert(label);
					}
				}
			}

			if (!removeLabels.empty()) {
				std::vector<Instruction *> newInsts;
				newInsts.reserve(insts.size());
				for (auto * inst: insts) {
					auto * label = dynamic_cast<LabelInstruction *>(inst);
					if (label && removeLabels.count(label)) {
						clearAndDeleteInst(inst);
						continue;
					}
					newInsts.push_back(inst);
				}
				insts.swap(newInsts);
			}
		}

		ref = buildLabelRefCounts(insts);
		{
			std::vector<Instruction *> newInsts;
			newInsts.reserve(insts.size());

			for (size_t i = 0; i < insts.size(); i++) {
				auto * go = dynamic_cast<GotoInstruction *>(insts[i]);
				if (!go) {
					newInsts.push_back(insts[i]);
					continue;
				}

				if (i + 1 >= insts.size()) {
					newInsts.push_back(insts[i]);
					continue;
				}

				auto * nextLabel = dynamic_cast<LabelInstruction *>(insts[i + 1]);
				if (!nextLabel) {
					newInsts.push_back(insts[i]);
					continue;
				}

				if (go->getTarget() != nextLabel) {
					newInsts.push_back(insts[i]);
					continue;
				}

				auto it = ref.find(nextLabel);
				if (it != ref.end() && it->second == 1) {
					clearAndDeleteInst(insts[i]);
					continue;
				}

				newInsts.push_back(insts[i]);
			}

			insts.swap(newInsts);
		}

		ref = buildLabelRefCounts(insts);
		{
			std::vector<Instruction *> newInsts;
			newInsts.reserve(insts.size());
			for (auto * inst: insts) {
				auto * label = dynamic_cast<LabelInstruction *>(inst);
				if (label && isUnusedLabel(label, ref)) {
					clearAndDeleteInst(inst);
					continue;
				}
				newInsts.push_back(inst);
			}
			insts.swap(newInsts);
		}
	}
}

void Function::outputCFG(const std::string & filePath)
{
#ifdef USE_GRAPHVIZ
	if (isBuiltin()) {
		return;
	}

	auto & insts = getInterCode().getInsts();
	std::vector<CFGBlock> blocks;
	std::unordered_map<LabelInstruction *, size_t> labelToBlock;
	buildCFG(insts, blocks, labelToBlock);

	GVC_t * gv = gvContext();
	Agraph_t * g = agopen((char *) "cfg", Agdirected, nullptr);
	agsafeset(g, (char *) "dpi", (char *) "600", (char *) "");
	agsafeset(g, (char *) "rankdir", (char *) "TB", (char *) "");

	std::vector<Agnode_t *> nodes;
	nodes.resize(blocks.size(), nullptr);

	for (auto & b: blocks) {
		std::string nodeName = "BB" + std::to_string(b.id);
		Agnode_t * n = agnode(g, (char *) nodeName.c_str(), 1);
		nodes[b.id] = n;
		agsafeset(n, (char *) "shape", (char *) "record", (char *) "");
		agsafeset(n, (char *) "fontname", (char *) "SimSun", (char *) "");

		std::ostringstream oss;
		oss << "{BB" << b.id;
		if (b.label && !b.label->getIRName().empty()) {
			oss << " (" << b.label->getIRName() << ")";
		}
		oss << "|";

		for (size_t i = b.begin; i <= b.end; i++) {
			std::string s;
			insts[i]->toString(s);
			if (!s.empty()) {
				for (char & ch: s) {
					if (ch == '{' || ch == '}' || ch == '|' || ch == '<' || ch == '>') {
						ch = '_';
					}
				}
				oss << s << "\\l";
			}
		}
		oss << "}";

		std::string label = oss.str();
		agsafeset(n, (char *) "label", (char *) label.c_str(), (char *) "");
	}

	for (auto & b: blocks) {
		Instruction * tail = insts[b.end];
		size_t trueSucc = (size_t) -1;
		size_t falseSucc = (size_t) -1;

		if (auto * br = dynamic_cast<CondGotoInstruction *>(tail)) {
			auto itT = labelToBlock.find(br->getTrueTarget());
			if (itT != labelToBlock.end()) {
				trueSucc = itT->second;
			}
			auto itF = labelToBlock.find(br->getFalseTarget());
			if (itF != labelToBlock.end()) {
				falseSucc = itF->second;
			}
		}

		for (auto s: b.succs) {
			if (b.id < nodes.size() && s < nodes.size() && nodes[b.id] && nodes[s]) {
				Agedge_t * e = agedge(g, nodes[b.id], nodes[s], (char *) nullptr, 1);
				if (e) {
					if (dynamic_cast<GotoInstruction *>(tail)) {
						agsafeset(e, (char *) "label", (char *) "jmp", (char *) "");
					} else if (dynamic_cast<CondGotoInstruction *>(tail)) {
						if (s == trueSucc) {
							agsafeset(e, (char *) "label", (char *) "T", (char *) "");
						} else if (s == falseSucc) {
							agsafeset(e, (char *) "label", (char *) "F", (char *) "");
						}
					}
				}
			}
		}
	}

	gvLayout(gv, g, "dot");

	std::string fileExtName;
	std::string::size_type pos = filePath.find_last_of('.');
	if (pos == std::string::npos) {
		fileExtName = "png";
	} else {
		fileExtName = filePath.substr(pos + 1);
	}

	gvRenderFilename(gv, g, fileExtName.c_str(), filePath.c_str());
	gvFreeLayout(gv, g);
	agclose(g);
	gvFreeContext(gv);
#else
	(void) filePath;
#endif
}
