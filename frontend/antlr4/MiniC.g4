grammar MiniC;

// 词法规则名总是以大写字母开头

// 语法规则名总是以小写字母开头

// 每个非终结符尽量多包含闭包、正闭包或可选符等的EBNF范式描述

// 若非终结符由多个产生式组成，则建议在每个产生式的尾部追加# 名称来区分，详细可查看非终结符statement的描述

// 语法规则描述：EBNF范式

// 源文件编译单元定义
compileUnit: (funcDef | varDecl)* EOF;

funcDef: funcType T_ID T_L_PAREN formalParamList? T_R_PAREN block;

funcType: T_INT | T_VOID;

formalParamList: formalParam (T_COMMA formalParam)*;

formalParam: basicType T_ID ('[' T_DIGIT? ']')*;

// 语句块看用作函数体，这里允许多个语句，并且不含任何语句
block: T_L_BRACE blockItemList? T_R_BRACE;

// 每个ItemList可包含至少一个Item
blockItemList: blockItem+;

// 每个Item可以是一个语句，或者变量声明语句
blockItem: statement | varDecl;

// 变量声明，支持static与基本初始化（如 static int x = 10;）
varDecl: T_STATIC? basicType varDef (T_COMMA varDef)* T_SEMICOLON;

// 基本类型
basicType: T_INT;

// 变量定义
varDef: T_ID ('[' T_DIGIT ']')* (T_ASSIGN expr)?;

// 语句支持return、赋值、if-else、while、break、continue
statement:
	T_RETURN expr? T_SEMICOLON			# returnStatement
	| lVal T_ASSIGN expr T_SEMICOLON	# assignStatement
	| T_IF T_L_PAREN expr T_R_PAREN statement (T_ELSE statement)?	# ifStatement
	| T_WHILE T_L_PAREN expr T_R_PAREN statement	# whileStatement
	| T_FOR T_L_PAREN forInit? T_SEMICOLON expr? T_SEMICOLON forStep? T_R_PAREN statement	# forStatement
	| T_BREAK T_SEMICOLON				# breakStatement
	| T_CONTINUE T_SEMICOLON			# continueStatement
	| block								# blockStatement
	| expr? T_SEMICOLON					# expressionStatement;

forInit: forInitDecl | forAssignOrExpr;
forStep: forAssignOrExpr;

forInitDecl: basicType forVarDef (T_COMMA forVarDef)*;
forVarDef: T_ID ('[' T_DIGIT ']')* (T_ASSIGN expr)?;
forAssignOrExpr: lVal T_ASSIGN expr | expr;

// 表达式文法：支持逻辑、关系、算术运算
expr: logicalOrExp;

// 逻辑或表达式（最低优先级）
logicalOrExp: logicalAndExp (T_OR logicalAndExp)*;

// 逻辑与表达式
logicalAndExp: relationalExp (T_AND relationalExp)*;

// 关系表达式
relationalExp: addExp (relOp addExp)*;

// 关系运算符
relOp: T_LT | T_GT | T_LE | T_GE | T_EQ | T_NE;

// 加减表达式
addExp: mulExp (addOp mulExp)*;

// 乘除余表达式
mulExp: unaryExp (mulOp unaryExp)*;

// 乘除余运算符
mulOp: T_MUL | T_DIV | T_MOD;

// 加减运算符
addOp: T_ADD | T_SUB;

// 一元表达式
unaryExp: T_SUB unaryExp # unaryNegation
          | T_NOT unaryExp # unaryNot
          | T_INC lVal # unaryPreInc
          | T_DEC lVal # unaryPreDec
          | primaryExp # primaryExpression
          | T_ID T_L_PAREN realParamList? T_R_PAREN # functionCallExpression;

// 基本表达式：括号表达式、整数、左值表达式
primaryExp: T_L_PAREN expr T_R_PAREN | T_DIGIT | lVal (T_INC | T_DEC)?;

// 实参列表
realParamList: expr (T_COMMA expr)*;

// 左值表达式
lVal: T_ID ('[' expr ']')*;

// 用正规式来进行词法规则的描述

T_L_PAREN: '(';
T_R_PAREN: ')';
T_SEMICOLON: ';';
T_L_BRACE: '{';
T_R_BRACE: '}';

T_ASSIGN: '=';
T_COMMA: ',';

T_INC: '++';
T_DEC: '--';
T_ADD: '+';
T_SUB: '-';
T_MUL: '*';
T_DIV: '/';
T_MOD: '%';

// 关系运算符 - 多字符的token必须在单字符之前定义
T_LE: '<=';
T_GE: '>=';
T_EQ: '==';
T_NE: '!=';
T_LT: '<';
T_GT: '>';

// 逻辑运算符 - 多字符的token必须在单字符之前定义
T_AND: '&&';
T_OR: '||';
T_NOT: '!';

// 要注意关键字同样也属于T_ID，因此必须放在T_ID的前面，否则会识别成T_ID
T_RETURN: 'return';
T_IF: 'if';
T_ELSE: 'else';
T_WHILE: 'while';
T_STATIC: 'static';
T_FOR: 'for';
T_BREAK: 'break';
T_CONTINUE: 'continue';
T_INT: 'int';
T_VOID: 'void';

T_ID: [a-zA-Z_][a-zA-Z0-9_]*;

// 修改 T_DIGIT 规则以支持十进制、八进制和十六进制
T_DIGIT: '0' [0-7]+ // 八进制
         | '0' [xX] [0-9a-fA-F]+ // 十六进制
         | [1-9][0-9]* // 十进制
         | '0'; // 单独的 '0'

/* 空白符丢弃 */
WS: [ \r\n\t]+ -> skip;

LINE_COMMENT: '//' ~[\r\n]* -> skip;
BLOCK_COMMENT: '/*' .*? '*/' -> skip;
