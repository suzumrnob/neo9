// TinyExpr に足す小さな C。変数 x と t のある式を、速く何度も計算できるようにする
// pkg port codeplea/tinyexpr te_x.c  で、TinyExpr と一緒に 1 つの部品になる (ここの関数も Goose から呼べる)
static double X, T;

te_expr *te_compile_x(const char *expression, int *error)
{
    te_variable v[] = {{"x", &X}, {"t", &T}};
    return te_compile(expression, v, 2, error);
}

double te_eval_x(const te_expr *n, double x, double t)
{
    X = x;
    T = t;
    return te_eval(n);
}
