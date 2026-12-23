MODULE Lang;
(* Language test (* with a nested comment *) *)
FROM InOut IMPORT Write, WriteString, WriteLn, WriteInt, WriteCard, WriteHex, WriteLong, WriteOct;
FROM SYSTEM IMPORT ADR, TSIZE, WORD, BYTE, ADDRESS;
FROM Storage IMPORT ALLOCATE, DEALLOCATE;
IMPORT Strings, Shapes;

CONST N = 5; Neg = -3; Msg = "constant"; Mask = {0, 2..4}; Big = 60000; Pi2 = 3.5 * 2.0; Dash = '-';
TYPE Color = (red, green, blue, white);
     Small = [1..10]; Letter = ["A".."Z"];
     Vec = ARRAY [0..N-1] OF INTEGER;
     Mat = ARRAY [1..3], Color OF CARDINAL;
     Name = ARRAY [0..9] OF CHAR;
     Link = POINTER TO Node;
     Node = RECORD key: INTEGER; name: Name; next: Link END;
     Figure = RECORD
       x, y: INTEGER;
       CASE kind: Color OF
         red: r: INTEGER |
         green, blue: w, h: CARDINAL; tag: CHAR
       ELSE set: BITSET
       END
     END;
     Func = PROCEDURE (INTEGER): INTEGER;
     Tint = SET OF Color;
VAR i, j, k: INTEGER; c, d: CARDINAL; ch: CHAR; b: BOOLEAN; s: Small; v, w: Vec; m: Mat; col: Color;
    head, p: Link; f, g: Figure; fn: Func; set: BITSET; t: Tint; l: LONGINT; nm: Name; cnt: ARRAY CHAR OF CARDINAL;
    wd: WORD; ad: ADDRESS; ip: POINTER TO INTEGER;

PROCEDURE NL; BEGIN WriteLn END NL;
PROCEDURE S(s: ARRAY OF CHAR); BEGIN WriteString(s); Write(" ") END S;
PROCEDURE I(x: INTEGER); BEGIN WriteInt(x, 1); Write(" ") END I;
PROCEDURE C(x: CARDINAL); BEGIN WriteCard(x, 1); Write(" ") END C;
PROCEDURE B(x: BOOLEAN); BEGIN IF x THEN S("T") ELSE S("F") END END B;

PROCEDURE Fact(n: CARDINAL): LONGINT;
BEGIN IF n <= 1 THEN RETURN 1 ELSE RETURN LONG(n) * Fact(n - 1) END END Fact;

PROCEDURE Swap(VAR a, b: INTEGER);
VAR t: INTEGER;
BEGIN t := a; a := b; b := t END Swap;

PROCEDURE Sum(a: ARRAY OF INTEGER): INTEGER;
VAR i: CARDINAL; s: INTEGER;
BEGIN s := 0; FOR i := 0 TO HIGH(a) DO s := s + a[i]; a[i] := 0 END; RETURN s END Sum;

PROCEDURE Upper(s: ARRAY OF CHAR; VAR d: ARRAY OF CHAR);
VAR i: CARDINAL;
BEGIN
  FOR i := 0 TO HIGH(s) DO s[i] := CAP(s[i]) END;
  Strings.Assign(s, d)
END Upper;

PROCEDURE ByValue(v: Vec; n: Node): INTEGER;
BEGIN v[0] := 100; n.key := n.key + v[0]; RETURN n.key END ByValue;

PROCEDURE Outer(n: INTEGER): INTEGER;
VAR total: INTEGER; a: ARRAY [0..3] OF INTEGER;
  PROCEDURE Add(k: INTEGER);
    PROCEDURE Deep(z: INTEGER);
    BEGIN total := total + z * n; a[1] := a[1] + 1; IF z > 0 THEN Deep(z - 1) END END Deep;
  BEGIN Deep(k); INC(total) END Add;
BEGIN total := 0; a[1] := 0; Add(2); Add(n); RETURN total * 100 + a[1] END Outer;

PROCEDURE Double(x: INTEGER): INTEGER; BEGIN RETURN 2 * x END Double;
PROCEDURE Square(x: INTEGER): INTEGER; BEGIN RETURN x * x END Square;
PROCEDURE Apply(f: Func; x: INTEGER): INTEGER; BEGIN RETURN f(f(x)) END Apply;
PROCEDURE Bytes(VAR a: ARRAY OF BYTE): CARDINAL; BEGIN RETURN HIGH(a) + 1 END Bytes;
PROCEDURE Early(n: INTEGER);
BEGIN LOOP IF n = 0 THEN RETURN END; DEC(n); IF n = 100 THEN EXIT END END; S("never") END Early;

MODULE Counter;
  IMPORT I;
  EXPORT Next, count;
  VAR count: INTEGER;
  PROCEDURE Next(): INTEGER; BEGIN INC(count, 5); RETURN count END Next;
BEGIN count := 40; I(count) END Counter;

