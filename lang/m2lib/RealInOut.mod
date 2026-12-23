IMPLEMENTATION MODULE RealInOut;
FROM InOut IMPORT ReadString, WriteString, Write;
IMPORT InOut, MathLib0;
VAR b: ARRAY [0..39] OF CHAR;

PROCEDURE Pad(n: CARDINAL);
VAR k: CARDINAL;
BEGIN
  k := 0;
  WHILE (k < 40) & (b[k] # 0C) DO INC(k) END;
  WHILE n > k DO Write(" "); DEC(n) END;
  WriteString(b)
END Pad;

PROCEDURE ReadLongReal(VAR x: LONGREAL);
VAR y: LONGREAL;
BEGIN
  ReadString(b); Done := InOut.Done;
  IF Done THEN MathLib0.FromStr(b, y, Done); IF Done THEN x := y END END
END ReadLongReal;

PROCEDURE ReadReal(VAR x: REAL);
VAR y: LONGREAL;
BEGIN
  ReadLongReal(y); IF Done THEN x := SHORT(y) END
END ReadReal;

PROCEDURE WriteReal(x: REAL; n: CARDINAL);
VAR d: CARDINAL;
BEGIN
  IF n > 14 THEN d := 7 ELSIF n > 9 THEN d := n - 7 ELSE d := 2 END;
  MathLib0.ToStr(LONG(x), d, TRUE, b); Pad(n)
END WriteReal;

PROCEDURE WriteFix(x: REAL; n, d: CARDINAL);
BEGIN MathLib0.ToStr(LONG(x), d, FALSE, b); Pad(n) END WriteFix;

PROCEDURE WriteLongReal(x: LONGREAL; n, d: CARDINAL);
BEGIN MathLib0.ToStr(x, d, FALSE, b); Pad(n) END WriteLongReal;

PROCEDURE RealToString(x: LONGREAL; d: CARDINAL; VAR s: ARRAY OF CHAR);
BEGIN MathLib0.ToStr(x, d, FALSE, s) END RealToString;

PROCEDURE StringToReal(s: ARRAY OF CHAR; VAR x: LONGREAL; VAR ok: BOOLEAN);
BEGIN MathLib0.FromStr(s, x, ok) END StringToReal;

BEGIN Done := TRUE
END RealInOut.
