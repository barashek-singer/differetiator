#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <assert.h>
#include <math.h>

#define _NUM(a) NewNumber(a)

#define _ADD(a, b) NewOperator('+', (a), (b))
#define _SUB(a, b) NewOperator('-', (a), (b))
#define _MUL(a, b) NewOperator('*', (a), (b)) 
#define _DIV(a, b) NewOperator('/', (a), (b))
#define _POW(a, b) NewOperator('^', (a), (b))

#define _DL TreeDiv(node->left, var)
#define _DR TreeDiv(node->right, var)
#define _CL TreeCopy(node->left)
#define _CR TreeCopy(node->right)

#define _SIN(u)     NewFunction(FUNC_SIN, (u), NULL)
#define _COS(u)     NewFunction(FUNC_COS, (u), NULL)
#define _TG(u)      NewFunction(FUNC_TG, (u), NULL)
#define _CTG(u)     NewFunction(FUNC_CTG, (u), NULL)
#define _ARCSIN(u)  NewFunction(FUNC_ARCSIN, (u), NULL)
#define _ARCCOS(u)  NewFunction(FUNC_ARCCOS, (u), NULL)
#define _ARCTG(u)   NewFunction(FUNC_ARCTG, (u), NULL)
#define _ARCCTG(u)  NewFunction(FUNC_ARCCTG, (u), NULL)
#define _SH(u)      NewFunction(FUNC_SH, (u), NULL)
#define _CH(u)      NewFunction(FUNC_CH, (u), NULL)
#define _TH(u)      NewFunction(FUNC_TH, (u), NULL)
#define _CTH(u)     NewFunction(FUNC_CTH, (u), NULL)
#define _LN(u)      NewFunction(FUNC_LN, (u), NULL)
#define _EXP(u)     NewFunction(FUNC_EXP, (u), NULL)
#define _LOG(a, u)  NewFunction(FUNC_LOG, (a), (u))

#define IS_NUMBER(node)   ((node) != NULL && (node)->type == NODE_NUMBER)
#define IS_VARIABLE(node) ((node) != NULL && (node)->type == NODE_VARIABLE)
#define IS_OPERATOR(node) ((node) != NULL && (node)->type == NODE_OPERATOR)
#define IS_FUNCTION(node) ((node) != NULL && (node)->type == NODE_FUNCTION)

#define EPS 1e-9

typedef enum {
    BINTREE_OK,
    BINTREE_OOM,
    BINTREE_SYNTAX,
    BINTREE_UNEXPECTED_EOF,
    BINTREE_INVALID_CHAR,
    BINTREE_EMPTY,
    BINTREE_NULL_ARG,
    BINTREE_FOPEN,
    BINTREE_UNKNOWN_FUNC
} bintree_err_t;

typedef enum {
    NODE_NUMBER,
    NODE_VARIABLE,
    NODE_OPERATOR,
    NODE_FUNCTION
} node_type_t;

typedef enum {
    FUNC_SIN,
    FUNC_COS,
    FUNC_TG,
    FUNC_CTG,
    FUNC_ARCSIN,
    FUNC_ARCCOS,
    FUNC_ARCTG,
    FUNC_ARCCTG,
    FUNC_SH,
    FUNC_CH,
    FUNC_TH,
    FUNC_CTH,
    FUNC_LN,
    FUNC_EXP,
    FUNC_LOG,
    FUNC_COUNT,
    UNKNOWN_FUNC = -1
} func_t;

const char* const FUNC_NAMES[FUNC_COUNT] = {
    [FUNC_SIN]     = "sin",
    [FUNC_COS]     = "cos",
    [FUNC_TG]      = "tg",
    [FUNC_CTG]     = "ctg",
    [FUNC_ARCSIN]  = "arcsin",
    [FUNC_ARCCOS]  = "arccos",
    [FUNC_ARCTG]   = "arctg",
    [FUNC_ARCCTG]  = "arcctg",
    [FUNC_SH]      = "sh",
    [FUNC_CH]      = "ch",
    [FUNC_TH]      = "th",
    [FUNC_CTH]     = "cth",
    [FUNC_LN]      = "ln",
    [FUNC_EXP]     = "exp",
    [FUNC_LOG]     = "log"
};

