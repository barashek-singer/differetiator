#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <assert.h>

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

int main() {
    const char* str = "log(2,x^2)+arcsin(x^2)+sh(y)-ch(x*y)^2";

    node_t* root_node = NULL;

    root_node = GetGrammar(str);
    if (!root_node)
        return 1;

    PrintTree(root_node);

    TreeDotDump(root_node);

    TreeFree(root_node);

    root_node = NULL;

    return 0;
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
            if (s[p] == '\0')
                return Error(BINTREE_UNEXPECTED_EOF);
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
            if (s[p] == '\0')
                return Error(BINTREE_UNEXPECTED_EOF);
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

    long long val = 0;

    while (s[p] >= '0' && s[p] <= '9') {
        val = val * 10ll + s[p] - '0';
        ++p;
    }

    return NewNumber((double)val);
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
    snprintf(cmd, 120, "dot -Tpng %s -o %zx.png", DOT_FILE, cnt_image);

    int rc = system(cmd);
    if (rc != 0)
        puts("DOT_CMD_ERROR");
}