BEGIN
  NL; I(7 DIV 2); I(-7 DIV 2); I(7 MOD 3); C(Big DIV 7); C(Big MOD 7); I(Neg); I(2 + 3 * 4); C(0FFH); C(17B); C(ORD("A")); I(ABS(-9)); NL;
  c := 65535; C(c DIV 2); d := 40000; B(d > 5); B(c > d); i := -1; B(i < 5); WriteHex(c - 1, 6); WriteOct(64, 5); INC(c); C(c); NL;
  B(TRUE & ~FALSE); B(NOT (1 = 1)); B((i # 0) AND (i <> 1)); B(NOT (i IN {1, 2})); B(ODD(3)); B(red < blue); NL;
  FOR i := 0 TO N - 1 DO v[i] := i * i END; w := v; w[2] := 99; I(v[2]); I(w[2]); I(Sum(v)); I(v[4]); I(HIGH(v)); NL;
  FOR i := 10 TO 1 BY -3 DO I(i) END; FOR c := 1 TO 10 BY 4 DO C(c) END; FOR ch := "a" TO "e" DO Write(ch) END; FOR col := green TO white DO C(ORD(col)) END; NL;
  FOR i := 1 TO 3 DO FOR col := red TO white DO m[i, col] := CARDINAL(i) * 10 + ORD(col) END END; C(m[2, blue]); C(m[3][white]); C(TSIZE(Mat)); C(SIZE(m)); NL;
  i := 0; WHILE i < 5 DO INC(i) END; REPEAT DEC(i, 2) UNTIL i < 0; I(i); LOOP INC(i); IF i = 4 THEN EXIT END END; I(i); Early(3); NL;
  FOR i := 0 TO 6 DO CASE i OF 0: S("zero") | 1, 2: S("few") | 3..5: S("some") ELSE S("many") END END; ch := "Q"; CASE ch OF "A".."M": S("1st") | "N".."Z": S("2nd") END; NL;
  IF i = 1 THEN S("a") ELSIF i = 2 THEN S("b") ELSIF i = 7 THEN S("c?") ELSE S("d") END; NL;
  head := NIL; FOR i := 1 TO 4 DO NEW(p); p^.key := i; p^.name := "node"; p^.name[4] := CHR(ORD("0") + CARDINAL(i)); p^.name[5] := 0C; p^.next := head; head := p END;
  p := head; WHILE p # NIL DO WITH p^ DO I(key); S(name); p := next END END; I(ByValue(v, head^)); I(head^.key); I(v[0]); NL;
  WHILE head # NIL DO p := head^.next; DISPOSE(head); head := p END; B(head = NIL); NL;
  WITH f DO x := 3; y := 4; kind := green; w := 7; h := 8; tag := "t" END; g := f; g.x := 30; I(f.x); I(g.x); C(g.w * g.h); Write(g.tag); C(TSIZE(Figure)); NL;
  fn := Double; I(fn(21)); I(Apply(Square, 3)); B(fn = Double); B(fn = Square); fn := Shapes.Area; I(Apply(fn, 2)); I(Apply(Shapes.Area, 3)); NL;
  set := {}; INCL(set, 3); INCL(set, 15); B(3 IN set); B(4 IN set); EXCL(set, 3); WriteHex(CARDINAL(set), 5); WriteHex(CARDINAL(Mask + {1} - {4}), 5); WriteHex(CARDINAL({1, 2} / {2, 3} * {0..7}), 5); i := 5; set := {1..3, i}; WriteHex(CARDINAL(set), 5); B({1} <= set); B(set <= {1}); t := Tint{red, blue}; B(green IN t); B(blue IN t); NL;
  WriteLong(Fact(12), 1); l := 100000; l := l * 3 - 1; WriteLong(l, 9); WriteLong(l DIV 7, 7); WriteLong(l MOD 7, 3); I(SHORT(l DIV 1000)); NL;
  i := 3; j := 8; Swap(i, j); I(i); I(j); Swap(v[1], v[3]); I(v[1]); I(v[3]); I(Outer(3)); NL;
  Upper("mixed Case", nm); S(nm); S(Msg); Write(Dash); nm := "abc"; B(nm = "abc"); B(nm < "abd"); B(nm = "abcd"); C(Strings.Length(nm)); Strings.Concat("ab", "cd", nm); S(nm); Strings.Insert("XY", nm, 1); S(nm); Strings.Delete(nm, 0, 2); S(nm); C(Strings.Pos("cd", nm)); C(Strings.Pos("zz", nm)); I(Strings.CompareStr("a", "b")); NL;
  FOR ch := 0C TO 377C DO cnt[ch] := 0 END; nm := "banana"; FOR i := 0 TO 5 DO INC(cnt[nm[i]]) END; C(cnt["a"]); C(cnt["n"]); C(cnt[377C]); NL;
  s := 9; INC(s); C(s); I(MAX(INTEGER)); I(MIN(INTEGER)); C(MAX(CARDINAL)); C(ORD(MAX(Color))); C(ORD(VAL(Color, 2))); I(TRUNC(3.99)); I(TRUNC(Pi2)); I(TRUNC(FLOAT(7) / 2.0 * 10.0)); NL;
  C(Bytes(f)); C(Bytes(nm)); ip := ADR(i); i := 1234; I(ip^); ip^ := 77; I(i); wd := i; I(INTEGER(wd)); ad := ADR(v); ip := ad + 4; I(ip^); NL;
  I(Next()); I(Next()); I(count); NL;
  Shapes.count := 5; Shapes.Bump; I(Shapes.count); S(Shapes.title); Shapes.title[0] := "s"; Shapes.Show; C(ORD(Shapes.round)); NL;
  k := Shapes.Recur(5, Double); I(k); NL
END Lang.