typedef struct node_t {
    node_type_t type;

    union {
        double number;
        char variable;
        char op;
        func_t func_code;
    } data;

    struct node_t *left;
    struct node_t *right;

    size_t index;

} node_t;

const char* s = NULL;
size_t p = 0;

node_t* TreeCopy(const node_t* src);

node_t* CreateNode(node_type_t type);
node_t* NewNumber(double value);
node_t* NewVariable(char name);
node_t* NewOperator(char op, node_t* left, node_t* right);
node_t* NewFunction(func_t code, node_t* arg1, node_t* arg2);

node_t* GetGrammar(const char* str);
node_t* GetSum();
node_t* GetMult();
node_t* GetPow();
node_t* GetPrimaryExpression();
node_t* GetFunc();
node_t* GetNumber();
node_t* GetVar();

int IsZero(double x);
int IsOne(double x);
static node_t* ReplaceAndKill(node_t* old, node_t* new_child, node_t* kill);
static node_t* ReplaceWithNumber(node_t* old, double value);
node_t* TreeOptimization(node_t* node);
node_t* TreeDiv(const node_t* node, char var);
func_t FindFunc(const char* name);
void TreeFree(node_t* node);
void PrintTree(const node_t* node);
node_t* Error(bintree_err_t err);
void BinTreeShowError(bintree_err_t err);

const char* DOT_FILE = "temp.dot";

void TreeNodeLabel(const node_t* node, char* buf, size_t buf_size);
void TreeDotDumpInitNodes(const node_t* node, FILE* fp);
void TreeDotDumpMakeEdges(const node_t* node, FILE* fp);
void TreeDotDump(const node_t* tree);

const char* LATEX_FILE = "temp.tex";
FILE* latex_fp = NULL;

void OpenLatex();
void CloseLatex();
void PrintTreeLatex(const node_t* node);
void PrintExpressionToLatex(const node_t* node, const char* comment);

int main() {
    const char* str = "tg(x^10)*log(5.2,sin(x))-x^(x)";

    node_t* root_node = NULL;
    OpenLatex();

    root_node = GetGrammar(str);
    if (root_node == NULL) {
        CloseLatex();
        return 1;
    }

    PrintTree(root_node);
    putchar('\n');

    TreeDotDump(root_node);

    PrintExpressionToLatex(root_node, "Первоначальное выражение, от которого планируем взять производную");

    node_t* div_node = TreeDiv(root_node, 'x');
    if (div_node == NULL) {
        TreeFree(root_node);
        CloseLatex();
        return 1;
    }

    PrintExpressionToLatex(div_node, "Производная от него");

    div_node = TreeOptimization(div_node);

    PrintExpressionToLatex(div_node, "Оптимизируем полученное выражение");

    TreeDotDump(div_node);

    TreeFree(div_node);
    TreeFree(root_node);
    CloseLatex();

    return 0;
}

int IsZero(double x) { 
    return fabs(x) < EPS; 
}

int IsOne(double x)  { 
    return fabs(x - 1.0) < EPS; 
}

node_t* ReplaceAndKill(node_t* old, node_t* new_child, node_t* kill) {
    TreeFree(kill);
    free(old);
    return new_child;
}

node_t* ReplaceWithNumber(node_t* old, double value) {
    TreeFree(old->left);
    TreeFree(old->right);
    free(old);
    return NewNumber(value);
}

