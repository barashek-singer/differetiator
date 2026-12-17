#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <assert.h>
#include <math.h>

#define _NUM(a) NewNumber(a)
#define _X NewVariable('x')
#define _Y NewVariable('y')
#define _Z NewVariable('z')

#define _ADD(a, b) NewOperator('+', (a), (b))
#define _SUB(a, b) NewOperator('-', (a), (b))
#define _MUL(a, b) NewOperator('*', (a), (b)) 
#define _DIV(a, b) NewOperator('/', (a), (b))
#define _POW(a, b) NewOperator('^', (a), (b))

#define _DL TreeDiffLatex(node->left, var)
#define _DR TreeDiffLatex(node->right, var)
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
node_t* TreeDiffLatex(const node_t* node, char var);
node_t* TreeDiff(const node_t* node, char var);
node_t* GetTaylor(const node_t* node, size_t power, double x0);
func_t FindFunc(const char* name);
void TreeFree(node_t* node);
void PrintTree(const node_t* node);
node_t* Error(bintree_err_t err);
void BinTreeShowError(bintree_err_t err);

double VAL_X = 0;
double VAL_Y = 0;
double VAL_Z = 0;

void SetX(double x);
void SetY(double y);
void SetZ(double z);
double TreeCalc(const node_t* node);

const char* DOT_FILE = "temp.dot";

void TreeNodeLabel(const node_t* node, char* buf, size_t buf_size);
void TreeDotDumpInitNodes(const node_t* node, FILE* fp);
void TreeDotDumpMakeEdges(const node_t* node, FILE* fp);
void TreeDotDump(const node_t* tree);

const char* LATEX_FILE = "temp.tex";
FILE* GLOBAL_LATEX_FP = NULL;

void OpenLatex();
void CloseLatex();
void PrintTreeLatex(const node_t* node);
void PrintExpressionToLatex(const node_t* node, const char* comment);