node_t* TreeOptimization(node_t* node) {
    if (node == NULL)
        return NULL;

    node->left  = TreeOptimization(node->left);
    node->right = TreeOptimization(node->right);

    if (IS_OPERATOR(node)) {
        switch (node->data.op) {
            case '+':
                if (IS_NUMBER(node->left) && IsZero(node->left->data.number))
                    return ReplaceAndKill(node, node->right, node->left);
                if (IS_NUMBER(node->right) && IsZero(node->right->data.number))
                    return ReplaceAndKill(node, node->left, node->right);
                break;

            case '-':
                if (IS_NUMBER(node->right) && IsZero(node->right->data.number))
                    return ReplaceAndKill(node, node->left, node->right);
                break;

            case '*':
                if ((IS_NUMBER(node->left)  && IsZero(node->left->data.number)) ||
                    (IS_NUMBER(node->right) && IsZero(node->right->data.number)))
                    return ReplaceWithNumber(node, 0.0);
                if (IS_NUMBER(node->left) && IsOne(node->left->data.number))
                    return ReplaceAndKill(node, node->right, node->left);
                if (IS_NUMBER(node->right) && IsOne(node->right->data.number))
                    return ReplaceAndKill(node, node->left, node->right);
                break;

            case '/':
                if (IS_NUMBER(node->right) && IsOne(node->right->data.number))
                    return ReplaceAndKill(node, node->left, node->right);
                if (IS_NUMBER(node->left)  && IsZero(node->left->data.number) &&
                    IS_NUMBER(node->right) && !IsZero(node->right->data.number))
                    return ReplaceWithNumber(node, 0.0);
                break;

            case '^':
                if (IS_NUMBER(node->right) && IsOne(node->right->data.number))
                    return ReplaceAndKill(node, node->left, node->right);
                if (IS_NUMBER(node->right) && IsZero(node->right->data.number))
                    return ReplaceWithNumber(node, 1.0);
                if (IS_NUMBER(node->left) && IsOne(node->left->data.number))
                    return ReplaceWithNumber(node, 1.0);
                if (IS_NUMBER(node->left)  && IsZero(node->left->data.number) &&
                    IS_NUMBER(node->right) && node->right->data.number > EPS)
                    return ReplaceWithNumber(node, 0.0);
                break;

            default:
                break;
        }
    }

    return node;
}

void OpenLatex() {
    latex_fp = fopen(LATEX_FILE, "w");

    if (latex_fp == NULL)
        return;

    fprintf(latex_fp, "\\documentclass[a4paper, 12pt]{article}\n");

    fprintf(latex_fp, "\\usepackage[T2A]{fontenc}\n");
    fprintf(latex_fp, "\\usepackage[cp1251]{inputenc}\n");
    fprintf(latex_fp, "\\usepackage[english, russian]{babel}\n");

    fprintf(latex_fp, "\\usepackage{amsmath}\n");

    fprintf(latex_fp, "\\begin{document}\n");
}

void CloseLatex() {
    if (latex_fp == NULL)
        return;

    fprintf(latex_fp, "\\end{document}\n");

    fclose(latex_fp);
    
    static size_t cnt_pdf = 0;
    ++cnt_pdf;
    char cmd[121] = "";
    snprintf(cmd, 120, "pdflatex -jobname=\"%zu\" %s ", cnt_pdf, LATEX_FILE);

    int rc = system(cmd);
    if (rc != 0)
        puts("LATEX_CMD_ERROR");

    latex_fp = NULL;
}

void PrintExpressionToLatex(const node_t* node, const char* comment) {
    if (latex_fp == NULL || node == NULL)
        return;

    fprintf(latex_fp, "%s\n", comment);

    fprintf(latex_fp, "\\[\n");
    PrintTreeLatex(node);
    fprintf(latex_fp, "\n\\]\n");
}

size_t OpPriority(char op) {
    switch (op) {
        case '+': case '-': return 1;
        case '*': case '/': return 2;
        case '^':           return 3;
        default:            return 0;
    }
}

void PrintChildLatex(const node_t* child, char parent_op, int is_right) {
    if (child == NULL)
        return;

    int need_brackets = 0;

    if (child->type == NODE_OPERATOR) {
        size_t cp = OpPriority(child->data.op);
        size_t pp = OpPriority(parent_op);

        if (cp < pp) {
            need_brackets = 1;
        } else if (cp == pp) {
            if (parent_op == '-' && is_right)
                need_brackets = 1;
            else if (parent_op == '/' && is_right)
                need_brackets = 1;
            else if (parent_op == '^')
                need_brackets = 1;
        }
    }
    else if (child->type == NODE_FUNCTION && parent_op == '^') {
        /* sin(x)^2 в LaTeX читается как sin(x^2), поэтому
         * оборачиваем функцию в скобки: (\sin(x))^2 */
        need_brackets = 1;
    }

    if (need_brackets)
        fprintf(latex_fp, "\\left(");

    PrintTreeLatex(child);

    if (need_brackets)
        fprintf(latex_fp, "\\right)");
}

void PrintTreeLatex(const node_t* node) {
    if (latex_fp == NULL || node == NULL)
        return;

    switch (node->type) {
        case NODE_NUMBER:
            fprintf(latex_fp, "%lg", node->data.number);
            break;

        case NODE_VARIABLE:
            fprintf(latex_fp, "%c", node->data.variable);
            break;

        case NODE_OPERATOR: {
            switch (node->data.op) {
                case '+':
                    PrintChildLatex(node->left,  '+', 0);
                    fprintf(latex_fp, " + ");
                    PrintChildLatex(node->right, '+', 1);
                    break;
                case '-':
                    PrintChildLatex(node->left,  '-', 0);
                    fprintf(latex_fp, " - ");
                    PrintChildLatex(node->right, '-', 1);
                    break;
                case '*':
                    PrintChildLatex(node->left,  '*', 0);
                    fprintf(latex_fp, " \\cdot ");
                    PrintChildLatex(node->right, '*', 1);
                    break;
                case '/':
                    fprintf(latex_fp, "\\frac{");
                    PrintTreeLatex(node->left);
                    fprintf(latex_fp, "}{");
                    PrintTreeLatex(node->right);
                    fprintf(latex_fp, "}");
                    break;
                case '^':
                    PrintChildLatex(node->left,  '^', 0);
                    fprintf(latex_fp, "^{");
                    PrintChildLatex(node->right, '^', 1);
                    fprintf(latex_fp, "}");
                    break;
                default:
                    break;
            }
            break;
        }

        case NODE_FUNCTION: {
            switch (node->data.func_code) {
                case FUNC_SIN:    fprintf(latex_fp, "\\sin");    break;
                case FUNC_COS:    fprintf(latex_fp, "\\cos");    break;
                case FUNC_TG:     fprintf(latex_fp, "\\tan");    break;
                case FUNC_CTG:    fprintf(latex_fp, "\\cot");    break;
                case FUNC_ARCSIN: fprintf(latex_fp, "\\arcsin"); break;
                case FUNC_ARCCOS: fprintf(latex_fp, "\\arccos"); break;
                case FUNC_ARCTG:  fprintf(latex_fp, "\\arctan"); break;
                case FUNC_ARCCTG: fprintf(latex_fp, "\\operatorname{arccot}"); break;
                case FUNC_SH:     fprintf(latex_fp, "\\sinh");   break;
                case FUNC_CH:     fprintf(latex_fp, "\\cosh");   break;
                case FUNC_TH:     fprintf(latex_fp, "\\tanh");   break;
                case FUNC_CTH:    fprintf(latex_fp, "\\coth");   break;
                case FUNC_LN:     fprintf(latex_fp, "\\ln");     break;
                case FUNC_EXP:    fprintf(latex_fp, "\\exp");    break;
                case FUNC_LOG:
                    fprintf(latex_fp, "\\frac{\\ln\\left(");
                    PrintTreeLatex(node->right);
                    fprintf(latex_fp, "\\right)}{\\ln\\left(");
                    PrintTreeLatex(node->left);
                    fprintf(latex_fp, "\\right)}");
                    return;
                default:
                    break;
            }
            fprintf(latex_fp, "\\left(");
            PrintTreeLatex(node->left);
            fprintf(latex_fp, "\\right)");
            break;
        }
    }
}