int main() {
    const char* str = "tg(x^10)*log(5.2,sin(x))-x^2";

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

    node_t* diff_node = TreeDiff(root_node, 'x');
    if (diff_node == NULL) {
        TreeFree(root_node);
        CloseLatex();
        return 1;
    }

    PrintExpressionToLatex(diff_node, "Итоговая производная");

    diff_node = TreeOptimization(diff_node);

    PrintExpressionToLatex(diff_node, "Оптимизируем полученное выражение");

    node_t* taylor_node = GetTaylor(root_node, 4, 1);
    taylor_node = TreeOptimization(taylor_node);

    PrintExpressionToLatex(taylor_node, "Формула Тейлора до 4 членов");

    TreeDotDump(diff_node);

    TreeFree(taylor_node);
    TreeFree(diff_node);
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

node_t* GetTaylor(const node_t* node, size_t power, double x0) {
    if (node == NULL)
        return NULL;

    if (power == 0)
        power = 1;
    if (power > 20)
        power = 20;

    double last_x = VAL_X;
    SetX(x0);

    FILE* saved_latex_fp = GLOBAL_LATEX_FP;
    GLOBAL_LATEX_FP = NULL;

    node_t*  first_node = TreeCopy(node);
    double value = TreeCalc(first_node);
    if (!isfinite(value)) {
        TreeFree(first_node);
        SetX(last_x);
        GLOBAL_LATEX_FP = saved_latex_fp;
        return NULL;
    }

    node_t* taylor_node = _NUM(value);

    node_t* second_node = TreeDiff(first_node, 'x');
    value = TreeCalc(second_node);
    if (!isfinite(value)) {
        TreeFree(first_node);
        TreeFree(second_node);
        SetX(last_x);
        GLOBAL_LATEX_FP = saved_latex_fp;
        return taylor_node;
    }

    if (value >= 0)
        taylor_node = _ADD(taylor_node, _MUL(_NUM(value), _SUB(_X, _NUM(x0))));
    else
        taylor_node = _SUB(taylor_node, _MUL(_NUM(-value), _SUB(_X, _NUM(x0))));

    size_t fact = 1;

    for (size_t n = 2; n <= power; n++) {
        fact *= n;

        TreeFree(first_node);
        first_node = second_node;
        second_node = TreeDiff(first_node, 'x');

        value = TreeCalc(second_node);
        if (!isfinite(value)) {
            TreeFree(first_node);
            TreeFree(second_node);
            SetX(last_x);
            GLOBAL_LATEX_FP = saved_latex_fp;
            return taylor_node;
        }

        if (value >= 0)
            taylor_node = _ADD(taylor_node, _MUL(_NUM(value / (double)fact), _POW(_SUB(_X, _NUM(x0)), _NUM((double)n))));
        else
            taylor_node = _SUB(taylor_node, _MUL(_NUM(-value / (double)fact), _POW(_SUB(_X, _NUM(x0)), _NUM((double)n))));
    }

    
    TreeFree(first_node);
    TreeFree(second_node);
    SetX(last_x);
    GLOBAL_LATEX_FP = saved_latex_fp;
    return taylor_node;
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

void SetX(double x) {
    VAL_X = x;
}

void SetY(double y) {
    VAL_Y = y;
}

void SetZ(double z) {
    VAL_Z = z;
}

double TreeCalc(const node_t* node) {
    if (node == NULL)
        return NAN;

    switch (node->type) {
        case NODE_NUMBER:
            return node->data.number;

        case NODE_VARIABLE:
            switch (node->data.variable) {
                case 'x': return VAL_X;
                case 'y': return VAL_Y;
                case 'z': return VAL_Z;
                default:  return NAN;
            }

        case NODE_OPERATOR: {
            double l = TreeCalc(node->left);
            double r = TreeCalc(node->right);
            if (isnan(l) || isnan(r))
                return NAN;

            switch (node->data.op) {
                case '+': return l + r;
                case '-': return l - r;
                case '*': return l * r;
                case '/':
                    if (IsZero(r))
                        return NAN;
                    return l / r;
                case '^': {
                    double v = pow(l, r);
                    return (isnan(v) || isinf(v)) ? NAN : v;
                }
                default: return NAN;
            }
        }

        case NODE_FUNCTION: {
            double a = TreeCalc(node->left);
            if (isnan(a))
                return NAN;

            double b = 0.0;
            if (node->right != NULL) {
                b = TreeCalc(node->right);
                if (isnan(b))
                    return NAN;
            }

            double v;
            switch (node->data.func_code) {
                case FUNC_SIN:    v = sin(a); break;
                case FUNC_COS:    v = cos(a); break;
                case FUNC_TG:     v = tan(a); break;
                case FUNC_CTG:
                    if (IsZero(tan(a))) return NAN;
                    v = 1.0 / tan(a);
                    break;
                case FUNC_ARCSIN:
                    if (a < -1.0 - EPS || a > 1.0 + EPS) return NAN;
                    v = asin(a);
                    break;
                case FUNC_ARCCOS:
                    if (a < -1.0 - EPS || a > 1.0 + EPS) return NAN;
                    v = acos(a);
                    break;
                case FUNC_ARCTG:  v = atan(a); break;
                case FUNC_ARCCTG: v = M_PI / 2.0 - atan(a); break;
                case FUNC_SH:     v = sinh(a); break;
                case FUNC_CH:     v = cosh(a); break;
                case FUNC_TH:     v = tanh(a); break;
                case FUNC_CTH:
                    if (IsZero(sinh(a))) return NAN;
                    v = cosh(a) / sinh(a);
                    break;
                case FUNC_LN:
                    if (a <= 0.0) return NAN;
                    v = log(a);
                    break;
                case FUNC_EXP:    v = exp(a); break;
                case FUNC_LOG:
                    if (a <= 0.0 || IsOne(a) || b <= 0.0) return NAN;
                    v = log(b) / log(a);
                    break;
                default: return NAN;
            }
            return (isnan(v) || isinf(v)) ? NAN : v;
        }
    }

    return NAN;
}

void OpenLatex() {
    GLOBAL_LATEX_FP = fopen(LATEX_FILE, "w");

    if (GLOBAL_LATEX_FP == NULL)
        return;

    fprintf(GLOBAL_LATEX_FP, "\\documentclass[a4paper, 12pt]{article}\n");

    fprintf(GLOBAL_LATEX_FP, "\\usepackage[T2A]{fontenc}\n");
    fprintf(GLOBAL_LATEX_FP, "\\usepackage[cp1251]{inputenc}\n");
    fprintf(GLOBAL_LATEX_FP, "\\usepackage[english, russian]{babel}\n");

    fprintf(GLOBAL_LATEX_FP, "\\usepackage{amsmath}\n");

    fprintf(GLOBAL_LATEX_FP, "\\begin{document}\n");
}

void CloseLatex() {
    if (GLOBAL_LATEX_FP == NULL)
        return;

    fprintf(GLOBAL_LATEX_FP, "\\end{document}\n");

    fclose(GLOBAL_LATEX_FP);
    
    static size_t cnt_pdf = 0;
    ++cnt_pdf;
    char cmd[121] = "";
    snprintf(cmd, 120, "pdflatex -jobname=\"%zu\" %s ", cnt_pdf, LATEX_FILE);

    int rc = system(cmd);
    if (rc != 0)
        puts("LATEX_CMD_ERROR");

    GLOBAL_LATEX_FP = NULL;
}

void PrintExpressionToLatex(const node_t* node, const char* comment) {
    if (GLOBAL_LATEX_FP == NULL || node == NULL)
        return;

    fprintf(GLOBAL_LATEX_FP, "%s\n", comment);

    fprintf(GLOBAL_LATEX_FP, "\\[\n");
    PrintTreeLatex(node);
    fprintf(GLOBAL_LATEX_FP, "\n\\]\n");
}

size_t OpPriority(char op) {
    switch (op) {
        case '+': 
        case '-': 
            return 1;

        case '*': 
        case '/': 
            return 2;

        case '^':           
            return 3;
            
        default:            
            return 0;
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

    else if (child->type == NODE_FUNCTION && parent_op == '^')
        need_brackets = 1;

    if (need_brackets)
        fprintf(GLOBAL_LATEX_FP, "\\left(");

    PrintTreeLatex(child);

    if (need_brackets)
        fprintf(GLOBAL_LATEX_FP, "\\right)");
}

void PrintTreeLatex(const node_t* node) {
    if (GLOBAL_LATEX_FP == NULL || node == NULL)
        return;

    switch (node->type) {
        case NODE_NUMBER:
            fprintf(GLOBAL_LATEX_FP, "%lg", node->data.number);
            break;

        case NODE_VARIABLE:
            fprintf(GLOBAL_LATEX_FP, "%c", node->data.variable);
            break;

        case NODE_OPERATOR: {
            switch (node->data.op) {
                case '+':
                    PrintChildLatex(node->left,  '+', 0);
                    fprintf(GLOBAL_LATEX_FP, " + ");
                    PrintChildLatex(node->right, '+', 1);
                    break;
                case '-':
                    PrintChildLatex(node->left,  '-', 0);
                    fprintf(GLOBAL_LATEX_FP, " - ");
                    PrintChildLatex(node->right, '-', 1);
                    break;
                case '*':
                    PrintChildLatex(node->left,  '*', 0);
                    fprintf(GLOBAL_LATEX_FP, " \\cdot ");
                    PrintChildLatex(node->right, '*', 1);
                    break;
                case '/':
                    fprintf(GLOBAL_LATEX_FP, "\\frac{");
                    PrintTreeLatex(node->left);
                    fprintf(GLOBAL_LATEX_FP, "}{");
                    PrintTreeLatex(node->right);
                    fprintf(GLOBAL_LATEX_FP, "}");
                    break;
                case '^':
                    PrintChildLatex(node->left,  '^', 0);
                    fprintf(GLOBAL_LATEX_FP, "^{");
                    PrintChildLatex(node->right, '^', 1);
                    fprintf(GLOBAL_LATEX_FP, "}");
                    break;
                default:
                    break;
            }
            break;
        }

        case NODE_FUNCTION: {
            switch (node->data.func_code) {
                case FUNC_SIN:    fprintf(GLOBAL_LATEX_FP, "\\sin");    break;
                case FUNC_COS:    fprintf(GLOBAL_LATEX_FP, "\\cos");    break;
                case FUNC_TG:     fprintf(GLOBAL_LATEX_FP, "\\tan");    break;
                case FUNC_CTG:    fprintf(GLOBAL_LATEX_FP, "\\cot");    break;
                case FUNC_ARCSIN: fprintf(GLOBAL_LATEX_FP, "\\arcsin"); break;
                case FUNC_ARCCOS: fprintf(GLOBAL_LATEX_FP, "\\arccos"); break;
                case FUNC_ARCTG:  fprintf(GLOBAL_LATEX_FP, "\\arctan"); break;
                case FUNC_ARCCTG: fprintf(GLOBAL_LATEX_FP, "\\operatorname{arccot}"); break;
                case FUNC_SH:     fprintf(GLOBAL_LATEX_FP, "\\sinh");   break;
                case FUNC_CH:     fprintf(GLOBAL_LATEX_FP, "\\cosh");   break;
                case FUNC_TH:     fprintf(GLOBAL_LATEX_FP, "\\tanh");   break;
                case FUNC_CTH:    fprintf(GLOBAL_LATEX_FP, "\\coth");   break;
                case FUNC_LN:     fprintf(GLOBAL_LATEX_FP, "\\ln");     break;
                case FUNC_EXP:    fprintf(GLOBAL_LATEX_FP, "\\exp");    break;
                case FUNC_LOG:
                    fprintf(GLOBAL_LATEX_FP, "\\frac{\\ln\\left(");
                    PrintTreeLatex(node->right);
                    fprintf(GLOBAL_LATEX_FP, "\\right)}{\\ln\\left(");
                    PrintTreeLatex(node->left);
                    fprintf(GLOBAL_LATEX_FP, "\\right)}");
                    return;
                default:
                    break;
            }
            fprintf(GLOBAL_LATEX_FP, "\\left(");
            PrintTreeLatex(node->left);
            fprintf(GLOBAL_LATEX_FP, "\\right)");
            break;
        }
    }
}

node_t* TreeDiffLatex(const node_t* node, char var) {
    if (node == NULL)
        return NULL;

    if (GLOBAL_LATEX_FP == NULL || node->type == NODE_FUNCTION || node->type == NODE_VARIABLE)
        return TreeDiff(node, var);

    PrintExpressionToLatex(node, "Возьмём производную");

    node_t* diff_node = TreeDiff(node, var);

    PrintExpressionToLatex(diff_node, "Получаем");

    return diff_node;
}

node_t* TreeDiff(const node_t* node, char var) {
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