node_t* TreeDiv(const node_t* node, char var) {
    if (node == NULL)
        return NULL;

    switch (node->type) {
        case NODE_NUMBER: return _NUM(0);
        case NODE_VARIABLE: return (node->data.variable == var ? _NUM(1) : _NUM(0));
        case NODE_OPERATOR: {
            switch (node->data.op) {
                case '+': return _ADD(_DL, _DR);
                case '-': return _SUB(_DL, _DR);
                case '*': return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));
                case '/': return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_CL, _DR)), _POW(_CR, _NUM(2)));
                case '^': {
                    if (node->right->type == NODE_NUMBER) {
                        double c = node->right->data.number;
                        return _MUL(_MUL(_NUM(c), _POW(_CL, _NUM(c - 1.0))), _DL);
                    }

                    node_t* term1 = _MUL(_MUL(_CR, _POW(_CL, _SUB(_CR, _NUM(1.0)))), _DL);
                    node_t* term2 = _MUL(_MUL(_POW(_CL, _CR), _LN(_CL)), _DR);

                    return _ADD(term1, term2);
                }
                default: return NULL;
            }
        }

        case NODE_FUNCTION: {
            switch (node->data.func_code) {
                case FUNC_SIN: return _MUL(_COS(_CL), _DL);
                case FUNC_COS: return _SUB(_NUM(0), _MUL(_SIN(_CL), _DL));
                case FUNC_TG:  return _DIV(_DL, _POW(_COS(_CL), _NUM(2)));
                case FUNC_CTG:  return _SUB(_NUM(0), _DIV(_DL, _POW(_SIN(_CL), _NUM(2))));
                case FUNC_ARCSIN: return _DIV(_DL, _POW(_SUB(_NUM(1), _POW(_CL, _NUM(2))), _NUM(0.5)));
                case FUNC_ARCCOS: return _SUB(_NUM(0), _DIV(_DL, _POW(_SUB(_NUM(1), _POW(_CL, _NUM(2))), _NUM(0.5))));
                case FUNC_ARCTG: return _DIV(_DL, _ADD(_NUM(1), _POW(_CL, _NUM(2))));
                case FUNC_ARCCTG: return _SUB(_NUM(0), _DIV(_DL, _ADD(_NUM(1), _POW(_CL, _NUM(2)))));
                case FUNC_SH: return _MUL(_CH(_CL), _DL);
                case FUNC_CH: return _MUL(_SH(_CL), _DL);
                case FUNC_TH: return _DIV(_DL, _POW(_CH(_CL), _NUM(2)));
                case FUNC_CTH: return _SUB(_NUM(0), _DIV(_DL, _POW(_SH(_CL), _NUM(2))));
                case FUNC_LN: return _DIV(_DL, _CL);
                case FUNC_EXP: return _MUL(_EXP(_CL), _DL);
                case FUNC_LOG: return _DIV(_DR, _MUL(_CR, _LN(_CL)));
                default: return NULL;
            }
        }
    }

    return NULL;
}

node_t* CreateNode(node_type_t type) {
    node_t* node = (node_t*)calloc(1, sizeof(node_t));
    if (!node)
        return Error(BINTREE_OOM);

    static size_t cnt_node = 0;

    node->type = type;
    node->left = NULL;
    node->right = NULL;
    node->index = cnt_node++;

    return node;
}

node_t* NewNumber(double value) {
    node_t* node = CreateNode(NODE_NUMBER);
    if (!node)
        return NULL;

    node->data.number = value;
    return node;
}

node_t* NewVariable(char name) {
    node_t* node = CreateNode(NODE_VARIABLE);
    if (!node)
        return NULL;

    node->data.variable = name;
    return node;
}

node_t* NewOperator(char op, node_t* left, node_t* right) {
    if (left == NULL || right == NULL) {
        TreeFree(left);
        TreeFree(right);
        return NULL;
    }

    node_t* node = CreateNode(NODE_OPERATOR);

    if (!node) {
        TreeFree(left);
        TreeFree(right);
        return NULL;
    }

    node->data.op = op;
    node->left = left;
    node->right = right;

    return node;
}

node_t* NewFunction(func_t code, node_t* arg1, node_t* arg2) {
    if (code == FUNC_LOG && (arg1 == NULL || arg2 == NULL)) {
        TreeFree(arg1);
        TreeFree(arg2);
        return NULL;
    }

    else if (arg1 == NULL)
        return NULL;

    node_t* node = CreateNode(NODE_FUNCTION);

    if (!node) {
        TreeFree(arg1);
        TreeFree(arg2);
        return NULL;
    }

    node->data.func_code = code;
    node->left = arg1;
    node->right = arg2;

    return node;
}

node_t* GetGrammar(const char* str) {
    if (!str)
        return Error(BINTREE_NULL_ARG);

    s = str;
    p = 0;

    node_t* val = GetSum();

    if (!val)
        return NULL;

    if (s[p] != '\0') {
        TreeFree(val);
        return Error(BINTREE_SYNTAX);
    }

    return val;
}

node_t* GetSum() {
    node_t* val = GetMult();

    if (!val)
        return NULL;

    while (s[p] == '+' || s[p] == '-') {
        char op = s[p];
        ++p;

        node_t* new_val = GetMult();

        if (!new_val) {
            TreeFree(val);
            return NULL;
        }

        val = NewOperator(op, val, new_val);

        if (!val)
            return NULL;
    }

    return val;
}

node_t* GetMult() {
    node_t* val = GetPow();

    if (!val)
        return NULL;

    while (s[p] == '*' || s[p] == '/') {
        char op = s[p];
        ++p;

        node_t* new_val = GetPow();

        if (!new_val) {
            TreeFree(val);
            return NULL;
        }

        val = NewOperator(op, val, new_val);

        if (!val)
            return NULL;
    }

    return val;
}

node_t* GetPow() {
    node_t* base = GetPrimaryExpression();

    if (!base)
        return NULL;

    if (s[p] == '^') {
        ++p;

        node_t* exp_ = GetPow();

        if (!exp_) {
            TreeFree(base);
            return NULL;
        }

        return NewOperator('^', base, exp_);
    }

    return base;
}

node_t* GetPrimaryExpression() {
    if (s[p] == '\0')
        return Error(BINTREE_UNEXPECTED_EOF);

    if (s[p] == '(') {
        ++p;

        node_t* val = GetSum();

        if (!val)
            return NULL;

        if (s[p] != ')') {
            TreeFree(val);

            if (s[p] == '\0')
                return Error(BINTREE_UNEXPECTED_EOF);

            return Error(BINTREE_SYNTAX);
        }

        ++p;
        return val;
    }

    if (s[p] == 'x' || s[p] == 'y' || s[p] == 'z')
        return GetVar();

    if (s[p] >= '0' && s[p] <= '9')
        return GetNumber();

    if ('a' <= s[p] && s[p] <= 'z') 
        return GetFunc();

    return Error(BINTREE_INVALID_CHAR);
}

func_t FindFunc(const char* name) {
    for (size_t ind_func = 0; ind_func < FUNC_COUNT; ++ind_func) {
        if (strcmp(name, FUNC_NAMES[ind_func]) == 0)
            return (func_t)ind_func;
    }

    return UNKNOWN_FUNC;
}

node_t* GetFunc() {
    char name[8] = {0};
    size_t len = 0;

    while ('a' <= s[p] && s[p] <= 'z') {
        if (len < sizeof(name) - 1)
            name[len++] = s[p];

        ++p;
    }

    func_t func_code = FindFunc(name);

    if (func_code == UNKNOWN_FUNC)
        return Error(BINTREE_UNKNOWN_FUNC);

    if (s[p] != '(')
        return Error(BINTREE_SYNTAX);

    ++p;

    if (func_code == FUNC_LOG) {
        if (!(s[p] >= '0' && s[p] <= '9'))
            return Error(BINTREE_SYNTAX);

        node_t* arg1 = GetNumber();
        if (!arg1)
            return NULL;

        if (s[p] != ',') {
            TreeFree(arg1);

            return Error(BINTREE_SYNTAX);
        }
        ++p;

        node_t* arg2 = GetSum();
        if (!arg2) {
            TreeFree(arg1);
            return NULL;
        }

        if (s[p] != ')') {
            TreeFree(arg1);
            TreeFree(arg2);
            
            return Error(BINTREE_SYNTAX);
        }
        ++p;

        return NewFunction(func_code, arg1, arg2);
    }

    node_t* arg = GetSum();

    if (arg == NULL)
        return NULL;

    if (s[p] != ')') {
        TreeFree(arg);

        if (s[p] == '\0')
            return Error(BINTREE_UNEXPECTED_EOF);

        return Error(BINTREE_SYNTAX);
    }

    ++p;

    return NewFunction(func_code, arg, NULL);
}


node_t* GetNumber() {
    if (!(s[p] >= '0' && s[p] <= '9'))
        return Error(BINTREE_INVALID_CHAR);

    double val = 0.0;

    while (s[p] >= '0' && s[p] <= '9') {
        val = val * 10.0 + (s[p] - '0');
        ++p;
    }

    if (s[p] == '.') {
        ++p;
        double frac = 0.1;
        while (s[p] >= '0' && s[p] <= '9') {
            val += (s[p] - '0') * frac;
            frac *= 0.1;
            ++p;
        }
    }

    return NewNumber(val);
}

node_t* GetVar() {
    if (s[p] != 'x' && s[p] != 'y' && s[p] != 'z')
        return Error(BINTREE_INVALID_CHAR);

    char name = s[p];
    ++p;

    return NewVariable(name);
}

node_t* TreeCopy(const node_t* src) {
    if (src == NULL)
        return NULL;

    switch (src->type) {
        case NODE_NUMBER:
            return NewNumber(src->data.number);

        case NODE_VARIABLE:
            return NewVariable(src->data.variable);

        case NODE_OPERATOR: {
            node_t* left_copy = TreeCopy(src->left);

            if (src->left && !left_copy)
                return NULL;

            node_t* right_copy = TreeCopy(src->right);

            if (src->right && !right_copy) {
                TreeFree(left_copy);
                return NULL;
            }

            return NewOperator(src->data.op, left_copy, right_copy);
        }

        case NODE_FUNCTION: {
            node_t* arg1_copy = TreeCopy(src->left);

            if (src->left && !arg1_copy)
                return NULL;

            node_t* arg2_copy = TreeCopy(src->right);

            if (src->right && !arg2_copy) {
                TreeFree(arg1_copy);
                return NULL;
            }

            return NewFunction(src->data.func_code, arg1_copy, arg2_copy);
        }
    }

    return NULL;
}

void TreeFree(node_t* node) {
    if (!node)
        return;

    TreeFree(node->left);
    TreeFree(node->right);

    free(node);
}

void PrintTree(const node_t* node) {
    if (!node)
        return;

    if (node->type == NODE_OPERATOR)
        printf("(");

    if (node->type == NODE_FUNCTION)
        printf("%s(", FUNC_NAMES[node->data.func_code]);

    PrintTree(node->left);

    switch (node->type) {
        case NODE_NUMBER:
            printf("%lg", node->data.number);
            break;
        case NODE_VARIABLE:
            printf("%c", node->data.variable);
            break;
        case NODE_OPERATOR:
            printf("%c", node->data.op);
            break;
        case NODE_FUNCTION:
            if (node->right) {
                printf(",");
                PrintTree(node->right);
            }
            break;
    }

    if (node->type == NODE_OPERATOR)
        PrintTree(node->right);

    if (node->type == NODE_OPERATOR || node->type == NODE_FUNCTION)
        printf(")");
}

node_t* Error(bintree_err_t err) {
    BinTreeShowError(err);
    return NULL;
}

void BinTreeShowError(bintree_err_t err) {
    switch (err) {
        case BINTREE_OK:
            puts("BINTREE_OK");
            break;
        case BINTREE_OOM:
            puts("BINTREE_OOM");
            break;
        case BINTREE_SYNTAX:
            puts("BINTREE_SYNTAX");
            break;
        case BINTREE_UNEXPECTED_EOF:
            puts("BINTREE_UNEXPECTED_EOF");
            break;
        case BINTREE_INVALID_CHAR:
            puts("BINTREE_INVALID_CHAR");
            break;
        case BINTREE_EMPTY:
            puts("BINTREE_EMPTY");
            break;
        case BINTREE_NULL_ARG:
            puts("BINTREE_NULL_ARG");
            break;
        case BINTREE_FOPEN:
            puts("BINTREE_FOPEN");
            break;
        case BINTREE_UNKNOWN_FUNC:
            puts("BINTREE_UNKNOWN_FUNC");
            break;
        default:
            puts("UNKNOWN_ERROR");
            break;
    }
}

void TreeNodeLabel(const node_t* node, char* buf, size_t buf_size) {
    switch (node->type) {
        case NODE_NUMBER:
            snprintf(buf, buf_size, "%lg", node->data.number);
            break;
        case NODE_VARIABLE:
            snprintf(buf, buf_size, "%c", node->data.variable);
            break;
        case NODE_OPERATOR:
            snprintf(buf, buf_size, "%c", node->data.op);
            break;
        case NODE_FUNCTION:
            snprintf(buf, buf_size, "%s", FUNC_NAMES[node->data.func_code]);
            break;
    }
}

void TreeDotDumpInitNodes(const node_t* node, FILE* fp) {
    if (node == NULL)
        return;

    assert(fp);

    char label[16] = {0};
    TreeNodeLabel(node, label, sizeof(label));

    const char* color = "#fffd74";
    if (node->type == NODE_OPERATOR)
        color = "#e0b0ff";
    else if (node->type == NODE_FUNCTION)
        color = "#83f374";

    fprintf(fp, "\tN%zu [label = \"%s\", fillcolor = \"%s\"];\n",
            node->index, label, color);

    TreeDotDumpInitNodes(node->left, fp);
    TreeDotDumpInitNodes(node->right, fp);
}

void TreeDotDumpMakeEdges(const node_t* node, FILE* fp) {
    if (node == NULL)
        return;

    assert(fp);

    if (node->left) {
        fprintf(fp, "\tN%zu -> N%zu [weight = 1, color = \"#690cff\"];\n",
                node->index, node->left->index);
        TreeDotDumpMakeEdges(node->left, fp);
    }

    if (node->right) {
        fprintf(fp, "\tN%zu -> N%zu [weight = 1, color = \"#690cff\"];\n",
                node->index, node->right->index);
        TreeDotDumpMakeEdges(node->right, fp);
    }
}

void TreeDotDump(const node_t* tree) {
    assert(tree);

    FILE* fp = fopen(DOT_FILE, "w");
    if (fp == NULL) {
        perror("DOT_FOPEN_ERROR");
        return;
    }

    fprintf(fp, "digraph G {\n");
    fprintf(fp, "\tgraph [size = 30, ranksep = 0.5];\n");
    fprintf(fp, "\tnode [shape = box, style = \"rounded,filled\"];\n");
    fprintf(fp, "\tedge [arrowsize=0.6];\n");

    fputc('\n', fp);

    TreeDotDumpInitNodes(tree, fp);
    fputc('\n', fp);
    TreeDotDumpMakeEdges(tree, fp);

    fprintf(fp, "}\n");

    fclose(fp);

    static size_t cnt_image = 0;
    ++cnt_image;
    char cmd[121] = "";
    snprintf(cmd, 120, "dot -Tpng %s -o %zu.png", DOT_FILE, cnt_image);

    int rc = system(cmd);
    if (rc != 0)
        puts("DOT_CMD_ERROR");
}